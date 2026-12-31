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
   - Semua kode aplikasi berada di bawah `src/app/` (`infra/`, `services/`, `seeders/`, `ui/pages/<halaman>/`, `ui/dialogs/<dialog>/`, `ui/tray/`, `ui/theme/`).
4. **Dilarang Nama Teknologi sebagai Nama Folder/File**:
   - Jangan menamai folder atau file dengan `grpc` (misal `grpc/` atau `grpc.rs`).
   - Gunakan istilah arsitektural: `infra/transport/` (`mod.rs` / `channel.{hpp,cpp}`) dan `endpoints.rs`.
5. **Pola Modular per Domain (`app/services/<domain>/`)**:
   - Setiap tabel/domain memiliki modul tersendiri dengan file standar:
     - Server (Rust): `mod.rs`, `model.rs`, `repositories.rs`, `services.rs`, `endpoints.rs`
     - Client (C++): `model.hpp`, `repositories.{hpp,cpp}`, `services.{hpp,cpp}`
6. **Lazy & Ringkas**: Pilih solusi paling sederhana yang langsung menyelesaikan masalah tanpa *over-engineering*, tanpa duplikasi, dan tanpa *hardcode* prefix IP manual.

---

## 3. Kontrak gRPC & Streaming (`server/proto/`)
- Folder `proto/` berada di **`server/proto/`** (bukan di root). `client/` membaca langsung dari `../server/proto/`.
- Setiap domain dibagi per folder dan wajib berisi **2 file berpasangan**:
  - `<domain>.proto` (definisi `service` & RPC/stream)
  - `message.proto` (definisi `message` & `enum`)
- `server/build.rs` dan `client/CMakeLists.txt` wajib **auto-scan** file `.proto` dan source C++ secara rekursif (tidak menulis daftar file satu per satu).
- Seluruh komunikasi berjalan **murni lewat port gRPC `50051`** (terproteksi token Bearer). Virtual USB (`127.0.0.1:3240`) di-tunnel melalui `UsbService::TunnelStream`.

---

## 4. Database SQLite (`server/` Only) & Virtual Printer
- SQLite (`sqlx` + `SqlitePool`, WAL mode) **hanya ada di `server/`** (`printedge.db`). Client Qt6 tetap *stateless*.
- **Migrations (`server/migrations/`)**: Mengikuti pola **`1 tabel = 2 file`** (`NNNN_nama.up.sql` dan `NNNN_nama.down.sql`).
- **Startup Server (`main.rs`)**: `Connect -> Migrate -> Idempotent Seed (app/seeders/) -> Serve`.
- **Autentikasi**: Tabel `accounts` memvalidasi **`username` + `PIN 6-digit`** (hashed `argon2`) melalui `AuthService::CheckUsername` lalu `AuthService::Login` (default: `user`/`123456`, `admin`/`000000`).
- **Virtual PDF Printer Default**: Server menyediakan `virtual:pdf:001` (`PDF Printer`) yang menyimpan hasil cetak ke `server/pdfs/` (dikecualikan di `.gitignore` dan `.dockerignore`).

---

## 5. UI/UX Desktop Client (`client/`)
- **Tema Putih Bersih & Minimalis (No AI Slop)**: Background `#F8FAFC` / `#FFFFFF`, border `#E2E8F0`, aksen `#2563EB` (`app/ui/theme/style.hpp`).
- **Edge-to-Edge & Tanpa Card Berlebihan**:
  - Daftar server STB dan daftar printer memakai baris **full-width edge-to-edge** (`border-bottom: 1px solid #E2E8F0`), **tanpa membungkus setiap baris atau status (`Online`, `Network`, `Tersedia`) ke dalam kotak card/pill**.
  - Baris server dapat diklik langsung tanpa tombol panah; mDNS deduplikasi otomatis per `name + port` dan hanya me-rebuild UI jika ada perubahan.
  - Header halaman memakai `QFrame#TopBar` dan bar bawah memakai `QFrame#BottomBar` penuh dari tepi ke tepi.
- **Alur Auth 3-Langkah (iOS-Style)**:
  - **Step 0**: Daftar Server STB + tombol icon-only (`+` tambah manual, `Key` SeederDialog, `Refresh` pindai ulang).
  - **Step 1 (Username)** & **Step 2 (PIN 6-digit)**: Canvas putih polos di tengah **tanpa kotak card pembungkus**.
- **Sidebar**: Ikon vektor (`app/ui/theme/icons.hpp`), subtitle singkat (`Print Server`), serta **footer flat tanpa card/border** (avatar inisial, role, IP, dan tombol logout *icon-only*).
- **Navigasi & Lifecycle**:
  - Tombol aksi memakai **icon-only** dengan tooltip.
  - Tombol **`Esc`** berfungsi sebagai **Back** di semua halaman (PIN → Username → Server List; Konfigurasi → Printer → Logout).
  - Menangani `SIGTERM`, `SIGINT`, dan `aboutToQuit` untuk *clean shutdown*.

---

## 6. Build, Dist, Deploy & Docker
- **Build & Dist**:
  - Build cache client berada di `client/.build/<os>/` (`macos`, `linux`, `windows`).
  - Output binary berada di `client/dist/<os>/<arch>/` dan `server/dist/<os>/<arch>/`.
  - File deployment berada di `client/deploy/`.
- **Makefile**: Menjalankan build/run native host (`make build`, `make run`, `make server-run` dengan `cargo-watch`, `make server-arm64`, `make test`) tanpa `docker compose`.
- **Docker (`compose.yml`)**: Menggunakan image `yovanggaanandhika/rust`, service `core`, port `50051`, `privileged: true`, dan bind `/dev/bus/usb:/dev/bus/usb`.
