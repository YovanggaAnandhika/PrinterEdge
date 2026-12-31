use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Copy, Serialize, Deserialize, PartialEq, Eq)]
pub enum PrinterMode {
    VirtualUsb,
    Network,
}

impl Default for PrinterMode {
    fn default() -> Self {
        Self::VirtualUsb
    }
}
