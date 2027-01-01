use std::path::Path;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PayloadFormat {
    Pdf,
    PostScript,
    Pjl,
    Jpeg,
    Png,
    Zpl,
    Tspl,
    EscPos,
    PlainText,
}

impl PayloadFormat {
    pub fn as_str(self) -> &'static str {
        match self {
            Self::Pdf => "PDF",
            Self::PostScript => "PostScript",
            Self::Pjl => "PJL",
            Self::Jpeg => "JPEG",
            Self::Png => "PNG",
            Self::Zpl => "ZPL",
            Self::Tspl => "TSPL",
            Self::EscPos => "ESC/POS",
            Self::PlainText => "Text",
        }
    }
}

pub fn detect_format(data: &[u8]) -> PayloadFormat {
    let trimmed = trim_leading_ws(data);
    if trimmed.starts_with(b"%PDF-") {
        PayloadFormat::Pdf
    } else if trimmed.starts_with(b"%!PS") {
        PayloadFormat::PostScript
    } else if trimmed.starts_with(b"\x1B%-12345X") || trimmed.starts_with(b"@PJL") {
        PayloadFormat::Pjl
    } else if data.starts_with(&[0xFF, 0xD8, 0xFF]) {
        PayloadFormat::Jpeg
    } else if data.starts_with(&[0x89, b'P', b'N', b'G', 0x0D, 0x0A, 0x1A, 0x0A]) {
        PayloadFormat::Png
    } else if trimmed.starts_with(b"^XA") {
        PayloadFormat::Zpl
    } else if trimmed.starts_with(b"SIZE ") || trimmed.starts_with(b"CLS\r") || trimmed.starts_with(b"CLS\n") {
        PayloadFormat::Tspl
    } else if data.starts_with(&[0x1B, 0x40]) || data.starts_with(&[0x1D, 0x56]) {
        PayloadFormat::EscPos
    } else {
        PayloadFormat::PlainText
    }
}

pub fn normalize_for_printer(
    is_virtual_pdf: bool,
    supported_protocols: &[String],
    data: &[u8],
) -> (PayloadFormat, Vec<u8>) {
    let fmt = detect_format(data);

    if is_virtual_pdf {
        let pdf_bytes = match fmt {
            PayloadFormat::Pdf => data.to_vec(),
            PayloadFormat::PostScript => convert_ps_bytes_to_pdf(data)
                .unwrap_or_else(|| wrap_text_as_pdf(&String::from_utf8_lossy(data))),
            PayloadFormat::Jpeg => wrap_jpeg_as_pdf(data)
                .unwrap_or_else(|| wrap_text_as_pdf("JPEG image")),
            _ => wrap_text_as_pdf(&String::from_utf8_lossy(data)),
        };
        return (fmt, pdf_bytes);
    }

    let has = |p: &str| supported_protocols.iter().any(|x| x.eq_ignore_ascii_case(p));

    match fmt {
        PayloadFormat::Pdf if has("PDF") => (fmt, data.to_vec()),
        PayloadFormat::PostScript if has("PS") => (fmt, data.to_vec()),
        PayloadFormat::PostScript if has("PJL") && has("PS") => {
            (fmt, wrap_pjl("POSTSCRIPT", data))
        }
        PayloadFormat::Pjl | PayloadFormat::Zpl | PayloadFormat::Tspl | PayloadFormat::EscPos => {
            (fmt, data.to_vec())
        }
        PayloadFormat::Jpeg if has("PDF") => {
            let out = wrap_jpeg_as_pdf(data).unwrap_or_else(|| data.to_vec());
            (fmt, out)
        }
        PayloadFormat::PlainText if has("ESC/POS") && !has("PDF") && !has("PS") => {
            let mut out = Vec::with_capacity(data.len() + 8);
            out.extend_from_slice(&[0x1B, 0x40]); // ESC @ initialize
            out.extend_from_slice(data);
            out.extend_from_slice(b"\n\n\n");
            out.extend_from_slice(&[0x1D, 0x56, 0x00]); // GS V full cut
            (fmt, out)
        }
        PayloadFormat::PlainText if has("PJL") && has("PCL5") => (fmt, wrap_pjl("PCL", data)),
        _ => (fmt, data.to_vec()),
    }
}

