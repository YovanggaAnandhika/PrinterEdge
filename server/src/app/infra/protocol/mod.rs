pub mod render;

use nusb::transfer::{ControlIn, ControlType, Recipient};
use nusb::DeviceInfo;

const USB_CLASS_PRINTER: u8 = 0x07;
const USB_SUBCLASS_PRINTER: u8 = 0x01;
const USB_PROTOCOL_IPP_USB: u8 = 0x04;

#[derive(Debug, Clone, Default)]
pub struct PrinterCapabilities {
    pub ieee1284_id: String,
    pub protocols: Vec<String>,
}

pub fn detect_capabilities(dev: &DeviceInfo) -> PrinterCapabilities {
    let ipp_usb = dev.interfaces().any(|i| {
        i.class() == USB_CLASS_PRINTER
            && i.subclass() == USB_SUBCLASS_PRINTER
            && i.protocol() == USB_PROTOCOL_IPP_USB
    });

    let ieee1284_id = read_ieee1284_id(dev).unwrap_or_default();
    let mut protocols = parse_ieee1284_protocols(&ieee1284_id);

    if ipp_usb && !protocols.iter().any(|p| p == "IPP-USB") {
        protocols.push("IPP-USB".to_string());
    }
    if protocols.is_empty() {
        protocols = fallback_protocols_by_vendor(dev.vendor_id());
    }
    if !protocols.iter().any(|p| p == "RAW") {
        protocols.push("RAW".to_string());
    }

    PrinterCapabilities {
        ieee1284_id,
        protocols,
    }
}

pub fn virtual_pdf_capabilities() -> PrinterCapabilities {
    PrinterCapabilities {
        ieee1284_id: "MFG:PrintEdge;MDL:PDF Printer;CMD:PDF,PS,TEXT,IMAGE;CLS:PRINTER;"
            .to_string(),
        protocols: vec![
            "PDF".to_string(),
            "PS".to_string(),
            "IMAGE".to_string(),
            "RAW".to_string(),
        ],
    }
}

fn read_ieee1284_id(dev: &DeviceInfo) -> Option<String> {
    let iface_num = dev
        .interfaces()
        .find(|i| i.class() == USB_CLASS_PRINTER)
        .map(|i| i.interface_number())
        .unwrap_or(0);

    let device = dev.open().ok()?;
    let ctrl = ControlIn {
        control_type: ControlType::Class,
        recipient: Recipient::Interface,
        request: 0x00, // IEEE-1284 GET_DEVICE_ID
        value: 0,
        index: iface_num as u16,
        length: 512,
    };

    let comp = futures_lite::future::block_on(futures_lite::future::or(
        async { Some(device.control_in(ctrl).await) },
        async {
            std::thread::sleep(std::time::Duration::from_millis(120));
            None
        },
    ))?;

    if !comp.status.is_ok() || comp.data.len() < 3 {
        return None;
    }

    let len = u16::from_be_bytes([comp.data[0], comp.data[1]]) as usize;
    let body = if len >= 2 && len <= comp.data.len() {
        &comp.data[2..len]
    } else {
        &comp.data[2..]
    };

    let text = String::from_utf8_lossy(body)
        .trim_matches(char::from(0))
        .trim()
        .to_string();
    if text.is_empty() {
        None
    } else {
        Some(text)
    }
}

