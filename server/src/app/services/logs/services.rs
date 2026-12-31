use super::model::PrintLogDto;
use super::repositories::LogRepository;

#[derive(Clone)]
pub struct LogServiceImpl {
    repo: LogRepository,
}

impl LogServiceImpl {
    pub fn new(repo: LogRepository) -> Self {
        Self { repo }
    }

    pub async fn record(&self, printer_id: &str, client_name: &str, bytes_count: u64, status: &str) {
        self.repo.record(printer_id, client_name, bytes_count, status).await;
    }

    pub async fn list(&self, limit: u32) -> Vec<PrintLogDto> {
        self.repo.list(limit).await
    }
}
