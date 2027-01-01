# DKA PrintEdge

Ubah STB bekas atau Mini PC menjadi pusat printer bersama untuk kantor, toko, maupun rumah — tanpa harus menyalakan satu komputer penuh seharian.

Colok printer USB ke perangkat server, buka aplikasi **PrintEdge** di laptop, dan cetak langsung dari aplikasi apa pun yang biasa kamu pakai.

---

## Kenapa DKA PrintEdge Dibuat?

Berbagi satu printer USB untuk beberapa laptop sering kali merepotkan. Biasanya satu komputer harus terus menyala sebagai perantara, atau pengaturan berbagi printer antar Windows dan macOS sering bermasalah saat jaringan berganti.

PrintEdge mengambil pendekatan yang lebih sederhana: cukup manfaatkan perangkat kecil yang hemat daya (seperti STB Linux/Armbian atau Mini PC) sebagai penghubung tetap. Semua laptop di jaringan yang sama tinggal terhubung ke sana.

---

## Apa yang Bisa Dilakukan?

- **Deteksi Server Otomatis**
  Buka aplikasi PrintEdge di laptop dan server yang aktif di jaringan lokal langsung muncul. Tidak perlu mengetik alamat IP manual setiap kali pindah meja atau router.

- **Pasang & Cabut Tanpa Restart**
  Cabut kabel USB printer dari server, statusnya langsung diperbarui di semua layar client. Colok lagi, printer siap dipakai kembali.

- **Mendukung Aplikasi & Driver Bawaan Printer**
  Ingin cetak foto, dokumen kantor, label, atau sekadar mengecek level tinta lewat utilitas resmi merek printer? Bisa. Laptop melihat printer tersebut layaknya terhubung langsung lewat kabel USB.

- **Antrian Cetak Rapi & Bisa Cetak Ulang**
  Beberapa orang mengirim dokumen di waktu yang sama? Dokumen otomatis mengantre dengan tertib per printer tanpa saling bertabrakan, lengkap dengan tombol batalkan atau cetak ulang langsung dari aplikasi.

- **Kontrol Akses dengan Username & PIN**
  Akses ke server dilindungi akun dengan PIN 6-digit. Admin bisa menambah pengguna baru, mengatur nama panggilan printer, melihat riwayat cetak, atau melepas koneksi pengguna lain bila printer sedang tertahan.

- **Mode Uji Coba dengan PDF Printer**
  Belum ada printer fisik di dekatmu? Server sudah menyediakan printer PDF bawaan untuk mengetes alur cetak dari awal sampai akhir.

- **Lintas Platform**
  Aplikasi desktop tersedia untuk **macOS**, **Windows**, dan **Linux**, sementara server ringan dijalankan di perangkat **Linux / STB Armbian**.

---

## Dukungan Perangkat & Merek Printer

PrintEdge mengenali kemampuan printer secara otomatis saat kabel USB dicolokkan ke server.

| Merek / Kategori | Seri yang Didukung | Cetak Bersama (Jaringan) | Driver & Utilitas Resmi (USB Penuh) |
| :--- | :--- | :---: | :---: |
| **Canon** | PIXMA, MAXIFY, imageCLASS, i-SENSYS | Didukung | Didukung |
| **Epson** | EcoTank / L-Series, M-Series, Dot-Matrix (LQ/LX), TM-Series | Didukung | Didukung |
| **HP** | DeskJet, Ink Tank, OfficeJet, LaserJet | Didukung | Didukung |
| **Brother** | HL, DCP, MFC | Didukung | Didukung |
| **Xerox / Kyocera / Ricoh / Lexmark** | Printer Laser & Kantor | Didukung | Didukung |
| **Zebra & TSC** | Printer Label & Barcode | Didukung | Didukung |
| **Star Micronics & Bixolon** | Printer Thermal USB | Didukung | Didukung |
| **PDF Printer (Bawaan)** | Printer Virtual Server (Simpan & Unduh PDF) | Didukung | — |

> **Catatan**: Sebagian printer *host-based* atau seri *all-in-one* yang membutuhkan fitur pemindaian (*scanner*) dan perawatan tinta paling optimal digunakan melalui **Mode USB Penuh**.

---

## Cara Mulai Mencoba

Pastikan perangkat server dan laptop berada di jaringan Wi-Fi atau LAN yang sama.

### 1. Jalankan Server
Dari folder utama proyek:

```bash
make server-run
```

Atau jika menggunakan Docker di Linux:

```bash
docker compose up
```

### 2. Jalankan Aplikasi Desktop
Di laptopmu, jalankan:

```bash
make run
```

Aplikasi akan langsung mencari server di jaringan. Pilih server yang muncul, lalu masuk menggunakan salah satu akun awal berikut:

| Peran | Username | PIN |
| :--- | :--- | :--- |
| Pengguna Biasa | `user` | `123456` |
| Administrator | `admin` | `000000` |

> Disarankan segera mengganti PIN bawaan melalui menu **Profil** atau **Akun** setelah berhasil masuk.

### Build untuk STB Armbian
Jika ingin memasang server langsung ke STB Armbian (ARM64):

```bash
make server-arm64
```

Hasil kompilasi akan tersimpan di `server/dist/linux/arm64/printedge-server`.

---

## Kontribusi

PrintEdge adalah proyek open-source yang masih terus berkembang. Masukan sangat terbuka — terutama laporan kompatibilitas berbagai merek dan tipe printer USB di lapangan, perbaikan antarmuka, maupun pengujian di Windows, macOS, dan berbagai perangkat STB.

Jika tertarik ikut mengembangkan kodenya, silakan baca panduan struktur dan konvensi proyek di [AGENTS.md](AGENTS.md) sebelum membuat *pull request*.

---

Dikembangkan oleh [Yovangga Anandhika](https://github.com/YovanggaAnandhika).
