use super::{EventKind, UsbPrinter, UsbRegistry};
use futures_lite::StreamExt;
use nusb::hotplug::HotplugEvent;
use nusb::DeviceInfo;
use std::collections::HashMap;
use tracing::{info, warn};

const USB_CLASS_PRINTER: u8 = 0x07;
const EPSON_VENDOR_ID: u16 = 0x04b8;

pub async fn run(registry: UsbRegistry) {
    registry
        .upsert(default_pdf_printer(), EventKind::Connected)
        .await;

    let mut tracked: HashMap<String, UsbPrinter> = HashMap::new();
    refresh_all(&registry, &mut tracked).await;

    let mut hotplug = match nusb::watch_devices() {
        Ok(stream) => stream,
        Err(e) => {
            warn!("nusb watch_devices unavailable ({e}); falling back to 3s polling");
            loop {
                tokio::time::sleep(std::time::Duration::from_secs(3)).await;
                refresh_all(&registry, &mut tracked).await;
            }
        }
    };

    while let Some(event) = hotplug.next().await {
        match event {
            HotplugEvent::Connected(dev) => {
                if let Some(printer) = to_printer(&dev, tracked.len() as u16) {
                    info!(
                        "USB printer connected: {} ({:04x}:{:04x}) [{}]",
                        printer.product, printer.vendor_id, printer.product_id, printer.id
                    );
                    tracked.insert(printer.id.clone(), printer.clone());
                    registry.upsert(printer, EventKind::Connected).await;
                }
            }
            HotplugEvent::Disconnected(_dev_id) => {
                refresh_all(&registry, &mut tracked).await;
            }
        }
    }
}

async fn refresh_all(registry: &UsbRegistry, tracked: &mut HashMap<String, UsbPrinter>) {
    let Ok(devices) = nusb::list_devices() else {
        return;
    };

    let mut current: HashMap<String, UsbPrinter> = HashMap::new();
    for (idx, dev) in devices.enumerate() {
        if let Some(printer) = to_printer(&dev, idx as u16) {
            current.insert(printer.id.clone(), printer);
        }
    }

    let removed: Vec<String> = tracked
        .keys()
        .filter(|id| !current.contains_key(*id))
        .cloned()
        .collect();

    for id in removed {
        info!("USB printer disconnected: {id}");
        if let Some(old) = tracked.remove(&id) {
            super::host::unbind_usbip(&old.bus_id);
        }
        registry.remove(&id).await;
    }

    for (id, printer) in current {
        if !tracked.contains_key(&id) {
            info!(
                "USB printer detected: {} ({:04x}:{:04x}) [{}]",
                printer.product, printer.vendor_id, printer.product_id, id
            );
            tracked.insert(id, printer.clone());
            registry.upsert(printer, EventKind::Connected).await;
        }
    }
}

fn to_printer(dev: &DeviceInfo, index: u16) -> Option<UsbPrinter> {
    if !is_printer_device(dev) {
        return None;
    }

    let vid = dev.vendor_id();
    let pid = dev.product_id();
    let serial = dev.serial_number().unwrap_or("").to_string();
    let manufacturer = dev.manufacturer_string().unwrap_or("Unknown").to_string();
    let product = dev.product_string().unwrap_or("USB Printer").to_string();
    let bus_id = resolve_sysfs_bus_id(dev.bus_number(), dev.device_address())
        .unwrap_or_else(|| format!("{}-{}", dev.bus_number(), dev.device_address()));

    let id = if serial.is_empty() {
        format!("{vid:04x}:{pid:04x}:{bus_id}")
    } else {
        format!("{vid:04x}:{pid:04x}:{serial}")
    };

    let caps = crate::app::infra::protocol::detect_capabilities(dev);

    Some(UsbPrinter {
        id,
        vendor_id: vid,
        product_id: pid,
        serial,
        manufacturer,
        product,
        bus_id,
        locked_by: None,
        lease_expires_at: 0,
        raw_port: 9100 + index,
        ieee1284_id: caps.ieee1284_id,
        protocols: caps.protocols,
    })
}

fn is_printer_device(dev: &DeviceInfo) -> bool {
    if dev.class() == USB_CLASS_PRINTER {
        return true;
    }
    if dev.interfaces().any(|iface| iface.class() == USB_CLASS_PRINTER) {
        return true;
    }
    dev.vendor_id() == EPSON_VENDOR_ID && dev.class() != 0x09
}

#[cfg(target_os = "linux")]
fn resolve_sysfs_bus_id(bus_num: u8, dev_num: u8) -> Option<String> {
    let entries = std::fs::read_dir("/sys/bus/usb/devices").ok()?;
    for entry in entries.flatten() {
        let name = entry.file_name().to_string_lossy().to_string();
        if name.contains(':') || name.starts_with("usb") {
            continue;
        }
        let path = entry.path();
        let b: u8 = std::fs::read_to_string(path.join("busnum")).ok()?.trim().parse().ok()?;
        let d: u8 = std::fs::read_to_string(path.join("devnum")).ok()?.trim().parse().ok()?;
        if b == bus_num && d == dev_num {
            return Some(name);
        }
    }
    None
}

#[cfg(not(target_os = "linux"))]
fn resolve_sysfs_bus_id(_bus_num: u8, _dev_num: u8) -> Option<String> {
    None
}

fn default_pdf_printer() -> UsbPrinter {
    let caps = crate::app::infra::protocol::virtual_pdf_capabilities();
    UsbPrinter {
        id: "virtual:pdf:001".to_string(),
        vendor_id: 0x0000,
        product_id: 0x0001,
        serial: "PDF-001".to_string(),
        manufacturer: "PrintEdge".to_string(),
        product: "PDF Printer".to_string(),
        bus_id: "virtual-pdf".to_string(),
        locked_by: None,
        lease_expires_at: 0,
        raw_port: 9199,
        ieee1284_id: caps.ieee1284_id,
        protocols: caps.protocols,
    }
}
