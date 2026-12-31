use super::model::{PrinterDto, PrinterEventDto};
use super::repositories::PrinterRepository;
use crate::app::infra::device::EventKind;
use crate::app::services::logs::services::LogServiceImpl;
use tokio::sync::mpsc;

#[derive(Clone)]
pub struct PrinterServiceImpl {
    repo: PrinterRepository,
    logs: LogServiceImpl,
}

impl PrinterServiceImpl {
    pub fn new(repo: PrinterRepository, logs: LogServiceImpl) -> Self {
        Self { repo, logs }
    }

    pub async fn list(&self) -> Vec<PrinterDto> {
        self.repo.list().await
    }

    pub fn watch(&self) -> mpsc::Receiver<PrinterEventDto> {
        let (tx, rx) = mpsc::channel(64);
        let repo = self.repo.clone();
        let mut sub = repo.subscribe();

        tokio::spawn(async move {
            for printer in repo.list().await {
                if tx
                    .send(PrinterEventDto {
                        kind: EventKind::Connected,
                        printer,
                    })
                    .await
                    .is_err()
                {
                    return;
                }
            }

            while let Ok(ev) = sub.recv().await {
                let printer = repo.enrich(ev.printer).await;
                if tx
                    .send(PrinterEventDto {
                        kind: ev.kind,
                        printer,
                    })
                    .await
                    .is_err()
                {
                    break;
                }
            }
        });

        rx
    }

    pub async fn write_chunk(&self, printer_id: &str, data: Vec<u8>) -> Result<Vec<u8>, String> {
        let printer = self
            .repo
            .get(printer_id)
            .await
            .ok_or_else(|| "printer not found".to_string())?;
        self.repo.write_and_read(printer, data).await
    }

    pub async fn record_log(&self, printer_id: &str, client_name: &str, bytes_count: u64, status: &str) {
        self.logs
            .record(printer_id, client_name, bytes_count, status)
            .await;
    }

    pub fn list_pdf_outputs(&self) -> Vec<crate::app::infra::device::spool::PdfFileEntry> {
        crate::app::infra::device::spool::list_pdf_outputs()
    }

    pub fn read_pdf_output(&self, filename: &str) -> Result<Vec<u8>, String> {
        crate::app::infra::device::spool::read_pdf_output(filename)
    }

    pub async fn hardware_status(
        &self,
        printer_id: &str,
    ) -> Result<crate::app::infra::device::spool::HardwareStatus, String> {
        let printer = self
            .repo
            .get(printer_id)
            .await
            .ok_or_else(|| "printer not found".to_string())?;
        Ok(tokio::task::spawn_blocking(move || {
            crate::app::infra::device::spool::query_hardware_status(&printer)
        })
        .await
        .map_err(|e| format!("hardware status task error: {e}"))?)
    }
}