pub fn parse_ieee1284_protocols(raw: &str) -> Vec<String> {
    if raw.is_empty() {
        return Vec::new();
    }

    let mut cmd_val = String::new();
    for part in raw.split(';') {
        let trimmed = part.trim();
        let upper = trimmed.to_ascii_uppercase();
        if let Some(rest) = upper
            .strip_prefix("CMD:")
            .or_else(|| upper.strip_prefix("COMMAND SET:"))
        {
            cmd_val = rest.to_string();
            break;
        }
    }

    let mut out = Vec::new();
    let mut push = |p: &str| {
        if !out.iter().any(|x| x == p) {
            out.push(p.to_string());
        }
    };

    for token in cmd_val.split([',', ' ', '/']).map(str::trim).filter(|t| !t.is_empty()) {
        if token.contains("PCLXL") || token.contains("PCL6") {
            push("PCL6");
        } else if token.contains("PCL") {
            push("PCL5");
        } else if token.contains("POSTSCRIPT") || token == "PS" || token.starts_with("PS3") || token.starts_with("PS2") {
            push("PS");
        } else if token.contains("PDF") {
            push("PDF");
        } else if token.contains("PWG") {
            push("PWG");
        } else if token.contains("URF") {
            push("URF");
        } else if token.contains("PJL") {
            push("PJL");
        } else if token.contains("ESCPOS") || token.contains("ESC/POS") {
            push("ESC/POS");
        } else if token.contains("ESCPR") || token.contains("ESC/P-R") {
            push("ESC/P-R");
        } else if token.contains("ESCP2") || token.contains("ESC/P2") || token.contains("ESCPL2") {
            push("ESC/P2");
        } else if token.contains("ESCP") || token.contains("ESC/P") {
            push("ESC/P");
        } else if token.contains("ZPL") {
            push("ZPL");
        } else if token.contains("EPL") {
            push("EPL");
        } else if token.contains("TSPL") {
            push("TSPL");
        } else if token.contains("CPCL") {
            push("CPCL");
        } else if token.contains("STAR") {
            push("STAR");
        }
    }

    out
}

pub fn fallback_protocols_by_vendor(vid: u16) -> Vec<String> {
    match vid {
        0x04b8 => vec!["ESC/P-R".into(), "ESC/POS".into(), "PDF".into()], // Epson
        0x03f0 => vec!["PCL6".into(), "PCL5".into(), "PS".into(), "PJL".into(), "PDF".into()], // HP
        0x04a9 => vec!["PDF".into(), "PS".into(), "PWG".into()], // Canon
        0x04f9 => vec!["PCL6".into(), "PS".into(), "PJL".into()], // Brother
        0x0a5f => vec!["ZPL".into(), "EPL".into(), "CPCL".into()], // Zebra
        0x1203 => vec!["TSPL".into(), "ZPL".into()], // TSC
        0x0519 => vec!["ESC/POS".into(), "STAR".into()], // Star Micronics
        0x1504 => vec!["ESC/POS".into()], // Bixolon
        0x0924 | 0x0482 | 0x05ca | 0x043d => {
            vec!["PS".into(), "PCL6".into(), "PDF".into(), "PJL".into()] // Xerox / Kyocera / Ricoh / Lexmark
        }
        _ => vec!["PDF".into(), "PS".into()],
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_hp_ieee1284_command_set() {
        let id = "MFG:HP;MDL:LaserJet Pro M404;CMD:PJL,PCLXL,PCL,PDF,POSTSCRIPT;CLS:PRINTER;";
        let protos = parse_ieee1284_protocols(id);
        assert!(protos.contains(&"PJL".to_string()));
        assert!(protos.contains(&"PCL6".to_string()));
        assert!(protos.contains(&"PCL5".to_string()));
        assert!(protos.contains(&"PDF".to_string()));
        assert!(protos.contains(&"PS".to_string()));
    }

    #[test]
    fn parses_epson_and_zebra_command_sets() {
        let epson = parse_ieee1284_protocols("MFG:EPSON;MDL:L3210 Series;CMD:ESCPL2,BDC,D4,D4PX,ESCPR1;");
        assert!(epson.contains(&"ESC/P2".to_string()));
        assert!(epson.contains(&"ESC/P-R".to_string()));

        let zebra = parse_ieee1284_protocols("MFG:Zebra Technologies;MDL:ZD420;CMD:ZPL,EPL;");
        assert_eq!(zebra, vec!["ZPL".to_string(), "EPL".to_string()]);
    }

    #[test]
    fn fallback_vendor_profiles_are_populated() {
        assert!(!fallback_protocols_by_vendor(0x04b8).is_empty());
        assert!(!fallback_protocols_by_vendor(0x0a5f).is_empty());
        assert!(!fallback_protocols_by_vendor(0x9999).is_empty());
    }
}
