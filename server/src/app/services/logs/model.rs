#[derive(Debug, Clone)]
pub struct PrintLogDto {
    pub id: i64,
    pub printer_id: String,
    pub client_name: String,
    pub bytes_count: u64,
    pub status: String,
    pub created_at: u64,
}
