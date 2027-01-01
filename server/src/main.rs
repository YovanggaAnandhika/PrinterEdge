mod app;

use crate::app::infra::database;
use crate::app::infra::device::UsbRegistry;
use crate::app::infra::discovery::MdnsBroadcaster;
use crate::app::seeders;
use crate::app::services::admin::repositories::AdminConfigRepository;
use crate::app::services::admin::services::AdminServiceImpl;
use crate::app::services::auth::repositories::SessionRepository;
use crate::app::services::auth::services::AuthServiceImpl;
use crate::app::services::jobs::repositories::JobRepository;
use crate::app::services::jobs::services::JobServiceImpl;
use crate::app::services::logs::repositories::LogRepository;
use crate::app::services::logs::services::LogServiceImpl;
use crate::app::services::printer::repositories::PrinterRepository;
use crate::app::services::printer::services::PrinterServiceImpl;
use crate::app::services::usb::repositories::UsbLockRepository;
use crate::app::services::usb::services::UsbServiceImpl;
use std::net::SocketAddr;
use tracing::info;

#[tokio::main]
async fn main() -> Result<(), Box<dyn std::error::Error>> {
    tracing_subscriber::fmt()
        .with_env_filter(
            tracing_subscriber::EnvFilter::try_from_default_env()
                .unwrap_or_else(|_| "printedge_server=info".into()),
        )
        .init();

    let db_url = std::env::var("PRINTEDGE_DB")
        .unwrap_or_else(|_| "sqlite://printedge.db?mode=rwc".to_string());
    let grpc_port: u16 = std::env::var("PRINTEDGE_PORT")
        .ok()
        .and_then(|v| v.parse().ok())
        .unwrap_or(50051);

    let pool = database::connect(&db_url).await?;
    database::migrate(&pool).await?;
    seeders::run(&pool).await?;

    let usb_registry = UsbRegistry::new(pool.clone());
    let auth_service = AuthServiceImpl::new(SessionRepository::new(pool.clone()));
    let log_service = LogServiceImpl::new(LogRepository::new(pool.clone()));
    let job_service = JobServiceImpl::new(
        JobRepository::new(pool.clone()),
        usb_registry.clone(),
        log_service.clone(),
    );
    let printer_service =
        PrinterServiceImpl::new(PrinterRepository::new(usb_registry.clone()));
    let usb_service = UsbServiceImpl::new(UsbLockRepository::new(usb_registry.clone(), pool.clone()));
    let admin_repo = AdminConfigRepository::new(pool, usb_registry.clone());
    let server_name = admin_repo.get_config().await.server_name;
    let mdns = MdnsBroadcaster::start(&server_name, grpc_port)
        .ok()
        .map(std::sync::Arc::new);
    let admin_service = AdminServiceImpl::new(admin_repo, usb_registry.clone(), mdns.clone());

    let watch_registry = usb_registry.clone();
    tokio::spawn(async move {
        app::infra::device::watch::run(watch_registry).await;
    });

    let reaper_registry = usb_registry.clone();
    tokio::spawn(async move {
        app::infra::device::host::run_lease_reaper(reaper_registry).await;
    });

    if let Some(broadcaster) = mdns.clone() {
        let count_registry = usb_registry.clone();
        tokio::spawn(async move {
            let mut rx = count_registry.subscribe();
            while rx.recv().await.is_ok() {
                let count = count_registry.count().await;
                broadcaster.publish(count);
            }
        });
    }

    let addr: SocketAddr = format!("0.0.0.0:{grpc_port}").parse()?;
    info!("PrintEdge server '{}' starting on {} (SQLite ready)", server_name, addr);

    tokio::select! {
        res = app::infra::transport::serve(
            addr,
            auth_service,
            printer_service,
            usb_service,
            admin_service,
            log_service,
            job_service,
        ) => {
            if let Some(broadcaster) = &mdns {
                broadcaster.shutdown();
            }
            res?;
        }
        _ = tokio::signal::ctrl_c() => {
            info!("Shutdown signal received, stopping mDNS...");
            if let Some(broadcaster) = &mdns {
                broadcaster.shutdown();
            }
        }
    }
    Ok(())
}
