use super::model::Role;
use super::services::AuthServiceImpl;
use crate::app::infra::transport::pb::auth::auth_service_server::AuthService;
use crate::app::infra::transport::pb::auth::{
    ChangePasswordRequest, ChangePasswordResponse, LoginRequest, LoginResponse, Role as PbRole,
    VerifyRequest, VerifyResponse,
};
use tonic::{Request, Response, Status};

pub struct AuthGrpc {
    pub service: AuthServiceImpl,
}

#[tonic::async_trait]
impl AuthService for AuthGrpc {
    async fn login(&self, req: Request<LoginRequest>) -> Result<Response<LoginResponse>, Status> {
        let body = req.into_inner();
        let pair = self.service.login(&body.password, &body.client_name).await?;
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
        self.service.authorize(req.metadata(), Role::Admin).await?;
        let body = req.into_inner();
        let role = if body.target_role == PbRole::Admin as i32 {
            Role::Admin
        } else {
            Role::User
        };
        self.service
            .change_password(role, &body.current_password, &body.new_password)
            .await?;
        Ok(Response::new(ChangePasswordResponse { ok: true }))
    }
}

fn to_pb_role(role: Role) -> i32 {
    match role {
        Role::Admin => PbRole::Admin as i32,
        Role::User => PbRole::User as i32,
    }
}
