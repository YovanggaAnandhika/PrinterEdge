use crate::app::services::auth::repositories::{now_unix, SessionRepository};
use sqlx::SqlitePool;

pub async fn run(pool: &SqlitePool) -> Result<(), String> {
    run_with_mode(pool, false).await
}

pub async fn run_with_mode(pool: &SqlitePool, demo: bool) -> Result<(), String> {
    sqlx::query(
        "INSERT OR IGNORE INTO settings (id, server_name, idle_release_seconds) VALUES (1, 'PrintEdge-STB', 60)",
    )
    .execute(pool)
    .await
    .map_err(|e| format!("seed settings failed: {e}"))?;

    let now = now_unix() as i64;
    let user_hash = SessionRepository::hash_password("123456")?;
    let admin_hash = SessionRepository::hash_password("000000")?;

    sqlx::query(
        "INSERT OR IGNORE INTO accounts (username, role, password_hash, updated_at) VALUES ('user', 'user', ?, ?)",
    )
    .bind(user_hash)
    .bind(now)
    .execute(pool)
    .await
    .map_err(|e| format!("seed user account failed: {e}"))?;

    sqlx::query(
        "INSERT OR IGNORE INTO accounts (username, role, password_hash, updated_at) VALUES ('admin', 'admin', ?, ?)",
    )
    .bind(admin_hash)
    .bind(now)
    .execute(pool)
    .await
    .map_err(|e| format!("seed admin account failed: {e}"))?;

    sqlx::query(
        "INSERT OR IGNORE INTO printers (printer_id, alias, mode) VALUES ('virtual:pdf:001', 'PDF Printer', 'network')",
    )
    .execute(pool)
    .await
    .map_err(|e| format!("seed virtual pdf printer failed: {e}"))?;

    if demo {
        sqlx::query(
            "INSERT OR IGNORE INTO printers (printer_id, alias, mode) VALUES ('04b8:demo:001', 'Epson Kasir Demo', 'virtual_usb')",
        )
        .execute(pool)
        .await
        .map_err(|e| format!("seed demo printer failed: {e}"))?;
    }

    Ok(())
}
