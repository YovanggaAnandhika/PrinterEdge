use super::services::LogServiceImpl;
use crate::app::infra::transport::pb::logs::log_service_server::LogService;
use crate::app::infra::transport::pb::logs::{ListLogsRequest, ListLogsResponse, PrintLogEntry};
use crate::app::services::auth::model::Role;
use crate::app::services::auth::services::AuthServiceImpl;
use tonic::{Request, Response, Status};

pub struct LogGrpc {
    pub auth: AuthServiceImpl,
    pub service: LogServiceImpl,
}

#[tonic::async_trait]
impl LogService for LogGrpc {
    async fn list_logs(
        &self,
        req: Request<ListLogsRequest>,
    ) -> Result<Response<ListLogsResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::Admin).await?;
        let logs = self
            .service
            .list(req.into_inner().limit)
            .await
            .into_iter()
            .map(|l| PrintLogEntry {
                id: l.id,
                printer_id: l.printer_id,
                client_name: l.client_name,
                bytes_count: l.bytes_count,
                status: l.status,
                created_at_unix: l.created_at,
            })
            .collect();
        Ok(Response::new(ListLogsResponse { logs }))
    }
}
