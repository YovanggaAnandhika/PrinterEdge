pub mod host;
pub mod spool;
pub mod watch;

use crate::app::infra::config::PrinterMode;
use sqlx::SqlitePool;
use std::collections::HashMap;
use std::sync::Arc;
use tokio::sync::{broadcast, RwLock};

#[derive(Debug, Clone)]
pub struct UsbPrinter {
    pub id: String,
    pub vendor_id: u16,
    pub product_id: u16,
    pub serial: String,
    pub manufacturer: String,
    pub product: String,
    pub bus_id: String,
    pub locked_by: Option<String>,
    pub lease_expires_at: u64,
    pub raw_port: u16,
    pub ieee1284_id: String,
    pub protocols: Vec<String>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum EventKind {
    Connected,
    Disconnected,
    Updated,
}

#[derive(Debug, Clone)]
pub struct UsbEvent {
    pub kind: EventKind,
    pub printer: UsbPrinter,
}

#[derive(Clone)]
pub struct UsbRegistry {
    printers: Arc<RwLock<HashMap<String, UsbPrinter>>>,
    events: broadcast::Sender<UsbEvent>,
    pool: SqlitePool,
}

impl UsbRegistry {
    pub fn new(pool: SqlitePool) -> Self {
        let (events, _) = broadcast::channel(128);
        Self {
            printers: Arc::new(RwLock::new(HashMap::new())),
            events,
            pool,
        }
    }

    pub fn subscribe(&self) -> broadcast::Receiver<UsbEvent> {
        self.events.subscribe()
    }

    pub async fn list(&self) -> Vec<UsbPrinter> {
        let guard = self.printers.read().await;
        let mut list: Vec<_> = guard.values().cloned().collect();
        list.sort_by(|a, b| a.id.cmp(&b.id));
        list
    }

    pub async fn get(&self, id: &str) -> Option<UsbPrinter> {
        self.printers.read().await.get(id).cloned()
    }

    pub async fn count(&self) -> usize {
        self.printers.read().await.len()
    }

    pub async fn rule_for(&self, id: &str) -> (String, PrinterMode) {
        let row: Option<(String, String)> =
            sqlx::query_as("SELECT alias, mode FROM printers WHERE printer_id = ?")
                .bind(id)
                .fetch_optional(&self.pool)
                .await
                .unwrap_or(None);

        match row {
            Some((alias, mode)) => (
                alias,
                if mode == "network" {
                    PrinterMode::Network
                } else {
                    PrinterMode::VirtualUsb
                },
            ),
            None => (String::new(), PrinterMode::VirtualUsb),
        }
    }

    pub(crate) async fn upsert(&self, printer: UsbPrinter, kind: EventKind) {
        self.printers
            .write()
            .await
            .insert(printer.id.clone(), printer.clone());
        let _ = self.events.send(UsbEvent { kind, printer });
    }

    pub(crate) async fn remove(&self, id: &str) {
        if let Some(printer) = self.printers.write().await.remove(id) {
            let _ = self.events.send(UsbEvent {
                kind: EventKind::Disconnected,
                printer,
            });
        }
    }

    pub async fn set_lock(&self, id: &str, owner: Option<String>, expires_at: u64) -> Option<UsbPrinter> {
        let mut guard = self.printers.write().await;
        if let Some(p) = guard.get_mut(id) {
            p.locked_by = owner;
            p.lease_expires_at = expires_at;
            let updated = p.clone();
            let _ = self.events.send(UsbEvent {
                kind: EventKind::Updated,
                printer: updated.clone(),
            });
            return Some(updated);
        }
        None
    }
}
