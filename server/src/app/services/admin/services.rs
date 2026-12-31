use super::model::AdminConfigDto;
use super::repositories::AdminConfigRepository;
use crate::app::infra::database::DbStatus;
use crate::app::infra::device::UsbRegistry;
use crate::app::infra::discovery::MdnsBroadcaster;
use std::sync::Arc;

#[derive(Clone)]
pub struct AdminServiceImpl {
    repo: AdminConfigRepository,
    registry: UsbRegistry,
    mdns: Option<Arc<MdnsBroadcaster>>,
}

impl AdminServiceImpl {
    pub fn new(
        repo: AdminConfigRepository,
        registry: UsbRegistry,
        mdns: Option<Arc<MdnsBroadcaster>>,
    ) -> Self {
        Self { repo, registry, mdns }
    }

    pub async fn get_config(&self) -> AdminConfigDto {
        self.repo.get_config().await
    }

    pub async fn update_config(&self, dto: AdminConfigDto) -> Result<(), String> {
        let new_name = dto.server_name.clone();
        self.repo.update_config(dto).await?;
        if let Some(mdns) = &self.mdns {
            let count = self.registry.count().await;
            mdns.rename_and_publish(&new_name, count);
        }
        Ok(())
    }

    pub async fn kick_lock(&self, printer_id: &str) -> Result<(), String> {
        self.repo.kick_lock(printer_id).await
    }

    pub async fn db_status(&self) -> Result<DbStatus, String> {
        self.repo.db_status().await
    }

    pub async fn run_seed(&self, demo: bool) -> Result<(), String> {
        self.repo.run_seed(demo).await
    }
}
