use super::UsbPrinter;
use nusb::transfer::RequestBuffer;
use std::time::Duration;

const USB_CLASS_PRINTER: u8 = 0x07;

pub fn write_and_read(printer: &UsbPrinter, data: &[u8]) -> Result<Vec<u8>, String> {
    let dev_info = nusb::list_devices()
        .map_err(|e| format!("usb list error: {e}"))?
        .find(|d| d.vendor_id() == printer.vendor_id && d.product_id() == printer.product_id)
        .ok_or_else(|| "printer not found on usb bus".to_string())?;

    let device = dev_info
        .open()
        .map_err(|e| format!("failed to open usb device: {e}"))?;

    let (iface_num, out_ep, in_ep) = find_printer_endpoints(&device)?;
    let iface = device
        .claim_interface(iface_num)
        .map_err(|e| format!("claim interface {iface_num} failed: {e}"))?;

    if !data.is_empty() {
        let fut = iface.bulk_out(out_ep, data.to_vec());
        let completion = futures_lite::future::block_on(fut);
        completion
            .status
            .map_err(|e| format!("usb bulk out failed: {e}"))?;
    }

    if let Some(ep_in) = in_ep {
        let fut = iface.bulk_in(ep_in, RequestBuffer::new(256));
        let raced = futures_lite::future::block_on(futures_lite::future::or(
            async { Some(fut.await) },
            async {
                std::thread::sleep(Duration::from_millis(80));
                None
            },
        ));
        if let Some(res) = raced {
            if res.status.is_ok() {
                return Ok(res.data);
            }
        }
    }

    Ok(Vec::new())
}

fn find_printer_endpoints(device: &nusb::Device) -> Result<(u8, u8, Option<u8>), String> {
    let config = device
        .active_configuration()
        .map_err(|e| format!("active config error: {e}"))?;

    for group in config.interfaces() {
        for alt in group.alt_settings() {
            if alt.class() == USB_CLASS_PRINTER || alt.class() == 0xff {
                let mut out_ep = None;
                let mut in_ep = None;
                for ep in alt.endpoints() {
                    if ep.transfer_type() == nusb::transfer::EndpointType::Bulk {
                        match ep.direction() {
                            nusb::transfer::Direction::Out => out_ep = Some(ep.address()),
                            nusb::transfer::Direction::In => in_ep = Some(ep.address()),
                        }
                    }
                }
                if let Some(out) = out_ep {
                    return Ok((group.interface_number(), out, in_ep));
                }
            }
        }
    }
    Err("no bulk-out printer endpoint found".to_string())
}