fn wrap_pjl(lang: &str, data: &[u8]) -> Vec<u8> {
    let header = format!("\x1B%-12345X@PJL\r\n@PJL ENTER LANGUAGE={lang}\r\n");
    let footer = b"\r\n\x1B%-12345X";
    let mut out = Vec::with_capacity(header.len() + data.len() + footer.len());
    out.extend_from_slice(header.as_bytes());
    out.extend_from_slice(data);
    out.extend_from_slice(footer);
    out
}

pub fn convert_ps_bytes_to_pdf(data: &[u8]) -> Option<Vec<u8>> {
    let dir = std::env::temp_dir();
    let ts = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .unwrap_or_default()
        .as_nanos();
    let ps_path = dir.join(format!("printedge_in_{ts}.ps"));
    let pdf_path = dir.join(format!("printedge_out_{ts}.pdf"));

    if std::fs::write(&ps_path, data).is_err() {
        return None;
    }

    let ok = convert_ps_file_to_pdf(&ps_path, &pdf_path);
    let _ = std::fs::remove_file(&ps_path);
    if !ok {
        let _ = std::fs::remove_file(&pdf_path);
        return None;
    }

    let result = std::fs::read(&pdf_path).ok();
    let _ = std::fs::remove_file(&pdf_path);
    result
}

fn convert_ps_file_to_pdf(ps_path: &Path, pdf_path: &Path) -> bool {
    if cfg!(target_os = "macos") {
        if let Ok(st) = std::process::Command::new("/usr/bin/pstopdf")
            .arg(ps_path)
            .arg("-o")
            .arg(pdf_path)
            .status()
        {
            if st.success() && pdf_path.exists() {
                return true;
            }
        }
    }
    if let Ok(st) = std::process::Command::new("ps2pdf")
        .arg(ps_path)
        .arg(pdf_path)
        .status()
    {
        return st.success() && pdf_path.exists();
    }
    false
}

pub fn wrap_jpeg_as_pdf(jpeg: &[u8]) -> Option<Vec<u8>> {
    let (w, h) = parse_jpeg_dimensions(jpeg)?;
    let page_w = 595.0_f32;
    let page_h = 842.0_f32;
    let margin = 24.0_f32;
    let max_w = page_w - 2.0 * margin;
    let max_h = page_h - 2.0 * margin;
    let scale = (max_w / w as f32).min(max_h / h as f32).min(1.0);
    let draw_w = w as f32 * scale;
    let draw_h = h as f32 * scale;
    let x = (page_w - draw_w) / 2.0;
    let y = (page_h - draw_h) / 2.0;

    let content = format!("q\n{draw_w:.2} 0 0 {draw_h:.2} {x:.2} {y:.2} cm\n/Im0 Do\nQ\n");

    let mut pdf = Vec::new();
    pdf.extend_from_slice(b"%PDF-1.4\n");
    let mut offsets = Vec::new();

    let o1 = b"1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n";
    offsets.push(pdf.len());
    pdf.extend_from_slice(o1);

    let o2 = b"2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n";
    offsets.push(pdf.len());
    pdf.extend_from_slice(o2);

    let o3 = b"3 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] /Contents 4 0 R /Resources << /XObject << /Im0 5 0 R >> >> >>\nendobj\n";
    offsets.push(pdf.len());
    pdf.extend_from_slice(o3);

    offsets.push(pdf.len());
    pdf.extend_from_slice(
        format!(
            "4 0 obj\n<< /Length {} >>\nstream\n{content}endstream\nendobj\n",
            content.len()
        )
        .as_bytes(),
    );

    offsets.push(pdf.len());
    pdf.extend_from_slice(
        format!(
            "5 0 obj\n<< /Type /XObject /Subtype /Image /Width {w} /Height {h} /ColorSpace /DeviceRGB /BitsPerComponent 8 /Filter /DCTDecode /Length {} >>\nstream\n",
            jpeg.len()
        )
        .as_bytes(),
    );
    pdf.extend_from_slice(jpeg);
    pdf.extend_from_slice(b"\nendstream\nendobj\n");

    let xref_pos = pdf.len();
    pdf.extend_from_slice(format!("xref\n0 {}\n0000000000 65535 f \n", offsets.len() + 1).as_bytes());
    for off in &offsets {
        pdf.extend_from_slice(format!("{off:010} 00000 n \n").as_bytes());
    }
    pdf.extend_from_slice(
        format!(
            "trailer\n<< /Size {} /Root 1 0 R >>\nstartxref\n{xref_pos}\n%%EOF\n",
            offsets.len() + 1
        )
        .as_bytes(),
    );
    Some(pdf)
}

