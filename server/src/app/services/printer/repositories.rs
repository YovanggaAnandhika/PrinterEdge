use super::model::PrinterDto;
use crate::app::infra::device::{spool, UsbEvent, UsbPrinter, UsbRegistry};
use std::collections::HashMap;
use std::sync::Arc;
use tokio::sync::{broadcast, Mutex, RwLock};

#[derive(Clone)]
pub struct PrinterRepository {
    registry: UsbRegistry,
    queues: Arc<RwLock<HashMap<String, Arc<Mutex<()>>>>>,
}

impl PrinterRepository {
    pub fn new(registry: UsbRegistry) -> Self {
        Self {
            registry,
            queues: Arc::new(RwLock::new(HashMap::new())),
        }
    }

    pub async fn list(&self) -> Vec<PrinterDto> {
        let items = self.registry.list().await;
        let mut out = Vec::with_capacity(items.len());
        for device in items {
            let (alias, mode) = self.registry.rule_for(&device.id).await;
            out.push(PrinterDto {
                device,
                alias,
                mode,
            });
        }
        out
    }

    pub async fn get(&self, id: &str) -> Option<UsbPrinter> {
        self.registry.get(id).await
    }

    pub async fn enrich(&self, device: UsbPrinter) -> PrinterDto {
        let (alias, mode) = self.registry.rule_for(&device.id).await;
        PrinterDto {
            device,
            alias,
            mode,
        }
    }

    pub fn subscribe(&self) -> broadcast::Receiver<UsbEvent> {
        self.registry.subscribe()
    }

    pub async fn write_and_read(&self, printer: UsbPrinter, data: Vec<u8>) -> Result<Vec<u8>, String> {
        let lock = {
            let mut guard = self.queues.write().await;
            guard
                .entry(printer.id.clone())
                .or_insert_with(|| Arc::new(Mutex::new(())))
                .clone()
        };
        let _permit = lock.lock().await;
        tokio::task::spawn_blocking(move || spool::write_and_read(&printer, &data))
            .await
            .map_err(|e| format!("io task error: {e}"))?
    }
}
