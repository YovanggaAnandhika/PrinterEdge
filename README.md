# PrintEdge

Tooling server dan desktop client untuk menjadikan **STB Armbian / Mini PC** sebagai **Multi-Printer USB & Network Print Server** berbasis **gRPC + Streaming**.

## Fitur Utama
- **Multi-Printer USB Auto-Detect**: Deteksi hotplug USB printer (`nusb`, termasuk dukungan Epson VID `0x04b8`) dengan ID unik per perangkat.
- **Virtual USB (USB/IP over gRPC Tunnel)**: Menjalankan driver dan utility *proprietary* (seperti *Epson Status Monitor* / *Adjustment Program*) melalui tunnel gRPC terautentikasi di port `50051` + mekanisme *auto-lease & idle release*.
- **Network Print Bridge & Queue**: Antrian cetak per printer (`PrintStream`) dengan dukungan cetak bersama lintas OS (Windows, macOS, Linux).
- **Zero-Config Discovery (mDNS)**: Client desktop otomatis memindai server `_printedge._tcp.local.` di jaringan lokal.
- **Proteksi Password & Remote Config**: Autentikasi `argon2` + token Bearer, dilengkapi halaman **Konfigurasi** di client untuk mengelola alias, mode printer, *kick lock*, ganti password, status migrasi SQLite, dan log cetak.

---

## Struktur Project
```text
PrintEdge/
├── Makefile                    # Orkestrator build & dev native host
├── compose.yml                 # Docker dev server (yovanggaanandhika/rust + USB host bind)
├── AGENTS.md                   # Aturan arsitektur & konvensi pengembangan
├── server/                     # Rust gRPC Server + SQLite (STB Armbian / Linux)
│   ├── migrations/             # SQLite migrations (1 tabel = .up.sql & .down.sql)
│   ├── proto/                  # Kontrak gRPC berpasangan per domain
│   └── src/app/
│       ├── infra/              # config, database, device, discovery, transport
│       ├── seeders/            # Idempotent seeders (settings & accounts)
│       └── services/           # auth, printer, usb, admin, logs
└── client/                     # C++20 + Qt6 Desktop Client (Windows / macOS / Linux)
    ├── deploy/armbian/         # systemd service & udev rules untuk STB Armbian
    ├── dist/<os>/<arch>/       # Output binary terkompilasi
    └── src/app/
        ├── infra/              # transport, discovery, device (tunnel, spool, vusb, os)
        ├── services/           # auth, printer, usb, admin, logs
        └── ui/                 # theme, tray, pages (scan, printers, config)
```

---

## Perintah Pengembangan (`Makefile`)

### Client (C++20 + Qt6)
```bash
make build      # Compile client ke client/.build/<os>/ dan salin ke client/dist/<os>/<arch>/
make run        # Build dan jalankan client desktop
```

### Server (Rust + SQLite)
```bash
make server-run     # Jalankan server dengan hot-reload (cargo-watch)
make server-build   # Compile release server
make server-arm64   # Cross-compile release untuk STB Armbian (aarch64-unknown-linux-gnu)
make test           # Jalankan unit test server
```

### Docker Dev (Opsional di Linux)
```bash
docker compose up
```

## Kredensial Default (Seeder Awal)
- **User Print**: `printedge`
- **Admin**: `admin`

*(Disarankan segera mengganti password melalui halaman **Konfigurasi → Umum → Password** di client).*
