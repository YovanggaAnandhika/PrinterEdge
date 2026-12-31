use super::UsbRegistry;
use std::process::Command;
use std::time::{SystemTime, UNIX_EPOCH};
use tracing::{info, warn};

pub async fn attach(
    registry: &UsbRegistry,
    printer_id: &str,
    client_name: &str,
    lease_seconds: u64,
) -> Result<(String, u64), String> {
    let printer = registry
        .get(printer_id)
        .await
        .ok_or_else(|| "printer not found".to_string())?;

    let now = now_unix();
    if let Some(ref owner) = printer.locked_by {
        if owner != client_name && printer.lease_expires_at > now {
            return Err(format!("printer is currently locked by {owner}"));
        }
    }

    bind_usbip(&printer.bus_id);
    let expires_at = now + lease_seconds;
    registry
        .set_lock(printer_id, Some(client_name.to_string()), expires_at)
        .await;

    info!("USB/IP attached {} to {} (lease {}s)", printer_id, client_name, lease_seconds);
    Ok((printer.bus_id, lease_seconds))
}

pub async fn detach(registry: &UsbRegistry, printer_id: &str, client_name: &str) -> Result<(), String> {
    let printer = registry
        .get(printer_id)
        .await
        .ok_or_else(|| "printer not found".to_string())?;

    if let Some(ref owner) = printer.locked_by {
        if owner != client_name {
            return Err(format!("locked by another client: {owner}"));
        }
    }

    unbind_usbip(&printer.bus_id);
    registry.set_lock(printer_id, None, 0).await;
    info!("USB/IP detached {} from {}", printer_id, client_name);
    Ok(())
}

pub async fn kick(registry: &UsbRegistry, printer_id: &str) -> Result<(), String> {
    let printer = registry
        .get(printer_id)
        .await
        .ok_or_else(|| "printer not found".to_string())?;

    unbind_usbip(&printer.bus_id);
    registry.set_lock(printer_id, None, 0).await;
    info!("Admin kicked USB lock on {}", printer_id);
    Ok(())
}

pub async fn extend_lease(registry: &UsbRegistry, printer_id: &str, client_name: &str, lease_seconds: u64) {
    if let Some(printer) = registry.get(printer_id).await {
        if printer.locked_by.as_deref() == Some(client_name) {
            registry
                .set_lock(printer_id, Some(client_name.to_string()), now_unix() + lease_seconds)
                .await;
        }
    }
}

pub async fn run_lease_reaper(registry: UsbRegistry) {
    let mut rx = registry.subscribe();
    loop {
        let now = now_unix();
        let mut next_exp: Option<u64> = None;

        for printer in registry.list().await {
            if printer.locked_by.is_some() && printer.lease_expires_at > 0 {
                if printer.lease_expires_at <= now {
                    info!("Idle lease expired for {}, releasing lock", printer.id);
                    unbind_usbip(&printer.bus_id);
                    registry.set_lock(&printer.id, None, 0).await;
                } else {
                    next_exp = Some(match next_exp {
                        Some(cur) => cur.min(printer.lease_expires_at),
                        None => printer.lease_expires_at,
                    });
                }
            }
        }

        match next_exp {
            Some(exp) => {
                let wait_secs = exp.saturating_sub(now_unix());
                let deadline = tokio::time::Instant::now() + std::time::Duration::from_secs(wait_secs);
                tokio::select! {
                    _ = tokio::time::sleep_until(deadline) => {}
                    _ = rx.recv() => {}
                }
            }
            None => {
                let _ = rx.recv().await;
            }
        }
    }
}

fn bind_usbip(bus_id: &str) {
    if cfg!(target_os = "linux") {
        if let Err(e) = Command::new("usbip").args(["bind", "-b", bus_id]).output() {
            warn!("usbip bind {bus_id} skipped: {e}");
        }
    }
}

pub fn unbind_usbip(bus_id: &str) {
    if cfg!(target_os = "linux") {
        if let Err(e) = Command::new("usbip").args(["unbind", "-b", bus_id]).output() {
            warn!("usbip unbind {bus_id} skipped: {e}");
        }
    }
}

fn now_unix() -> u64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_secs()
}
