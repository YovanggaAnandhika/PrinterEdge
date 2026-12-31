use crate::app::infra::device::{host, UsbRegistry};
use sqlx::SqlitePool;

#[derive(Clone)]
pub struct UsbLockRepository {
    registry: UsbRegistry,
    pool: SqlitePool,
}

impl UsbLockRepository {
    pub fn new(registry: UsbRegistry, pool: SqlitePool) -> Self {
        Self { registry, pool }
    }

    pub async fn lease_seconds(&self) -> u64 {
        let val: Option<i64> =
            sqlx::query_scalar("SELECT idle_release_seconds FROM settings WHERE id = 1")
                .fetch_optional(&self.pool)
                .await
                .unwrap_or(None);
        val.unwrap_or(60).max(10) as u64
    }

    pub async fn attach(&self, printer_id: &str, client_name: &str, lease: u64) -> Result<(String, u64), String> {
        host::attach(&self.registry, printer_id, client_name, lease).await
    }

    pub async fn detach(&self, printer_id: &str, client_name: &str) -> Result<(), String> {
        host::detach(&self.registry, printer_id, client_name).await
    }

    pub async fn extend_lease(&self, printer_id: &str, client_name: &str) {
        let lease = self.lease_seconds().await;
        host::extend_lease(&self.registry, printer_id, client_name, lease).await;
    }
}
