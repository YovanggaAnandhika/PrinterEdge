use super::model::{AdminConfigDto, PrinterRuleDto};
use super::services::AdminServiceImpl;
use crate::app::infra::config::PrinterMode;
use crate::app::infra::transport::pb::admin::admin_service_server::AdminService;
use crate::app::infra::transport::pb::admin::{
    DbStatusResponse, GetConfigRequest, GetDbStatusRequest, KickLockRequest, KickLockResponse,
    PrinterRule as PbPrinterRule, RunSeedRequest, RunSeedResponse, SeedMode, ServerConfig,
    UpdateConfigRequest, UpdateConfigResponse,
};
use crate::app::infra::transport::pb::printer::PrinterMode as PbPrinterMode;
use crate::app::services::auth::model::Role;
use crate::app::services::auth::services::AuthServiceImpl;
use tonic::{Request, Response, Status};

pub struct AdminGrpc {
    pub auth: AuthServiceImpl,
    pub service: AdminServiceImpl,
}

#[tonic::async_trait]
impl AdminService for AdminGrpc {
    async fn get_config(
        &self,
        req: Request<GetConfigRequest>,
    ) -> Result<Response<ServerConfig>, Status> {
        self.auth.authorize(req.metadata(), Role::Admin).await?;
        let dto = self.service.get_config().await;
        let rules = dto
            .rules
            .into_iter()
            .map(|r| PbPrinterRule {
                printer_id: r.printer_id,
                alias: r.alias,
                mode: match r.mode {
                    PrinterMode::VirtualUsb => PbPrinterMode::VirtualUsb as i32,
                    PrinterMode::Network => PbPrinterMode::Network as i32,
                },
            })
            .collect();

        Ok(Response::new(ServerConfig {
            server_name: dto.server_name,
            idle_release_seconds: dto.idle_release_seconds,
            rules,
        }))
    }

    async fn update_config(
        &self,
        req: Request<UpdateConfigRequest>,
    ) -> Result<Response<UpdateConfigResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::Admin).await?;
        let Some(new_cfg) = req.into_inner().config else {
            return Err(Status::invalid_argument("missing config"));
        };

        let rules = new_cfg
            .rules
            .into_iter()
            .map(|r| PrinterRuleDto {
                printer_id: r.printer_id,
                alias: r.alias,
                mode: if r.mode == PbPrinterMode::Network as i32 {
                    PrinterMode::Network
                } else {
                    PrinterMode::VirtualUsb
                },
            })
            .collect();

        self.service
            .update_config(AdminConfigDto {
                server_name: new_cfg.server_name,
                idle_release_seconds: new_cfg.idle_release_seconds,
                rules,
            })
            .await
            .map_err(Status::internal)?;

        Ok(Response::new(UpdateConfigResponse { ok: true }))
    }

    async fn kick_lock(
        &self,
        req: Request<KickLockRequest>,
    ) -> Result<Response<KickLockResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::Admin).await?;
        let body = req.into_inner();
        self.service
            .kick_lock(&body.printer_id)
            .await
            .map_err(Status::not_found)?;
        Ok(Response::new(KickLockResponse { ok: true }))
    }

    async fn get_db_status(
        &self,
        req: Request<GetDbStatusRequest>,
    ) -> Result<Response<DbStatusResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::Admin).await?;
        let st = self.service.db_status().await.map_err(Status::internal)?;
        Ok(Response::new(DbStatusResponse {
            driver: st.driver,
            migrations_applied: st.migrations_applied,
            total_logs: st.total_logs,
        }))
    }

    async fn run_seed(
        &self,
        req: Request<RunSeedRequest>,
    ) -> Result<Response<RunSeedResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::Admin).await?;
        let demo = req.into_inner().mode == SeedMode::Demo as i32;
        self.service.run_seed(demo).await.map_err(Status::internal)?;
        Ok(Response::new(RunSeedResponse { ok: true }))
    }
}