fn parse_jpeg_dimensions(data: &[u8]) -> Option<(u16, u16)> {
    if data.len() < 4 || data[0] != 0xFF || data[1] != 0xD8 {
        return None;
    }
    let mut i = 2;
    while i + 9 < data.len() {
        if data[i] != 0xFF {
            i += 1;
            continue;
        }
        let marker = data[i + 1];
        if marker == 0xD9 || marker == 0xDA {
            break;
        }
        if marker == 0x00 || (0xD0..=0xD8).contains(&marker) {
            i += 2;
            continue;
        }
        let seg_len = u16::from_be_bytes([data[i + 2], data[i + 3]]) as usize;
        if (marker == 0xC0 || marker == 0xC2) && i + 9 < data.len() {
            let h = u16::from_be_bytes([data[i + 5], data[i + 6]]);
            let w = u16::from_be_bytes([data[i + 7], data[i + 8]]);
            return Some((w, h));
        }
        if seg_len < 2 {
            break;
        }
        i += 2 + seg_len;
    }
    None
}

pub fn wrap_text_as_pdf(text: &str) -> Vec<u8> {
    let mut stream = String::from("BT\n/F1 12 Tf\n50 750 Td\n16 TL\n");
    for line in text.lines().take(42) {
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

fn trim_leading_ws(mut data: &[u8]) -> &[u8] {
    while let Some((&b, rest)) = data.split_first() {
        if b.is_ascii_whitespace() {
            data = rest;
        } else {
            break;
        }
    }
    data
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn detects_formats_accurately() {
        assert_eq!(detect_format(b"%PDF-1.7\n"), PayloadFormat::Pdf);
        assert_eq!(detect_format(b"%!PS-Adobe-3.0\n"), PayloadFormat::PostScript);
        assert_eq!(detect_format(b"^XA^FO50,50^FDHello^FS^XZ"), PayloadFormat::Zpl);
        assert_eq!(detect_format(&[0x1B, 0x40, b'H', b'i']), PayloadFormat::EscPos);
        assert_eq!(detect_format(b"Hello PrintEdge"), PayloadFormat::PlainText);
    }

    #[test]
    fn escpos_printer_gets_init_and_cut_bytes_for_plain_text() {
        let protos = vec!["ESC/POS".to_string(), "RAW".to_string()];
        let (fmt, out) = normalize_for_printer(false, &protos, b"Test Line");
        assert_eq!(fmt, PayloadFormat::PlainText);
        assert!(out.starts_with(&[0x1B, 0x40]));
        assert!(out.ends_with(&[0x1D, 0x56, 0x00]));
    }

    #[test]
    fn wraps_jpeg_into_valid_pdf_header() {
        // Minimal SOF0 JPEG stream: SOI + SOF0(100x50)
        let fake_jpg = [
            0xFF, 0xD8, 0xFF, 0xC0, 0x00, 0x11, 0x08, 0x00, 0x32, 0x00, 0x64, 0x03, 0x01,
        ];
        let pdf = wrap_jpeg_as_pdf(&fake_jpg).expect("jpeg pdf");
        assert!(pdf.starts_with(b"%PDF-1.4\n"));
        assert!(String::from_utf8_lossy(&pdf).contains("/DCTDecode"));
    }
}
