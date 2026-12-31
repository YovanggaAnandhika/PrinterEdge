use super::model::{Role, Session, TokenPair};
use super::repositories::SessionRepository;
use tonic::metadata::MetadataMap;
use tonic::Status;

#[derive(Clone)]
pub struct AuthServiceImpl {
    repo: SessionRepository,
}

impl AuthServiceImpl {
    pub fn new(repo: SessionRepository) -> Self {
        Self { repo }
    }

    pub async fn check_username(&self, username: &str) -> Option<Role> {
        self.repo.find_username(username).await
    }

    pub async fn login(
        &self,
        username: &str,
        password: &str,
        client_name: &str,
    ) -> Result<TokenPair, Status> {
        let role = self
            .repo
            .authenticate(username, password)
            .await
            .ok_or_else(|| Status::unauthenticated("invalid username or PIN"))?;

        let name = if client_name.trim().is_empty() {
            username.trim().to_string()
        } else {
            client_name.to_string()
        };

        let (token, expires_at) = self.repo.insert_session(role, name).await;
        Ok(TokenPair {
            token,
            role,
            expires_at,
        })
    }

    pub async fn verify_token(&self, token: &str) -> Option<Session> {
        self.repo.find_valid(token).await
    }

    pub async fn authorize(&self, metadata: &MetadataMap, required: Role) -> Result<Session, Status> {
        let header = metadata
            .get("authorization")
            .and_then(|v| v.to_str().ok())
            .ok_or_else(|| Status::unauthenticated("missing authorization token"))?;

        let token = header.strip_prefix("Bearer ").unwrap_or(header).trim();
        let session = self
            .repo
            .find_valid(token)
            .await
            .ok_or_else(|| Status::unauthenticated("invalid or expired token"))?;

        if required == Role::Admin && session.role != Role::Admin {
            return Err(Status::permission_denied("admin role required"));
        }
        Ok(session)
    }

    pub async fn change_password(
        &self,
        role: Role,
        current_password: &str,
        new_password: &str,
    ) -> Result<(), Status> {
        if new_password.len() < 4 {
            return Err(Status::invalid_argument("password must be at least 4 chars"));
        }
        let new_hash = SessionRepository::hash_password(new_password).map_err(Status::internal)?;
        self.repo
            .update_password(role, current_password, new_hash)
            .await
            .map_err(Status::permission_denied)
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::app::infra::database;
    use crate::app::seeders;

    #[test]
    fn password_hash_and_verify() {
        let hash = SessionRepository::hash_password("secret123").expect("hash");
        assert!(SessionRepository::verify_password("secret123", &hash));
        assert!(!SessionRepository::verify_password("wrong", &hash));
    }

    #[tokio::test]
    async fn token_issue_and_verify() {
        let pool = database::connect("sqlite::memory:").await.expect("db");
        database::migrate(&pool).await.expect("migrate");
        seeders::run(&pool).await.expect("seed");
        let svc = AuthServiceImpl::new(SessionRepository::new(pool));

        assert_eq!(svc.check_username("admin").await, Some(Role::Admin));
        assert_eq!(svc.check_username("unknown").await, None);
        assert!(svc.login("unknown", "000000", "laptop-1").await.is_err());

        let pair = svc.login("admin", "000000", "laptop-1").await.expect("login");
        assert_eq!(pair.role, Role::Admin);
        let session = svc.verify_token(&pair.token).await.expect("valid token");
        assert_eq!(session.client_name, "laptop-1");
        assert!(svc.verify_token("invalid-token").await.is_none());
    }
}
