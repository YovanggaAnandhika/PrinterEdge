use super::UsbPrinter;
use nusb::transfer::RequestBuffer;
use std::time::Duration;

const USB_CLASS_PRINTER: u8 = 0x07;

pub fn write_and_read(printer: &UsbPrinter, data: &[u8]) -> Result<Vec<u8>, String> {
    if printer.id == "virtual:pdf:001" {
        return write_virtual_pdf(data);
    }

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

fn write_virtual_pdf(data: &[u8]) -> Result<Vec<u8>, String> {
    let dir = std::path::Path::new("pdfs");
    std::fs::create_dir_all(dir).map_err(|e| format!("create pdfs dir failed: {e}"))?;
    let ts = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .unwrap_or_default()
        .as_millis();
    let path = dir.join(format!("print_{ts}.pdf"));

    let out = if data.starts_with(b"%PDF") {
        data.to_vec()
    } else {
        wrap_text_as_pdf(&String::from_utf8_lossy(data))
    };

    std::fs::write(&path, out).map_err(|e| format!("write pdf failed: {e}"))?;
    Ok(format!("PDF saved: {}\n", path.display()).into_bytes())
}

fn wrap_text_as_pdf(text: &str) -> Vec<u8> {
    let mut stream = String::from("BT\n/F1 12 Tf\n50 750 Td\n16 TL\n");
    for line in text.lines().take(40) {
        let escaped = line
            .replace('\\', "\\\\")
            .replace('(', "\\(")
            .replace(')', "\\)");
        stream.push_str(&format!("({escaped}) Tj T*\n"));
    }
    stream.push_str("ET\n");

    let mut pdf = String::from("%PDF-1.4\n");
    let mut offsets = Vec::new();
    let objs = [
        "1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n".to_string(),
        "2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n".to_string(),
        "3 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] /Contents 4 0 R /Resources << /Font << /F1 5 0 R >> >> >>\nendobj\n".to_string(),
        format!("4 0 obj\n<< /Length {} >>\nstream\n{}endstream\nendobj\n", stream.len(), stream),
        "5 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Courier >>\nendobj\n".to_string(),
    ];
    for obj in &objs {
        offsets.push(pdf.len());
        pdf.push_str(obj);
    }
    let xref_pos = pdf.len();
    pdf.push_str(&format!("xref\n0 {}\n0000000000 65535 f \n", objs.len() + 1));
    for off in offsets {
        pdf.push_str(&format!("{off:010} 00000 n \n"));
    }
    pdf.push_str(&format!(
        "trailer\n<< /Size {} /Root 1 0 R >>\nstartxref\n{xref_pos}\n%%EOF\n",
        objs.len() + 1
    ));
    pdf.into_bytes()
}
