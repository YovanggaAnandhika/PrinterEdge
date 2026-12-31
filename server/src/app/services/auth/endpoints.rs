use super::model::Role;
use super::services::AuthServiceImpl;
use crate::app::infra::transport::pb::auth::auth_service_server::AuthService;
use crate::app::infra::transport::pb::auth::{
    AccountInfo, ChangePasswordRequest, ChangePasswordResponse, CheckUsernameRequest,
    CheckUsernameResponse, CreateAccountRequest, CreateAccountResponse, DeleteAccountRequest,
    DeleteAccountResponse, ListAccountsRequest, ListAccountsResponse, LoginRequest, LoginResponse,
    Role as PbRole, VerifyRequest, VerifyResponse,
};
use tonic::{Request, Response, Status};

pub struct AuthGrpc {
    pub service: AuthServiceImpl,
}

#[tonic::async_trait]
impl AuthService for AuthGrpc {
    async fn check_username(
        &self,
        req: Request<CheckUsernameRequest>,
    ) -> Result<Response<CheckUsernameResponse>, Status> {
        let username = req.into_inner().username;
        match self.service.check_username(&username).await {
            Some(role) => Ok(Response::new(CheckUsernameResponse {
                exists: true,
                role: to_pb_role(role),
            })),
            None => Ok(Response::new(CheckUsernameResponse {
                exists: false,
                role: PbRole::Unspecified as i32,
            })),
        }
    }

    async fn login(&self, req: Request<LoginRequest>) -> Result<Response<LoginResponse>, Status> {
        let body = req.into_inner();
        let pair = self
            .service
            .login(&body.username, &body.password, &body.client_name)
            .await?;
        Ok(Response::new(LoginResponse {
            token: pair.token,
            role: to_pb_role(pair.role),
            expires_at_unix: pair.expires_at,
        }))
    }

    async fn verify(&self, req: Request<VerifyRequest>) -> Result<Response<VerifyResponse>, Status> {
        let body = req.into_inner();
        match self.service.verify_token(&body.token).await {
            Some(session) => Ok(Response::new(VerifyResponse {
                valid: true,
                role: to_pb_role(session.role),
            })),
            None => Ok(Response::new(VerifyResponse {
                valid: false,
                role: PbRole::Unspecified as i32,
            })),
        }
    }

    async fn change_password(
        &self,
        req: Request<ChangePasswordRequest>,
    ) -> Result<Response<ChangePasswordResponse>, Status> {
        let session = self.service.authorize(req.metadata(), Role::User).await?;
        let body = req.into_inner();
        self.service
            .change_own_password(&session.username, &body.current_password, &body.new_password)
            .await?;
        Ok(Response::new(ChangePasswordResponse { ok: true }))
    }

    async fn list_accounts(
        &self,
        req: Request<ListAccountsRequest>,
    ) -> Result<Response<ListAccountsResponse>, Status> {
        self.service.authorize(req.metadata(), Role::Admin).await?;
        let accounts = self
            .service
            .list_accounts()
            .await
            .into_iter()
            .map(|a| AccountInfo {
                username: a.username,
                role: to_pb_role(a.role),
                updated_at_unix: a.updated_at,
            })
            .collect();
        Ok(Response::new(ListAccountsResponse { accounts }))
    }

    async fn create_account(
        &self,
        req: Request<CreateAccountRequest>,
    ) -> Result<Response<CreateAccountResponse>, Status> {
        self.service.authorize(req.metadata(), Role::Admin).await?;
        let body = req.into_inner();
        let role = if body.role == PbRole::Admin as i32 {
            Role::Admin
        } else {
            Role::User
        };
        self.service
            .create_account(&body.username, role, &body.password)
            .await?;
        Ok(Response::new(CreateAccountResponse { ok: true }))
    }

    async fn delete_account(
        &self,
        req: Request<DeleteAccountRequest>,
    ) -> Result<Response<DeleteAccountResponse>, Status> {
        let session = self.service.authorize(req.metadata(), Role::Admin).await?;
        let body = req.into_inner();
        self.service
            .delete_account(&session.username, &body.username)
            .await?;
        Ok(Response::new(DeleteAccountResponse { ok: true }))
    }
}

fn to_pb_role(role: Role) -> i32 {
    match role {
        Role::Admin => PbRole::Admin as i32,
        Role::User => PbRole::User as i32,
    }
}
