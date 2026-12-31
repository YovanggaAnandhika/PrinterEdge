use super::model::{Role, Session};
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

    pub async fn update_password(&self, role: Role, current: &str, new_hash: String) -> Result<(), String> {
        let role_key = match role {
            Role::Admin => "admin",
            Role::User => "user",
        };
        let existing: Option<(String,)> =
            sqlx::query_as("SELECT password_hash FROM accounts WHERE role = ?")
                .bind(role_key)
                .fetch_optional(&self.pool)
                .await
                .map_err(|e| format!("db error: {e}"))?;

        let Some((hash,)) = existing else {
            return Err("account not found".to_string());
        };
        if !Self::verify_password(current, &hash) {
            return Err("current password mismatch".to_string());
        }

        sqlx::query("UPDATE accounts SET password_hash = ?, updated_at = ? WHERE role = ?")
            .bind(new_hash)
            .bind(now_unix() as i64)
            .bind(role_key)
            .execute(&self.pool)
            .await
            .map_err(|e| format!("db update error: {e}"))?;
        Ok(())
    }

    pub async fn insert_session(&self, role: Role, client_name: String) -> (String, u64) {
        let mut bytes = [0u8; 24];
        rand::thread_rng().fill_bytes(&mut bytes);
        let token: String = bytes.iter().map(|b| format!("{b:02x}")).collect();
        let expires_at = now_unix() + 86_400;
        self.sessions.write().await.insert(
            token.clone(),
            Session {
                role,
                client_name,
                expires_at,
            },
        );
        (token, expires_at)
    }

    pub async fn find_valid(&self, token: &str) -> Option<Session> {
        let now = now_unix();
        let mut guard = self.sessions.write().await;
        if let Some(session) = guard.get(token) {
            if session.expires_at > now {
                return Some(session.clone());
            }
            guard.remove(token);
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
