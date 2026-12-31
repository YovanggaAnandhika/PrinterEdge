use crate::app::infra::config::PrinterMode;
use crate::app::infra::device::{EventKind, UsbPrinter};

#[derive(Debug, Clone)]
pub struct PrinterDto {
    pub device: UsbPrinter,
    pub alias: String,
    pub mode: PrinterMode,
}

#[derive(Debug, Clone)]
pub struct PrinterEventDto {
    pub kind: EventKind,
    pub printer: PrinterDto,
}
