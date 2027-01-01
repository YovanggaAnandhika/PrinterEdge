#[derive(Debug, Clone)]
pub struct PrintJob {
    pub id: i64,
    pub printer_id: String,
    pub client_name: String,
    pub title: String,
    pub format: String,
    pub byte_size: u64,
    pub status: String,
    pub error_message: String,
    pub created_at: u64,
    pub updated_at: u64,
}
