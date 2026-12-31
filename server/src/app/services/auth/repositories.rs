use super::model::{AccountDto, Role, Session};
use argon2::password_hash::rand_core::OsRng;
use argon2::password_hash::{PasswordHash, PasswordHasher, PasswordVerifier, SaltString};
use argon2::Argon2;
use rand::RngCore;
use sqlx::SqlitePool;
use std::collections::HashMap;
use std::sync::Arc;
use std::time::{SystemTime, UNIX_EPOCH};
use tokio::sync::RwLock;

#[derive(Clone)]
pub struct SessionRepository {
    sessions: Arc<RwLock<HashMap<String, Session>>>,
    pool: SqlitePool,
}

impl SessionRepository {
    pub fn new(pool: SqlitePool) -> Self {
        Self {
            sessions: Arc::new(RwLock::new(HashMap::new())),
            pool,
        }
    }

    pub fn hash_password(password: &str) -> Result<String, String> {
        let salt = SaltString::generate(&mut OsRng);
        Argon2::default()
            .hash_password(password.as_bytes(), &salt)
            .map(|h| h.to_string())
            .map_err(|e| format!("hash error: {e}"))
    }

    pub fn verify_password(password: &str, hash: &str) -> bool {
        let Ok(parsed) = PasswordHash::new(hash) else {
            return false;
        };
        Argon2::default()
            .verify_password(password.as_bytes(), &parsed)
            .is_ok()
    }

    pub async fn find_username(&self, username: &str) -> Option<Role> {
        let row: Option<(String,)> =
            sqlx::query_as("SELECT role FROM accounts WHERE username = ?")
                .bind(username.trim())
                .fetch_optional(&self.pool)
                .await
                .unwrap_or(None);

        row.map(|(r,)| if r == "admin" { Role::Admin } else { Role::User })
    }

    pub async fn authenticate(&self, username: &str, password: &str) -> Option<Role> {
        let row: Option<(String, String)> =
            sqlx::query_as("SELECT role, password_hash FROM accounts WHERE username = ?")
                .bind(username.trim())
                .fetch_optional(&self.pool)
                .await
                .unwrap_or(None);

        let (role_str, hash) = row?;
        if !Self::verify_password(password, &hash) {
            return None;
        }
        Some(if role_str == "admin" {
            Role::Admin
        } else {
            Role::User
        })
    }

    pub async fn update_own_password(&self, username: &str, current: &str, new_hash: String) -> Result<(), String> {
        let existing: Option<(String,)> =
            sqlx::query_as("SELECT password_hash FROM accounts WHERE username = ?")
                .bind(username.trim())
                .fetch_optional(&self.pool)
                .await
                .map_err(|e| format!("db error: {e}"))?;

        let Some((hash,)) = existing else {
            return Err("account not found".to_string());
        };
        if !Self::verify_password(current, &hash) {
            return Err("PIN saat ini salah".to_string());
        }

        sqlx::query("UPDATE accounts SET password_hash = ?, updated_at = ? WHERE username = ?")
            .bind(new_hash)
            .bind(now_unix() as i64)
            .bind(username.trim())
            .execute(&self.pool)
            .await
            .map_err(|e| format!("db update error: {e}"))?;
        Ok(())
    }

    pub async fn list_accounts(&self) -> Vec<AccountDto> {
        let rows: Vec<(String, String, i64)> =
            sqlx::query_as("SELECT username, role, updated_at FROM accounts ORDER BY username")
                .fetch_all(&self.pool)
                .await
                .unwrap_or_default();

        rows.into_iter()
            .map(|(username, role, updated_at)| AccountDto {
                username,
                role: if role == "admin" { Role::Admin } else { Role::User },
                updated_at: updated_at.max(0) as u64,
            })
            .collect()
    }

    pub async fn upsert_account(&self, username: &str, role: Role, hash: String) -> Result<(), String> {
        let role_str = match role {
            Role::Admin => "admin",
            Role::User => "user",
        };
        sqlx::query(
            "INSERT INTO accounts (username, role, password_hash, updated_at) VALUES (?, ?, ?, ?) \
             ON CONFLICT(username) DO UPDATE SET role = excluded.role, password_hash = excluded.password_hash, updated_at = excluded.updated_at",
        )
        .bind(username.trim())
        .bind(role_str)
        .bind(hash)
        .bind(now_unix() as i64)
        .execute(&self.pool)
        .await
        .map_err(|e| format!("db error: {e}"))?;
        Ok(())
    }

    pub async fn delete_account(&self, username: &str) -> Result<(), String> {
        sqlx::query("DELETE FROM accounts WHERE username = ?")
            .bind(username.trim())
            .execute(&self.pool)
            .await
            .map_err(|e| format!("db error: {e}"))?;
        Ok(())
    }

    pub async fn insert_session(&self, username: String, role: Role, client_name: String) -> (String, u64) {
        let mut bytes = [0u8; 24];
        rand::thread_rng().fill_bytes(&mut bytes);
        let token: String = bytes.iter().map(|b| format!("{b:02x}")).collect();
        let expires_at = now_unix() + 604_800;
        let role_str = if matches!(role, Role::Admin) { "admin" } else { "user" };
        let _ = sqlx::query(
            "INSERT OR REPLACE INTO sessions (token, username, role, client_name, expires_at) VALUES (?, ?, ?, ?, ?)",
        )
        .bind(&token)
        .bind(&username)
        .bind(role_str)
        .bind(&client_name)
        .bind(expires_at as i64)
        .execute(&self.pool)
        .await;
        self.sessions.write().await.insert(
            token.clone(),
            Session {
                username,
                role,
                client_name,
                expires_at,
            },
        );
        (token, expires_at)
    }

    pub async fn find_valid(&self, token: &str) -> Option<Session> {
        let now = now_unix();
        {
            let mut guard = self.sessions.write().await;
            if let Some(session) = guard.get(token) {
                if session.expires_at > now {
                    return Some(session.clone());
                }
                guard.remove(token);
            }
        }
        let row: Option<(String, String, String, i64)> = sqlx::query_as(
            "SELECT username, role, client_name, expires_at FROM sessions WHERE token = ? AND expires_at > ?",
        )
        .bind(token)
        .bind(now as i64)
        .fetch_optional(&self.pool)
        .await
        .ok()
        .flatten();
        if let Some((username, role_str, client_name, exp)) = row {
            let role = if role_str == "admin" { Role::Admin } else { Role::User };
            let session = Session {
                username,
                role,
                client_name,
                expires_at: exp.max(0) as u64,
            };
            self.sessions.write().await.insert(token.to_string(), session.clone());
            return Some(session);
        }
        None
    }
}

pub fn now_unix() -> u64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_secs()
}
