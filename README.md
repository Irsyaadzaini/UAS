# Family Tree Viewer - UAS Praktikum Algoritma dan Pemrograman Terstruktur C

Tugas ini disusun untuk memenuhi syarat Ujian Akhir Semester (UAS) mata kuliah Praktikum Algoritma dan Pemrograman Terstruktur C, Semester Gasal 2025-2026, Universitas Paramadina.

## Deskripsi Proyek
Aplikasi ini adalah penampil silsilah keluarga berbasis Windows (GUI) yang dibangun menggunakan bahasa C++ dan Win32 API. Program ini membaca data keluarga dari file CSV dan secara dinamis membangun representasi visual silsilah keluarga, lengkap dengan hubungan antar pasangan dan keturunan.

## Fitur Utama
- **Visualisasi Grafis**: Menampilkan anggota keluarga dalam bentuk kotak (box) yang terorganisir secara hierarkis.
- **Pembeda Gender**: Warna otomatis berdasarkan jenis kelamin (Biru untuk Laki-laki, Merah Muda untuk Perempuan).
- **Hot-Reloading**: Aplikasi secara otomatis mendeteksi perubahan pada file `Family.csv` dan memperbarui tampilan secara real-time tanpa perlu me-restart aplikasi.
- **Navigasi**: Mendukung scroll horizontal dan vertikal untuk melihat pohon keluarga yang besar.
- **Relasi Kompleks**: Menangani hubungan suami-istri, mantan pasangan (garis putus-putus), serta garis keturunan anak yang rapi.

## Cara Penggunaan
1. Pastikan file `Family.csv` berada di direktori yang sama dengan file executable.
2. Jalankan aplikasi melalui file `.exe` atau compile `main.cpp`.
3. Gunakan scrollbar untuk menelusuri bagan.
4. Untuk mengubah data, edit `Family.csv` menggunakan Excel atau Notepad, lalu simpan. Aplikasi akan langsung memperbarui tampilan.

## Struktur Data CSV
Format file `Family.csv` adalah sebagai berikut:
`ID, Name, Role, Gender, FatherID, MotherID, SpouseID`

- **Gender**: `M` (Male) atau `F` (Female).
- **SpouseID**: Gunakan ID pasangan. Jika ada mantan pasangan, tambahkan suffix `x` (contoh: `4x`).

## Screenshot Aplikasi
![Tampilan Silsilah Keluarga](ResultUAS.png)


## Video Penjelasan (YouTube)
Silakan tonton penjelasan lengkap mengenai kode dan logika aplikasi pada link berikut:
[Link Video YouTube Anda di Sini](https://www.youtube.com/)

---
**Disusun Oleh:**
- **Nama**: Muhammad Irsyaad Zaini
- **NIM**: 125103050
- **Kelas**: C
- **Dosen**: DONNY MAULANA, S.Kom., MMSI
