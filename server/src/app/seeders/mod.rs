use crate::app::services::auth::repositories::{now_unix, SessionRepository};
use sqlx::SqlitePool;

pub async fn run(pool: &SqlitePool) -> Result<(), String> {
    sqlx::query(
        "INSERT OR IGNORE INTO settings (id, server_name, idle_release_seconds) VALUES (1, 'PrintEdge-STB', 60)",
    )
    .execute(pool)
    .await
    .map_err(|e| format!("seed settings failed: {e}"))?;

    let now = now_unix() as i64;
    let user_hash = SessionRepository::hash_password("printedge")?;
    let admin_hash = SessionRepository::hash_password("admin")?;

    sqlx::query("INSERT OR IGNORE INTO accounts (role, password_hash, updated_at) VALUES ('user', ?, ?)")
        .bind(user_hash)
        .bind(now)
        .execute(pool)
        .await
        .map_err(|e| format!("seed user account failed: {e}"))?;

    sqlx::query("INSERT OR IGNORE INTO accounts (role, password_hash, updated_at) VALUES ('admin', ?, ?)")
        .bind(admin_hash)
        .bind(now)
        .execute(pool)
        .await
        .map_err(|e| format!("seed admin account failed: {e}"))?;

    Ok(())
}
