use std::path::{Path, PathBuf};

fn collect_protos(dir: &Path, out: &mut Vec<PathBuf>) {
    if let Ok(entries) = std::fs::read_dir(dir) {
        for entry in entries.flatten() {
            let path = entry.path();
            if path.is_dir() {
                collect_protos(&path, out);
            } else if path.extension().and_then(|e| e.to_str()) == Some("proto") {
                out.push(path);
            }
        }
    }
}

fn main() -> Result<(), Box<dyn std::error::Error>> {
    println!("cargo:rerun-if-changed=proto");
    let mut protos = Vec::new();
    collect_protos(Path::new("proto"), &mut protos);
    protos.sort();

    tonic_build::configure()
        .build_server(true)
        .build_client(false)
        .compile_protos(&protos, &[PathBuf::from("proto")])?;
    Ok(())
}
