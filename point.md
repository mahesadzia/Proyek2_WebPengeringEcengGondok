# Catatan Diskusi: Web Pengering Eceng Gondok

Untuk melanjutkan di akun lain: unggah file ini bersama zip proyek terbaru, lalu minta "lanjutkan dari point.md".

## Proyek
- Laravel (Blade, Tailwind, Alpine) + ESP32 (`proyek.ino`) + DHT11.
- ESP32 mengirim data ke `POST /api/sensor`; data masuk ke batch id 1.
- Preferensi: setiap poin diskusi dicatat di `point.md`.

## Diskusi 1 (17/12/2026): Tombol ON/OFF heater dan fan di menu Batch
Selesai:
- Tombol ON/OFF Heater dan Kipas exhaust di tiap kartu batch (terkunci jika batch non aktif).
- Migration baru: kolom `heater_on`, `kipas_on`.
- Route `PATCH /batch/{batch}/perangkat` -> `BatchController@updatePerangkat`.
- Nonaktifkan batch = heater dan kipas ikut mati.
- Balasan `/api/sensor` berisi `perintah.heater` dan `perintah.kipas`.
- `proyek.ino`: kontrol relay; heater mati jika suhu >= 45 C atau sensor gagal; semua mati jika koneksi/server gagal.
- Perbaikan bug: route status ganda memanggil `toggleStatus` yang tidak ada.

File diubah: `proyek.ino`, `routes/web.php`, `routes/api.php`, `app/Models/Batch.php`,
`app/Http/Controllers/BatchController.php`, `resources/views/batches/index.blade.php`,
`database/migrations/2026_12_17_000000_add_perangkat_to_batches_table.php`

Belum dikerjakan / perlu dicek:
- [ ] `php artisan migrate`, lalu `npm run dev` atau `npm run build`
- [ ] Pin relay (asumsi heater 26, kipas 27, aktif LOW), lalu upload ulang ke ESP32
- [ ] Samakan `API_TOKEN` di `proyek.ino` dengan `IOT_API_TOKEN` di `.env`
- [ ] Uji di aplikasi dan alat (baru dicek sintaks PHP saja)
- Hanya tombol pada batch id 1 yang mengendalikan alat.
