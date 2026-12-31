use super::model::PrintLogDto;
use crate::app::services::auth::repositories::now_unix;
use sqlx::SqlitePool;

#[derive(Clone)]
pub struct LogRepository {
    pool: SqlitePool,
}

impl LogRepository {
    pub fn new(pool: SqlitePool) -> Self {
        Self { pool }
    }

    pub async fn record(&self, printer_id: &str, client_name: &str, bytes_count: u64, status: &str) {
        let _ = sqlx::query(
            "INSERT INTO print_logs (printer_id, client_name, bytes_count, status, created_at) VALUES (?, ?, ?, ?, ?)",
        )
        .bind(printer_id)
        .bind(client_name)
        .bind(bytes_count as i64)
        .bind(status)
        .bind(now_unix() as i64)
        .execute(&self.pool)
        .await;
    }

    pub async fn list(&self, limit: u32) -> Vec<PrintLogDto> {
        let lim = if limit == 0 { 25 } else { limit.min(200) } as i64;
        let rows: Vec<(i64, String, String, i64, String, i64)> = sqlx::query_as(
            "SELECT id, printer_id, client_name, bytes_count, status, created_at FROM print_logs ORDER BY id DESC LIMIT ?",
        )
        .bind(lim)
        .fetch_all(&self.pool)
        .await
        .unwrap_or_default();

        rows.into_iter()
            .map(|(id, printer_id, client_name, bytes_count, status, created_at)| PrintLogDto {
                id,
                printer_id,
                client_name,
                bytes_count: bytes_count.max(0) as u64,
                status,
                created_at: created_at.max(0) as u64,
            })
            .collect()
    }
}
