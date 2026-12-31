use super::model::AdminConfigDto;
use super::repositories::AdminConfigRepository;
use crate::app::infra::database::DbStatus;

#[derive(Clone)]
pub struct AdminServiceImpl {
    repo: AdminConfigRepository,
}

impl AdminServiceImpl {
    pub fn new(repo: AdminConfigRepository) -> Self {
        Self { repo }
    }

    pub async fn get_config(&self) -> AdminConfigDto {
        self.repo.get_config().await
    }

    pub async fn update_config(&self, dto: AdminConfigDto) -> Result<(), String> {
        self.repo.update_config(dto).await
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
