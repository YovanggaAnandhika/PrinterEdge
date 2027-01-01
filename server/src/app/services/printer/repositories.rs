use super::model::PrinterDto;
use crate::app::infra::device::{UsbEvent, UsbPrinter, UsbRegistry};
use tokio::sync::broadcast;

#[derive(Clone)]
pub struct PrinterRepository {
    registry: UsbRegistry,
}

impl PrinterRepository {
    pub fn new(registry: UsbRegistry) -> Self {
        Self { registry }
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
}
