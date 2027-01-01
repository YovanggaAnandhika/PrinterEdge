use super::model::PrintJob;
use super::services::JobServiceImpl;
use crate::app::infra::transport::pb::jobs::job_service_server::JobService;
use crate::app::infra::transport::pb::jobs::{
    ClearCompletedRequest, JobActionRequest, JobActionResponse, JobEvent, ListJobsRequest,
    ListJobsResponse, PrintJobInfo, WatchJobsRequest,
};
use crate::app::services::auth::model::Role;
use crate::app::services::auth::services::AuthServiceImpl;
use std::pin::Pin;
use tokio::sync::mpsc;
use tokio_stream::wrappers::ReceiverStream;
use tokio_stream::Stream;
use tonic::{Request, Response, Status};

pub struct JobGrpc {
    pub auth: AuthServiceImpl,
    pub service: JobServiceImpl,
}

#[tonic::async_trait]
impl JobService for JobGrpc {
    type WatchJobsStream = Pin<Box<dyn Stream<Item = Result<JobEvent, Status>> + Send>>;

    async fn list_jobs(
        &self,
        req: Request<ListJobsRequest>,
    ) -> Result<Response<ListJobsResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let r = req.into_inner();
        let jobs = self
            .service
            .list(&r.printer_id, r.limit)
            .await
            .into_iter()
            .map(to_pb)
            .collect();
        Ok(Response::new(ListJobsResponse { jobs }))
    }

    async fn watch_jobs(
        &self,
        req: Request<WatchJobsRequest>,
    ) -> Result<Response<Self::WatchJobsStream>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let printer_id = req.into_inner().printer_id;
        let mut rx_ev = self.service.subscribe();
        let (tx, rx) = mpsc::channel(64);

        tokio::spawn(async move {
            while let Ok(job) = rx_ev.recv().await {
                if !printer_id.is_empty() && job.printer_id != printer_id {
                    continue;
                }
                if tx
                    .send(Ok(JobEvent {
                        job: Some(to_pb(job)),
                    }))
                    .await
                    .is_err()
                {
                    break;
                }
            }
        });

        Ok(Response::new(Box::pin(ReceiverStream::new(rx))))
    }

    async fn cancel_job(
        &self,
        req: Request<JobActionRequest>,
    ) -> Result<Response<JobActionResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let id = req.into_inner().job_id;
        match self.service.cancel(id).await {
            Ok(msg) => Ok(Response::new(JobActionResponse {
                ok: true,
                message: msg,
            })),
            Err(err) => Ok(Response::new(JobActionResponse {
                ok: false,
                message: err,
            })),
        }
    }

    async fn retry_job(
        &self,
        req: Request<JobActionRequest>,
    ) -> Result<Response<JobActionResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let id = req.into_inner().job_id;
        match self.service.retry(id).await {
            Ok(msg) => Ok(Response::new(JobActionResponse {
                ok: true,
                message: msg,
            })),
            Err(err) => Ok(Response::new(JobActionResponse {
                ok: false,
                message: err,
            })),
        }
    }

    async fn clear_completed(
        &self,
        req: Request<ClearCompletedRequest>,
    ) -> Result<Response<JobActionResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let count = self.service.clear_completed(&req.into_inner().printer_id).await;
        Ok(Response::new(JobActionResponse {
            ok: true,
            message: format!("{count} antrian selesai dibersihkan"),
        }))
    }
}

fn to_pb(j: PrintJob) -> PrintJobInfo {
    PrintJobInfo {
        id: j.id,
        printer_id: j.printer_id,
        client_name: j.client_name,
        title: j.title,
        format: j.format,
        byte_size: j.byte_size,
        status: j.status,
        error_message: j.error_message,
        created_at: j.created_at,
        updated_at: j.updated_at,
    }
}
