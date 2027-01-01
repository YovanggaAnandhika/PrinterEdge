use super::model::PrintJob;
use sqlx::SqlitePool;
use std::time::{SystemTime, UNIX_EPOCH};

#[derive(Clone)]
pub struct JobRepository {
    pool: SqlitePool,
}

impl JobRepository {
    pub fn new(pool: SqlitePool) -> Self {
        Self { pool }
    }

    pub async fn create(
        &self,
        printer_id: &str,
        client_name: &str,
        title: &str,
        format: &str,
        payload: &[u8],
    ) -> Result<PrintJob, String> {
        let now = now_unix() as i64;
        let byte_size = payload.len() as i64;
        let res = sqlx::query(
            "INSERT INTO print_jobs (printer_id, client_name, title, format, byte_size, status, error_message, payload, created_at, updated_at)
             VALUES (?, ?, ?, ?, ?, 'queued', '', ?, ?, ?)",
        )
        .bind(printer_id)
        .bind(client_name)
        .bind(title)
        .bind(format)
        .bind(byte_size)
        .bind(payload)
        .bind(now)
        .bind(now)
        .execute(&self.pool)
        .await
        .map_err(|e| format!("insert job failed: {e}"))?;

        let id = res.last_insert_rowid();
        self.get(id)
            .await
            .ok_or_else(|| "inserted job not found".to_string())
    }

    pub async fn get(&self, id: i64) -> Option<PrintJob> {
        sqlx::query_as::<_, (i64, String, String, String, String, i64, String, String, i64, i64)>(
            "SELECT id, printer_id, client_name, title, format, byte_size, status, error_message, created_at, updated_at
             FROM print_jobs WHERE id = ?",
        )
        .bind(id)
        .fetch_optional(&self.pool)
        .await
        .ok()
        .flatten()
        .map(map_row)
    }

    pub async fn get_payload(&self, id: i64) -> Option<Vec<u8>> {
        sqlx::query_scalar::<_, Vec<u8>>("SELECT payload FROM print_jobs WHERE id = ?")
            .bind(id)
            .fetch_optional(&self.pool)
            .await
            .ok()
            .flatten()
    }

    pub async fn update_status(&self, id: i64, status: &str, error_message: &str) -> Option<PrintJob> {
        let now = now_unix() as i64;
        let _ = sqlx::query(
            "UPDATE print_jobs SET status = ?, error_message = ?, updated_at = ? WHERE id = ?",
        )
        .bind(status)
        .bind(error_message)
        .bind(now)
        .bind(id)
        .execute(&self.pool)
        .await;
        self.get(id).await
    }

    pub async fn list(&self, printer_id: &str, limit: u32) -> Vec<PrintJob> {
        let lim = if limit == 0 { 50 } else { limit.min(200) } as i64;
        let rows = if printer_id.is_empty() {
            sqlx::query_as::<_, (i64, String, String, String, String, i64, String, String, i64, i64)>(
                "SELECT id, printer_id, client_name, title, format, byte_size, status, error_message, created_at, updated_at
                 FROM print_jobs ORDER BY id DESC LIMIT ?",
            )
            .bind(lim)
            .fetch_all(&self.pool)
            .await
            .unwrap_or_default()
        } else {
            sqlx::query_as::<_, (i64, String, String, String, String, i64, String, String, i64, i64)>(
                "SELECT id, printer_id, client_name, title, format, byte_size, status, error_message, created_at, updated_at
                 FROM print_jobs WHERE printer_id = ? ORDER BY id DESC LIMIT ?",
            )
            .bind(printer_id)
            .bind(lim)
            .fetch_all(&self.pool)
            .await
            .unwrap_or_default()
        };
        rows.into_iter().map(map_row).collect()
    }

    pub async fn clear_completed(&self, printer_id: &str) -> u64 {
        let res = if printer_id.is_empty() {
            sqlx::query("DELETE FROM print_jobs WHERE status IN ('completed', 'cancelled')")
                .execute(&self.pool)
                .await
        } else {
            sqlx::query("DELETE FROM print_jobs WHERE printer_id = ? AND status IN ('completed', 'cancelled')")
                .bind(printer_id)
                .execute(&self.pool)
                .await
        };
        res.map(|r| r.rows_affected()).unwrap_or(0)
    }
}

fn map_row(r: (i64, String, String, String, String, i64, String, String, i64, i64)) -> PrintJob {
    PrintJob {
        id: r.0,
        printer_id: r.1,
        client_name: r.2,
        title: r.3,
        format: r.4,
        byte_size: r.5.max(0) as u64,
        status: r.6,
        error_message: r.7,
        created_at: r.8.max(0) as u64,
        updated_at: r.9.max(0) as u64,
    }
}

fn now_unix() -> u64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_secs()
}
