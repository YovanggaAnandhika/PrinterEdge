# AGENTS.md — Aturan & Konvensi Project PrintEdge

Dokumen ini berisi seluruh aturan arsitektur, struktur folder, penamaan, dan alur kerja yang wajib dipatuhi saat mengembangkan **PrintEdge**.

---

## 1. Tech Stack
- **Backend (`server/`)**: Rust (`tokio`, `tonic`, `prost`, `nusb`, `mdns-sd`, `sqlx` SQLite, `argon2`).
- **Frontend (`client/`)**: C++20 + Qt6 (`Qt6::Core`, `Qt6::Widgets`, `Qt6::Network`, `gRPC C++`, `Protobuf`, `CMake` + `Ninja`).

---

## 2. Aturan Struktur & Penamaan (Wajib)
1. **Tanpa Garis Bawah (`_`)**: Nama file kode sumber (`.rs`, `.cpp`, `.hpp`, `.proto`) **tidak boleh** mengandung `_` (pengecualian: `mod.rs` standar Rust dan file migrasi SQL `NNNN_nama.{up,down}.sql`).
2. **Wajib `mod.rs`**: Setiap folder modul di `server/src/` wajib memiliki `mod.rs`.
3. **Nested Folder-in-Folder (Anti-Flat)**:
   - Jangan menaruh file langsung *flat* di `src/` atau `ui/pages/`.
   - Semua kode aplikasi berada di bawah `src/app/` (`infra/`, `services/`, `seeders/`, `ui/pages/<halaman>/`, `ui/tray/`, `ui/theme/`).
4. **Dilarang Nama Teknologi sebagai Nama Folder/File**:
   - Jangan menamai folder atau file dengan `grpc` (misal `grpc/` atau `grpc.rs`).
   - Gunakan istilah arsitektural: `infra/transport/` (`mod.rs` / `channel.{hpp,cpp}`) dan `endpoints.rs`.
5. **Pola Modular per Domain (`app/services/<domain>/`)**:
   - Setiap tabel/domain memiliki modul tersendiri dengan file standar:
     - Server (Rust): `mod.rs`, `model.rs`, `repositories.rs`, `services.rs`, `endpoints.rs`
     - Client (C++): `model.hpp`, `repositories.{hpp,cpp}`, `services.{hpp,cpp}`
6. **Lazy & Ringkas**: Pilih solusi paling sederhana yang langsung menyelesaikan masalah tanpa *over-engineering* atau duplikasi.

---

## 3. Kontrak gRPC & Streaming (`server/proto/`)
- Folder `proto/` berada di **`server/proto/`** (bukan di root). `client/` membaca langsung dari `../server/proto/`.
- Setiap domain dibagi per folder dan wajib berisi **2 file berpasangan**:
  - `<domain>.proto` (definisi `service` & RPC/stream)
  - `message.proto` (definisi `message` & `enum`)
- `server/build.rs` dan `client/CMakeLists.txt` wajib **auto-scan** file `.proto` dan source C++ secara rekursif (tidak menulis daftar file satu per satu).
- Seluruh komunikasi berjalan **murni lewat port gRPC `50051`** (terproteksi token Bearer). Virtual USB (`127.0.0.1:3240`) di-tunnel melalui `UsbService::TunnelStream`.

---

## 4. Database SQLite (`server/` Only)
- SQLite (`sqlx` + `SqlitePool`, WAL mode) **hanya ada di `server/`** (`printedge.db`). Client Qt6 tetap *stateless*.
- **Migrations (`server/migrations/`)**: Mengikuti pola **`1 tabel = 2 file`** (`NNNN_nama.up.sql` dan `NNNN_nama.down.sql`).
- **Startup Server (`main.rs`)**: `Connect -> Migrate -> Idempotent Seed (app/seeders/) -> Serve`.

---

## 5. UI/UX Desktop Client (`client/`)
- **Tema Putih Bersih**: Background `#F8FAFC`, sidebar & kartu `#FFFFFF`, border `#E2E8F0`, aksen `#2563EB` (`app/ui/theme/style.hpp`).
- **Sidebar**: Ikon vektor (`app/ui/theme/icons.hpp`), subtitle singkat (`Print Server`), dan navigasi ke halaman terpisah (`scan/`, `printers/`, `config/`).
- **Minimal & Tanpa Teks Bertele-tele**: Hindari teks instruksi panjang; tombol aksi memakai **icon-only** dengan tooltip.
- **Edge-to-Edge Bottom Bar**: Bar aksi/status di bagian bawah memakai `QFrame#BottomBar` penuh dari tepi ke tepi.
- **Lifecycle**: Menangani `SIGTERM`, `SIGINT`, dan `aboutToQuit` untuk *clean shutdown*.

---

## 6. Build, Dist, Deploy & Docker
- **Build & Dist**:
  - Build cache client berada di `client/.build/<os>/` (`macos`, `linux`, `windows`).
  - Output binary berada di `client/dist/<os>/<arch>/` dan `server/dist/<os>/<arch>/`.
  - File deployment berada di `client/deploy/`.
- **Makefile**: Menjalankan build/run native host (`make build`, `make run`, `make server-run` dengan `cargo-watch`, `make server-arm64`, `make test`) tanpa `docker compose`.
- **Docker (`compose.yml`)**: Menggunakan image `yovanggaanandhika/rust`, service `core`, port `50051`, `privileged: true`, dan bind `/dev/bus/usb:/dev/bus/usb`.
