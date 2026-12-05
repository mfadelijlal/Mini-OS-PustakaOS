# Mini-OS-PustakaOS
 
Mini-OS (kernel sederhana) untuk sistem perpustakaan: mencari lokasi buku berdasarkan judul dan mengelola katalog buku oleh admin.
Dibuat untuk Tugas Besar Sistem Operasi, Kelompok B1, Program Studi Informatika, Institut Teknologi Kalimantan.
 
PustakaOS berjalan langsung di emulator **QEMU** (x86 32-bit). Ini adalah kernel sungguhan dengan bootloader Multiboot, interrupt timer, dan context switch, bukan aplikasi simulasi di atas Linux atau Windows.
 
## Daftar Isi
 
- [Fitur](#fitur)
- [Persyaratan](#persyaratan)
- [Instalasi dan Menjalankan](#instalasi-dan-menjalankan)
- [Panduan Perintah](#panduan-perintah)
- [Contoh Sesi](#contoh-sesi)
- [Urutan Demo yang Disarankan](#urutan-demo-yang-disarankan)
- [Struktur Berkas](#struktur-berkas)
- [Angka Penting di Dalam OS](#angka-penting-di-dalam-os)
- [Pemecahan Masalah](#pemecahan-masalah)
- [Keterbatasan](#keterbatasan)
- [Tim](#tim)
- [Dokumentasi Penggunaan AI](#dokumentasi-penggunaan-ai)
 
## Fitur
 
| No | Komponen | Implementasi | Perintah demo |
|----|----------|--------------|---------------|
| 1 | Bootstrapping dan CLI | QEMU memuat kernel (Multiboot), shell lewat serial, logo ASCII saat booting | `help`, `clear`, `reboot` |
| 2 | Proses dan thread | Struktur `thread_t` dengan status NEW, READY, RUNNING, WAITING, TERMINATED | `ps`, `threads` |
| 3 | Penjadwalan CPU preemptive | Interrupt timer 100 Hz, context switch nyata, algoritma SRTF dan Round Robin (quantum dapat diatur) | `sched` |
| 4 | Sinkronisasi | Mutex dan demonstrasi race condition pada counter bersama | `race` |
| 5 | Deadlock | Dua thread dengan urutan kunci berlawanan, deteksi, penanganan, dan pencegahan | `deadlock` |
| 6 | Alokator memori | Pool 16 blok x 256 B, menolak pembebasan ganda, menangani Out of Memory | `mem` |
| 7 | Sistem berkas | RAMDisk, operasi CRUD pada berkas teks | `ls`, `cat`, `tulis`, `hapus` |
| 8 | Proteksi dan hak akses | Peran `tamu` dan `admin`, kata sandi, login dikunci setelah 3 kali salah | `login`, `logout`, `whoami` |
 
Fitur perpustakaan: `cari` (Read), `tambah` (Create), `ubah` (Update), dan `hapusbuku` (Delete) pada katalog buku. Tiga perintah terakhir khusus admin.
 
## Persyaratan
 
- Ubuntu (atau Windows dengan WSL Ubuntu)
- Paket: `build-essential`, `gcc-multilib`, `qemu-system-x86`, `unzip` atau `git`
 
Pengguna Windows: jalankan semua perintah di terminal **Ubuntu (WSL)**, bukan di PowerShell.
 
## Instalasi dan Menjalankan
 
### 1. Pasang alat (sekali saja)
 
```bash
sudo apt update
sudo apt install -y git build-essential gcc-multilib qemu-system-x86
```
 
### 2. Ambil kode
 
Lewat Git:
 
```bash
git clone <url-repositori>
cd <nama-folder-repositori>
```
 
Atau lewat berkas zip:
 
```bash
unzip pustakaos-final.zip
cd pustakaos-final
```
 
### 3. Build dan jalankan
 
```bash
make run
```
 
Muncul logo PustakaOS dan prompt `pustakaos[tamu]>`. Ketik `help` untuk melihat daftar perintah.
 
### 4. Keluar dari QEMU
 
Tekan `Ctrl+A`, lepas, lalu tekan `X`.
 
### Perintah Makefile
 
| Perintah | Fungsi |
|----------|--------|
| `make` | Membangun `pustakaos.elf` |
| `make run` | Membangun lalu menjalankan di QEMU |
| `make clean` | Menghapus hasil build |
 
Menjalankan manual tanpa Makefile:
 
```bash
qemu-system-i386 -kernel pustakaos.elf -nographic -m 32M
```
 
## Panduan Perintah
 
Pengguna awal adalah `tamu`. Perintah yang mengubah data memerlukan login admin.
 
### Perpustakaan (katalog buku)
 
| Perintah | Hak akses | Fungsi |
|----------|-----------|--------|
| `cari <judul>` | tamu, admin | Cari buku, tampil ID dan rak. Kata kunci tidak membedakan huruf besar atau kecil |
| `tambah <id>\|<judul>\|<rak>` | admin | Tambah buku baru |
| `ubah <id> judul <isi baru>` | admin | Ubah judul buku |
| `ubah <id> rak <isi baru>` | admin | Ubah rak buku |
| `hapusbuku <id>` | admin | Hapus buku dari katalog |
 
Mengetik teks yang bukan nama perintah juga dianggap pencarian, misalnya `sistem operasi`.
 
### Sistem
 
| Perintah | Fungsi |
|----------|--------|
| `help` | Daftar perintah |
| `clear` | Bersihkan layar |
| `reboot` | Mulai ulang OS |
| `ps` | Status 8 bagian OS dan daftar thread |
| `threads` | Demo perubahan status thread |
| `sched` | Lihat algoritma penjadwalan aktif |
| `sched srtf` | Demo SRTF dengan 3 job |
| `sched rr [quantum]` | Demo Round Robin, quantum 1 sampai 100 tick (bawaan 10) |
| `race` | Demo race condition tanpa dan dengan mutex |
| `deadlock` | Demo deadlock, penanganan, dan pencegahan |
| `mem` | Demo alokasi, pembebasan, dan Out of Memory |
 
### Berkas
 
| Perintah | Hak akses | Fungsi |
|----------|-----------|--------|
| `ls` | tamu, admin | Daftar berkas dan ukuran |
| `cat <berkas>` | tamu, admin | Tampilkan isi berkas |
| `tulis <berkas> <teks>` | admin | Buat atau perbarui berkas. Tanda `;` menjadi baris baru |
| `hapus <berkas>` | admin | Hapus berkas |
 
### Akses
 
| Perintah | Fungsi |
|----------|--------|
| `login <sandi>` | Masuk sebagai admin (sandi demo: `admin123`) |
| `logout` | Kembali menjadi tamu |
| `whoami` | Tampilkan pengguna aktif |
 
Login dikunci setelah 3 kali salah sandi. Sandi tertulis langsung di kode dan hanya untuk keperluan demo.
 
## Contoh Sesi
 
### Mencari dan mengelola katalog
 
```text
pustakaos[tamu]> cari sistem
ID: B03  Rak: B1
pustakaos[tamu]> tambah B06|Basis Data|C2
Akses ditolak: perlu login admin
pustakaos[tamu]> login admin123
Login admin berhasil
pustakaos[admin]> tambah B06|Basis Data|C2
OK: B06 ditambahkan
pustakaos[admin]> ubah B06 rak D4
OK: B06 | Basis Data | D4
pustakaos[admin]> hapusbuku B02
OK: buku dihapus
```
 
### Race condition
 
```text
pustakaos[tamu]> race
...
Tanpa mutex: counter=5 (seharusnya 10)
...
Dengan mutex: counter=10 (seharusnya 10)
```
 
### Pengaruh quantum Round Robin
 
```text
pustakaos[tamu]> sched rr 2
Algoritma: Round Robin, quantum 2 tick (20 ms)
job-1 burst 40, selesai 116 tick
job-2 burst 40, selesai 118 tick
job-3 burst 40, selesai 120 tick
Total kerja 3 job = 120 tick, rata-rata turnaround: 118 tick
```
 
| Algoritma | Job-1 | Job-2 | Job-3 | Rata-rata |
|-----------|-------|-------|-------|-----------|
| SRTF | 40 | 80 | 120 | 80 |
| Round Robin, quantum 10 | 100 | 110 | 120 | 110 |
| Round Robin, quantum 2 | 116 | 118 | 120 | 118 |
| Round Robin, quantum 40 atau lebih | 40 | 80 | 120 | 80 |
 
Semakin kecil quantum, semua job semakin bergiliran dan baru selesai berdekatan di akhir, sehingga rata-rata turnaround membesar.
 
## Urutan Demo yang Disarankan
 
```text
help
cari sistem
ps
threads
sched srtf
sched rr
sched rr 2
race
deadlock
mem
ls
cat katalog.txt
tulis a.txt coba            (ditolak: perlu login admin)
login admin123
tambah B06|Basis Data|C2
ubah B06 rak D4
hapusbuku B02
tulis catatan.txt halo;lantai 2
cat catatan.txt
hapus catatan.txt
logout
```
 
## Struktur Berkas
 
| Berkas | Fungsi |
|--------|--------|
| `boot.S` | Header Multiboot, stack awal, stub interrupt dan context switch (`SWITCH_STUB`) |
| `kernel.c` | Seluruh kernel: serial, GDT/IDT/PIC/PIT, thread, scheduler, mutex, alokator, berkas, katalog, shell |
| `linker.ld` | Menempatkan kernel pada alamat 1 MB |
| `Makefile` | Build dan run |
 
### Arsitektur
 
```text
+------------------------------------------------------------------+
| SHELL PUSTAKAOS                                                  |
| cari, tambah, ubah, hapusbuku, ps, sched, race, deadlock,        |
| mem, ls, cat, tulis, hapus, login                                |
+------------------------------------------------------------------+
| LAYANAN KERNEL                                                   |
| thread dan scheduler | mutex dan deteksi deadlock |              |
| alokator blok memori | RAMDisk | hak akses admin dan tamu        |
+------------------------------------------------------------------+
| DASAR KERNEL (boot.S dan kernel.c)                               |
| GDT, IDT, PIC, timer PIT 100 Hz, interrupt, context switch       |
+------------------------------------------------------------------+
| PERANGKAT VIRTUAL QEMU                                           |
| CPU x86 32-bit, RAM 32 MB, serial COM1, bootloader Multiboot     |
+------------------------------------------------------------------+
```
 
### Lokasi kode per komponen
 
Cari nama fungsi berikut pada `kernel.c` (atau `boot.S` untuk context switch).
 
| Komponen | Fungsi atau bagian |
|----------|--------------------|
| Booting dan CLI | `_start` (boot.S), `kmain()`, `shell()`, `exec()` |
| Proses dan thread | `thread_t`, `thread_create()`, `thread_start()`, `thread_sleep()`, `thread_exit()` |
| Penjadwalan CPU | `timer_handler()`, `schedule()`, `sisa()`, `cmd_sched()`, `SWITCH_STUB` (boot.S) |
| Sinkronisasi | `mutex_lock()`, `mutex_unlock()`, `race_fn()` |
| Deadlock | `ada_siklus()`, `deadlock_find()`, `kill_thread()`, `dl_fn()` |
| Memori | `blk_alloc()`, `blk_free()`, `cmd_mem()` |
| Sistem berkas dan katalog | `fs_put()`, `fs_write()`, `katalog_muat()`, `katalog_simpan()`, `cmd_cari()`, `cmd_tambah()`, `cmd_ubah()`, `cmd_hapusbuku()` |
| Proteksi | `need_admin()`, `cmd_login()` |
 
## Angka Penting di Dalam OS
 
| Konstanta | Nilai | Asal angka |
|-----------|-------|------------|
| Frekuensi timer | 100 Hz | Osilator PIT 1.193.182 Hz dibagi 11931, sehingga 1 tick = 10 ms |
| Quantum Round Robin | 10 tick (100 ms) | Nilai awal, dapat diubah 1 sampai 100 dengan `sched rr` |
| Burst job penjadwalan | 3 job x 40 tick | Tiga job sama panjang agar pengaruh algoritma terlihat, total 120 tick |
| Jumlah thread | 8 slot | Slot 0 shell, slot 1 idle, 6 slot untuk thread buatan |
| Stack thread | 8192 B | Cukup untuk bingkai interrupt dan `kprintf` |
| Iterasi race | 2 thread x 5 | Hasil benar adalah 10 |
| Memori | 16 blok x 256 B = 4096 B | Satu blok per berkas |
| Berkas | 6 berkas, maks 255 karakter | Satu blok per berkas, 1 byte untuk penanda akhir |
| Buku | 8 buku | Ukuran array `buku_t` |
| Login | 3 kali salah | Batas percobaan sebelum dikunci |
 
Perintah `ps` menampilkan "thread aktif", yaitu thread yang statusnya bukan UNUSED dan bukan TERMINATED. Pada keadaan siaga jumlahnya 2 karena hanya `shell` dan `idle` yang aktif. Jumlah context switch di `ps` besar walau sistem siaga karena shell tidur 1 tick setiap kali menunggu ketikan.
 
## Pemecahan Masalah
 
| Gejala | Penyebab dan solusi |
|--------|---------------------|
| `make` atau `sudo` tidak dikenali di PowerShell | Perintah dijalankan di Windows. Buka terminal Ubuntu (WSL) |
| `make: command not found` | Jalankan `sudo apt install -y build-essential gcc-multilib` |
| `qemu-system-i386: command not found` | Jalankan `sudo apt install -y qemu-system-x86` |
| `cannot stat ... No such file or directory` pada `cp` | Nama atau lokasi berkas salah. Cek dengan `ls /mnt/c/Users/<nama>/Downloads`. Beri tanda kutip pada nama berkas yang berspasi |
| `cd: No such file or directory` | Folder belum diekstrak atau namanya berbeda. Cek dengan `ls` |
| Tampilan aneh setelah mengubah `kernel.c` | Jalankan `make clean` lalu `make run` |
| Terminal macet di QEMU | Tekan `Ctrl+A` lalu `X` |
 
## Keterbatasan
 
- Hanya 1 CPU dan hanya terminal serial (belum ada layar VGA atau keyboard PS/2).
- Kapasitas kecil: 8 thread, 6 berkas, isi berkas maksimal 255 karakter, 8 buku, 16 blok memori.
- Data berada di RAM sehingga hilang saat OS dimatikan. Belum ada disk atau jaringan.
- Proteksi berbasis peran (tamu dan admin), belum ada pemisahan user mode dan kernel mode.
- Sandi admin tertulis langsung di kode dan belum dienkripsi.
 
## Tim
 
Kelompok B1, Program Studi Informatika, Fakultas Sains dan Teknologi Informasi, Institut Teknologi Kalimantan.
Dosen pengampu: Darmansyah, S.Si., M.Ti.
 
| Anggota | Komponen |
|---------|----------|
| Muhammad Fadel Ijlal | 1 Booting dan CLI, 2 Proses dan thread |
| Muhammad Raihan | 3 Penjadwalan CPU, 4 Sinkronisasi |
| Trio Fitrada | 5 Deadlock, 6 Manajemen memori |
| Andi Firaz Nadhir Baihaqi | 7 Sistem berkas, 8 Proteksi dan hak akses |
 
## Dokumentasi Penggunaan AI
 
Pengembangan dibantu asisten AI generatif Claude (Anthropic) untuk perancangan kerangka kernel, penyusunan kode demonstrasi, penjelasan konsep, dan penyusunan draf laporan. Seluruh kode dikompilasi dan diuji di QEMU sebelum digunakan, dan setiap anggota bertanggung jawab memahami serta menjelaskan bagian yang dikerjakannya. Tidak ada kode pihak ketiga; perangkat luar yang digunakan hanya GCC, GNU Make, dan QEMU.
 
## Lisensi
 
Proyek akademik untuk keperluan pembelajaran.
 
