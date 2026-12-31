use mdns_sd::{ServiceDaemon, ServiceInfo};
use std::collections::HashMap;
use std::sync::RwLock;
use tracing::{info, warn};

const SERVICE_TYPE: &str = "_printedge._tcp.local.";

pub struct MdnsBroadcaster {
    daemon: ServiceDaemon,
    instance_name: RwLock<String>,
    port: u16,
}

impl MdnsBroadcaster {
    pub fn start(server_name: &str, port: u16) -> Result<Self, String> {
        let daemon = ServiceDaemon::new().map_err(|e| format!("mdns init failed: {e}"))?;
        let broadcaster = Self {
            daemon,
            instance_name: RwLock::new(server_name.to_string()),
            port,
        };
        broadcaster.publish(0);
        Ok(broadcaster)
    }

    pub fn rename_and_publish(&self, new_name: &str, printer_count: usize) {
        let trimmed = new_name.trim();
        if trimmed.is_empty() {
            return;
        }
        {
            let mut guard = self.instance_name.write().unwrap();
            if *guard != trimmed {
                let old_full = format!("{}.{}", *guard, SERVICE_TYPE);
                let _ = self.daemon.unregister(&old_full);
                *guard = trimmed.to_string();
            }
        }
        self.publish(printer_count);
    }

    pub fn publish(&self, printer_count: usize) {
        let instance_name = self.instance_name.read().unwrap().clone();
        let host_label = instance_name
            .to_lowercase()
            .replace(|c: char| !c.is_ascii_alphanumeric() && c != '-', "-");
        let host_name = format!("{host_label}.local.");

        let mut props = HashMap::new();
        props.insert("version".to_string(), "0.1.0".to_string());
        props.insert("printers".to_string(), printer_count.to_string());

        match ServiceInfo::new(
            SERVICE_TYPE,
            &instance_name,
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
                        instance_name, SERVICE_TYPE, self.port, printer_count
                    );
                }
            }
            Err(e) => warn!("mdns service info error: {e}"),
        }
    }

    pub fn shutdown(&self) {
        let instance_name = self.instance_name.read().unwrap().clone();
        let fullname = format!("{}.{}", instance_name, SERVICE_TYPE);
        let _ = self.daemon.unregister(&fullname);
        let _ = self.daemon.shutdown();
    }
}
