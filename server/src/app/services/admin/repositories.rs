use super::model::{AdminConfigDto, PrinterRuleDto};
use crate::app::infra::config::PrinterMode;
use crate::app::infra::database::{self, DbStatus};
use crate::app::infra::device::{host, UsbRegistry};
use crate::app::seeders;
use sqlx::SqlitePool;

#[derive(Clone)]
pub struct AdminConfigRepository {
    pool: SqlitePool,
    registry: UsbRegistry,
}

impl AdminConfigRepository {
    pub fn new(pool: SqlitePool, registry: UsbRegistry) -> Self {
        Self { pool, registry }
    }

    pub async fn get_config(&self) -> AdminConfigDto {
        let setting: Option<(String, i64)> =
            sqlx::query_as("SELECT server_name, idle_release_seconds FROM settings WHERE id = 1")
                .fetch_optional(&self.pool)
                .await
                .unwrap_or(None);

        let (server_name, idle_release_seconds) = match setting {
            Some((name, idle)) => (name, idle.max(10) as u64),
            None => ("PrintEdge-STB".to_string(), 60),
        };

        let rule_rows: Vec<(String, String, String)> =
            sqlx::query_as("SELECT printer_id, alias, mode FROM printers ORDER BY printer_id")
                .fetch_all(&self.pool)
                .await
                .unwrap_or_default();

        let rules = rule_rows
            .into_iter()
            .map(|(printer_id, alias, mode)| PrinterRuleDto {
                printer_id,
                alias,
                mode: if mode == "network" {
                    PrinterMode::Network
                } else {
                    PrinterMode::VirtualUsb
                },
            })
            .collect();

        AdminConfigDto {
            server_name,
            idle_release_seconds,
            rules,
        }
    }

    pub async fn update_config(&self, dto: AdminConfigDto) -> Result<(), String> {
        if !dto.server_name.trim().is_empty() {
            sqlx::query("UPDATE settings SET server_name = ? WHERE id = 1")
                .bind(dto.server_name.trim())
                .execute(&self.pool)
                .await
                .map_err(|e| format!("db error: {e}"))?;
        }
        if dto.idle_release_seconds > 0 {
            sqlx::query("UPDATE settings SET idle_release_seconds = ? WHERE id = 1")
                .bind(dto.idle_release_seconds as i64)
                .execute(&self.pool)
                .await
                .map_err(|e| format!("db error: {e}"))?;
        }
        for rule in dto.rules {
            let mode_str = match rule.mode {
                PrinterMode::Network => "network",
                PrinterMode::VirtualUsb => "virtual_usb",
            };
            sqlx::query(
                "INSERT INTO printers (printer_id, alias, mode) VALUES (?, ?, ?) \
                 ON CONFLICT(printer_id) DO UPDATE SET alias = excluded.alias, mode = excluded.mode",
            )
            .bind(rule.printer_id)
            .bind(rule.alias)
            .bind(mode_str)
            .execute(&self.pool)
            .await
            .map_err(|e| format!("db error: {e}"))?;
        }
        Ok(())
    }

    pub async fn kick_lock(&self, printer_id: &str) -> Result<(), String> {
        host::kick(&self.registry, printer_id).await
    }

    pub async fn db_status(&self) -> Result<DbStatus, String> {
        database::status(&self.pool)
            .await
            .map_err(|e| format!("db status error: {e}"))
    }

    pub async fn run_seed(&self, demo: bool) -> Result<(), String> {
        seeders::run_with_mode(&self.pool, demo).await
    }
}
