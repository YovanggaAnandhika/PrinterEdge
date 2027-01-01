pub mod pb {
    pub mod auth {
        tonic::include_proto!("printedge.auth");
    }
    pub mod printer {
        tonic::include_proto!("printedge.printer");
    }
    pub mod usb {
        tonic::include_proto!("printedge.usb");
    }
    pub mod admin {
        tonic::include_proto!("printedge.admin");
    }
    pub mod jobs {
        tonic::include_proto!("printedge.jobs");
    }
    pub mod logs {
        tonic::include_proto!("printedge.logs");
    }
}

use crate::app::services::admin::endpoints::AdminGrpc;
use crate::app::services::admin::services::AdminServiceImpl;
use crate::app::services::auth::endpoints::AuthGrpc;
use crate::app::services::auth::services::AuthServiceImpl;
use crate::app::services::jobs::endpoints::JobGrpc;
use crate::app::services::jobs::services::JobServiceImpl;
use crate::app::services::logs::endpoints::LogGrpc;
use crate::app::services::logs::services::LogServiceImpl;
use crate::app::services::printer::endpoints::PrinterGrpc;
use crate::app::services::printer::services::PrinterServiceImpl;
use crate::app::services::usb::endpoints::UsbGrpc;
use crate::app::services::usb::services::UsbServiceImpl;
use pb::admin::admin_service_server::AdminServiceServer;
use pb::auth::auth_service_server::AuthServiceServer;
use pb::jobs::job_service_server::JobServiceServer;
use pb::logs::log_service_server::LogServiceServer;
use pb::printer::printer_service_server::PrinterServiceServer;
use pb::usb::usb_service_server::UsbServiceServer;
use std::net::SocketAddr;
use tonic::transport::Server;
use tracing::info;

pub async fn serve(
    addr: SocketAddr,
    auth: AuthServiceImpl,
    printer: PrinterServiceImpl,
    usb: UsbServiceImpl,
    admin: AdminServiceImpl,
    logs: LogServiceImpl,
    jobs: JobServiceImpl,
) -> Result<(), tonic::transport::Error> {
    info!("Transport RPC server listening on {}", addr);
    Server::builder()
        .add_service(AuthServiceServer::new(AuthGrpc { service: auth.clone() }))
        .add_service(PrinterServiceServer::new(PrinterGrpc {
            auth: auth.clone(),
            service: printer,
            jobs: jobs.clone(),
        }))
        .add_service(UsbServiceServer::new(UsbGrpc {
            auth: auth.clone(),
            service: usb,
        }))
        .add_service(AdminServiceServer::new(AdminGrpc {
            auth: auth.clone(),
            service: admin,
        }))
        .add_service(JobServiceServer::new(JobGrpc {
            auth: auth.clone(),
            service: jobs,
        }))
        .add_service(LogServiceServer::new(LogGrpc {
            auth,
            service: logs,
        }))
        .serve(addr)
        .await
}
