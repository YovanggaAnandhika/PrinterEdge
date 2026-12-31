use crate::app::infra::config::PrinterMode;

#[derive(Debug, Clone)]
pub struct PrinterRuleDto {
    pub printer_id: String,
    pub alias: String,
    pub mode: PrinterMode,
}

#[derive(Debug, Clone)]
pub struct AdminConfigDto {
    pub server_name: String,
    pub idle_release_seconds: u64,
    pub rules: Vec<PrinterRuleDto>,
}
