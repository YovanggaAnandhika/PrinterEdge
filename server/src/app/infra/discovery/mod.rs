use mdns_sd::{ServiceDaemon, ServiceInfo};
use std::collections::HashMap;
use tracing::{info, warn};

const SERVICE_TYPE: &str = "_printedge._tcp.local.";

pub struct MdnsBroadcaster {
    daemon: ServiceDaemon,
    instance_name: String,
    port: u16,
}

impl MdnsBroadcaster {
    pub fn start(server_name: &str, port: u16) -> Result<Self, String> {
        let daemon = ServiceDaemon::new().map_err(|e| format!("mdns init failed: {e}"))?;
        let broadcaster = Self {
            daemon,
            instance_name: server_name.to_string(),
            port,
        };
        broadcaster.publish(0);
        Ok(broadcaster)
    }

    pub fn publish(&self, printer_count: usize) {
        let host_label = self
            .instance_name
            .to_lowercase()
            .replace(|c: char| !c.is_ascii_alphanumeric() && c != '-', "-");
        let host_name = format!("{host_label}.local.");

        let mut props = HashMap::new();
        props.insert("version".to_string(), "0.1.0".to_string());
        props.insert("printers".to_string(), printer_count.to_string());

        match ServiceInfo::new(
            SERVICE_TYPE,
            &self.instance_name,
            &host_name,
            "",
            self.port,
            Some(props),
        ) {
            Ok(info) => {
                let info = info.enable_addr_auto();
                if let Err(e) = self.daemon.register(info) {
                    warn!("mdns register failed: {e}");
                } else {
                    info!(
                        "mDNS broadcasting {} on {} port {} (printers={})",
                        self.instance_name, SERVICE_TYPE, self.port, printer_count
                    );
                }
            }
            Err(e) => warn!("mdns service info error: {e}"),
        }
    }

    pub fn shutdown(&self) {
        let fullname = format!("{}.{}", self.instance_name, SERVICE_TYPE);
        let _ = self.daemon.unregister(&fullname);
        let _ = self.daemon.shutdown();
    }
}
