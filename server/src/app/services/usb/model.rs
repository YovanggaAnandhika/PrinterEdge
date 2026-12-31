#[derive(Debug, Clone)]
pub struct AttachResult {
    pub ok: bool,
    pub bus_id: String,
    pub usbip_port: u32,
    pub lease_seconds: u64,
    pub message: String,
}
