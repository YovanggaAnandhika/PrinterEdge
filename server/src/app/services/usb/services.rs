use super::model::AttachResult;
use super::repositories::UsbLockRepository;

#[derive(Clone)]
pub struct UsbServiceImpl {
    repo: UsbLockRepository,
}

impl UsbServiceImpl {
    pub fn new(repo: UsbLockRepository) -> Self {
        Self { repo }
    }

    pub async fn attach(&self, printer_id: &str, client_name: &str) -> AttachResult {
        let lease = self.repo.lease_seconds().await;
        match self.repo.attach(printer_id, client_name, lease).await {
            Ok((bus_id, lease_seconds)) => AttachResult {
                ok: true,
                bus_id,
                usbip_port: 3240,
                lease_seconds,
                message: "attached".to_string(),
            },
            Err(message) => AttachResult {
                ok: false,
                bus_id: String::new(),
                usbip_port: 0,
                lease_seconds: 0,
                message,
            },
        }
    }

    pub async fn detach(&self, printer_id: &str, client_name: &str) -> Result<(), String> {
        self.repo.detach(printer_id, client_name).await
    }

    pub async fn extend_lease(&self, printer_id: &str, client_name: &str) {
        self.repo.extend_lease(printer_id, client_name).await;
    }
}
