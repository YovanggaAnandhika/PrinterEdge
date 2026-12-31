use sqlx::migrate::Migrator;
use sqlx::sqlite::{SqliteConnectOptions, SqliteJournalMode, SqlitePoolOptions};
use sqlx::SqlitePool;
use std::str::FromStr;

pub static MIGRATOR: Migrator = sqlx::migrate!("./migrations");

#[derive(Debug, Clone)]
pub struct DbStatus {
    pub driver: String,
    pub migrations_applied: u32,
    pub total_logs: u64,
}

pub async fn connect(database_url: &str) -> Result<SqlitePool, sqlx::Error> {
    let options = SqliteConnectOptions::from_str(database_url)?
        .create_if_missing(true)
        .journal_mode(SqliteJournalMode::Wal)
        .foreign_keys(true);

    SqlitePoolOptions::new()
        .max_connections(5)
        .connect_with(options)
        .await
}

pub async fn migrate(pool: &SqlitePool) -> Result<(), sqlx::migrate::MigrateError> {
    MIGRATOR.run(pool).await
}

pub async fn status(pool: &SqlitePool) -> Result<DbStatus, sqlx::Error> {
    let migrations_applied: i64 =
        sqlx::query_scalar("SELECT COUNT(*) FROM _sqlx_migrations WHERE success = 1")
            .fetch_one(pool)
            .await
            .unwrap_or(0);
    let total_logs: i64 = sqlx::query_scalar("SELECT COUNT(*) FROM print_logs")
        .fetch_one(pool)
        .await
        .unwrap_or(0);

    Ok(DbStatus {
        driver: "sqlite".to_string(),
        migrations_applied: migrations_applied as u32,
        total_logs: total_logs as u64,
    })
}
