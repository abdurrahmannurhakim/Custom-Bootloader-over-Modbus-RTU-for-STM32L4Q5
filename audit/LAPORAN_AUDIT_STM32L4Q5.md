# Laporan audit bootloader STM32L4Q5CGTx

Tanggal: 26 Oktober 2026. Audit source lokal dan pengujian host; tidak ada akses, erase, pemrograman, atau perubahan option bytes pada perangkat.

**Hasil:** ditemukan masalah yang dapat merusak RAM, menulis di luar partisi aplikasi, menghapus halaman flash yang salah, menggantung komunikasi, dan menjalankan image yang tidak lengkap. Perbaikan source sudah diterapkan. Build dan pengujian logika lulus. Hasil ini **belum merupakan persetujuan penggunaan produksi**: kompatibilitas updater, perpindahan ke firmware utama, kondisi listrik, dan beberapa risiko power-loss masih memerlukan pengujian perangkat.

## Ruang lingkup dan dasar

Diperiksa alur startup/main, linker FLASH/RAM, akses flash, protokol Modbus slave UART1, callbacks UART, supervisor/IWDG, konfigurasi FreeRTOS, serta HAL flash yang digunakan. Fokus pengujian adalah konfigurasi aktif: STM32L4Q5xx, USART interrupt, slave 17, 38400 baud. Fitur master/TCP/USB/DMA yang tidak diaktifkan bukan konfigurasi yang divalidasi. Library GUI dan FreeRTOS/HAL vendor tidak diaudit seluruh barisnya.

Target proyek adalah STM32L4Q5CGTx, flash 1 MiB dan SRAM 320 KiB. Rujukan primer: [datasheet STM32L4Q5](https://www.st.com/resource/en/datasheet/stm32l4q5ag.pdf), [reference manual RM0432](https://www.st.com.cn/resource/en/reference_manual/rm0432-stm32l4-series-advanced-armbased-32bit-mcus-stmicroelectronics.pdf), [errata ES0510 Rev 4](https://www.st.com/resource/en/errata_sheet/es0510-stm32l4p5xxq5xx-device-errata-stmicroelectronics.pdf), dan [spesifikasi Modbus V1.1b3](https://www.modbus.org/docs/Modbus_Application_Protocol_V1_1b3.pdf). Nomor part fisik, silicon revision, option bytes dan proteksi aktual belum dibaca dari perangkat.

## Temuan dan perbaikan

Nomor baris pada kolom bukti merujuk salinan sebelum perubahan di `audit/original/`. P0 berarti berpotensi merusak memori/flash secara serius; P1 berarti kegagalan boot, update, atau komunikasi.

| ID | Prioritas | Bukti dan dampak | Perbaikan |
|---|---|---|---|
| F01 | P0 | `Core/Modules/modbus/Modbus.c:1828,1852`: `flashBuf[48]` ditulis untuk semua register FC16. Paket 25 register sudah melampaui buffer; pengecekan baru dilakukan setelah penulisan dan setelah ACK. | Buffer tersebut dihapus. FC16 divalidasi lengkap lalu dikonversi melalui register map; update menggunakan staging doubleword 8 byte. Diuji juga melalui fungsi FC16 asli. |
| F02 | P0 | `internal_flash.c:25,45`: nomor halaman dihitung dari FLASH_BASE tanpa relatif terhadap bank. Alamat 0x08080000 seharusnya bank 2 halaman 0, tetapi menghasilkan 128. Nilai ini dapat menumpahkan bit page ke field lain dan menargetkan halaman tidak sesuai. | Nomor page relatif terhadap bank; seluruh jalur mutasi menolak layout tidak didukung. |
| F03 | P0 | `Modbus.c:1870,1872` dan `internal_flash.c:62`: pointer write terus naik tanpa batas, tanpa pemeriksaan byteSize, dan tanpa memeriksa hasil HAL. Dapat melampaui aplikasi menuju signature/data lain. | Batas aplikasi diperiksa sebelum unlock, termasuk padding dan overflow panjang. Error menghentikan sesi; status HAL, lock dan readback diperiksa. |
| F04 | P1 | `main.c:138,148`: cukup menemukan satu word bukan 0xFFFFFFFF untuk menjalankan aplikasi. Erased vector, stack invalid, reset vector genap/di luar aplikasi tetap dapat dijalankan. | Validasi MSP pada SRAM/alias SRAM2, alignment 8 byte, Thumb bit, dan alamat entry. Tombol boot PC14 tetap bisa memaksa bootloader. |
| F05 | P1 | `main.c:621`: C tetap mengakses frame setelah MSP diganti; PRIMASK tetap 1 saat aplikasi dimulai. Firmware dengan HAL_Delay/SysTick dapat macet. RCC deinit dipanggil setelah tick dimatikan sehingga timeout HAL tidak berjalan. | RCC deinit dilakukan dengan tick hidup. Handoff naked assembly mengatur konteks, MSP, barrier, mengaktifkan interrupt, lalu BX; tidak ada akses stack setelah pergantian MSP. Diperiksa pada O0 dan O2. |
| F06 | P1 | `app_modbus.c` dan `Modbus.c`: DONE langsung reset, byteSize tidak dipakai, vector ditulis pada paket pertama. Reset di tengah penerimaan dapat mencoba menjalankan image parsial. | Erase halaman vector terlebih dahulu; simpan 8 byte vector di RAM sampai DONE. DONE mensyaratkan semua byte diterima, vector masuk panjang image, dan seluruh operasi tulis/readback berhasil. Ini mengurangi risiko; bukan transaksi atomik tahan semua power-loss. |
| F07 | P1 | `Modbus.c:1872`: pembulatan setiap paket ke 8 byte membuat gap jika ukuran paket bukan kelipatan 8; padding berisi isi buffer lama. | Staging menggabungkan byte antarpaket. Padding 0xFF hanya pada doubleword terakhir; byte order lama dipertahankan. |
| F08 | P1 | `Modbus.c:1355,1360` dan validasi FC15/16: batas satu register menggunakan `>`; quantity nol, panjang frame, byte-count, dan offset coil tidak divalidasi konsisten. Bisa membaca data stale atau melewati register map. | Batas alamat eksklusif, quantity standar, panjang frame tepat, byte-count cocok, dan penjumlahan 32 bit. CRC salah tidak dibalas sebagai exception. |
| F09 | P1 | `ModbusConfig.h` MAX_BUFFER=1024 sedangkan indeks/count ring uint8_t. Counter wrap pada 256 dan overflow tidak pernah terdeteksi. | Buffer menjadi 255 byte, cukup untuk semua FC aktif pada batas standar; guard compile mencegah konfigurasi incompatible. Frame berlebih dibuang sebagai overflow. |
| F10 | P1 | Flag FC03/06/16 dan satu `start_address` dipakai lintas task tanpa antrian/locking. Paket berikutnya dapat menimpa event. ACK dikirim sebelum flash ditulis. | Seluruh state update dan UART recovery dimiliki TaskModbusSlave. Handler sinkron memproses request dan error sebelum respons. App task hanya melakukan setup. |
| F11 | P1 | `app_modbus.c:135`: setelah UART 38400 dikonfigurasi, `huart1.Init.BaudRate` diganti menjadi kode pilihan `5`. Recovery UART memakai nilai salah tersebut. | Baudrate handle selalu 38400, init diperiksa, recovery dilakukan pemilik UART. |
| F12 | P1 | `sendTxBuffer`: tunggu TC tanpa timeout; supervisor hanya melihat task pembungkus yang masih hidup walau slave macet. | Tunggu state UART dan TC dibatasi 1000 ms dengan yield; error TX di-abort. Supervisor sekarang melihat heartbeat task slave, termasuk saat tidak ada trafik. |
| F13 | P0 | `main.c:144`: signature panjang 64 karakter ditulis dengan sizeof+1 (66 byte dari objek 65 byte), alamat 0x080CFFF8 hanya menyisakan 8 byte di halaman. Programming membentang sampai 0x080D003F. | Signature dipertahankan sesuai konfirmasi pengguna bahwa diperlukan firmware. Nilai asli 64 karakter ASCII + NUL ditulis di alamat asli melalui EnsureFirmwareSignature, panjang tepat 65 byte (footprint 72 byte). Signature valid tidak ditulis ulang. Seluruh footprint harus kosong sebelum penulisan baru; tidak ada erase kedua halaman. Status HAL/lock/readback diperiksa. |
| F14 | P1 | `internal_flash.c`: wait BSY tak terbatas, status unlock diabaikan, dan skip erase berdasarkan isi 0xFF tidak menjamin ECC word masih virgin. | Mengembalikan HAL_BUSY bila busy, menggunakan timeout HAL, memeriksa status, selalu erase untuk sesi baru, dan tidak memprogram doubleword all-ones. |

Tambahan: pemeriksaan hasil pembuatan task/kernel; timeout output debug UART; helper pemeriksaan kosong tidak melakukan akses word di luar end address. HAL vendor yang tersedia sudah mematikan/reset data cache dalam programming/erase, sehingga tidak diganti dengan implementasi cache baru.

## Batas memori dan layout yang didukung

| Area | Alamat |
|---|---|
| Bootloader yang diizinkan linker | 0x08000000–0x0801DFFF (120 KiB) |
| Gap sebelum aplikasi | 0x0801E000–0x0801FFFF |
| Aplikasi | 0x08020000–0x080CEFFF, 716800 byte / 700 KiB |
| End eksklusif aplikasi | 0x080CF000 |
| Alamat signature lama | 0x080CFFF8 |

Updater hanya mengizinkan flash 1 MiB, DBANK=1, tanpa bank swap (FB_MODE=0), dengan halaman 4 KiB. Ada 175 halaman aplikasi. Layout single-bank 8 KiB ditolak karena batas 0x080CF000 berada di tengah halaman; erase bisa merusak area di sebelahnya. Sesuai permintaan pengguna, startup kini mengubah hanya RDP0 menjadi RDP1 sesudah signature terverifikasi. DBANK, bank swap, BOR, WRP, dan PCROP tidak diubah oleh setup ini. Pemeriksaan layout membatasi operasi mutasi; boot image lama yang vector-nya valid tetap dimungkinkan.

`USER_FLASH_END` tetap bernilai inklusif seperti semula; pemanggil baru memakai `USER_FLASH_LIMIT` eksklusif. Semua API range menggunakan end eksklusif.

## Dampak terhadap updater PC yang harus diperiksa

Alamat register dan kode command dipertahankan:

1. FC06 register 100 = 10012 (`UPDATE_FW_COMMAND`).
2. FC03/04 memicu erase bila command tersebut aktif. Respons sukses baru diberikan sesudah erase selesai; register 500 = 10012. **Pengirim harus memberi timeout cukup untuk erase 175 halaman dan menunggu respons.** Ini berubah dari ACK dini pada source lama.
3. FC06 register 100 = 10013 (`READY`).
4. FC16 mulai register 1000, tepat 4 register: byteSize high/low, wordSize high/low. byteSize harus panjang image yang sesungguhnya, 8..716800. wordSize tetap diterima tetapi tidak digunakan karena satuannya tidak dijelaskan source.
5. FC16 mulai register 2000 membawa byte stream berurutan, 1..123 register. Urutan payload firmware tetap low byte kemudian high byte setiap register. Paket tidak harus kelipatan 8 byte. Tidak boleh mengirim padding paket tambahan; hanya high byte tidak terpakai dari register terakhir boleh ada jika panjang image ganjil.
6. FC06 register 100 = 10014 (`DONE`). Image hanya diaktifkan setelah jumlah byte tepat dan operasi flash berhasil. Respons dikirim sebelum reset; jika TX gagal sesudah commit, image tetap sudah tersimpan dan reset dapat terjadi.

Kegagalan state/flash dikembalikan sebagai exception Modbus 4; struktur request invalid sebagai exception 3, alamat invalid sebagai 2. Sesi baru harus mulai dari command 10012. Jangan pipeline paket selama erase/program. Kode uploader dan firmware utama tidak tersedia di folder ini: kompatibilitas akhir keduanya belum dapat dipastikan.

Signature tetap dibuat pada perangkat kosong di alamat aslinya, 0x080CFFF8, dengan nilai `012d24a19088a885867adeb5019103b56e356de5dad2e9c4a800a8a7b404f08b`. Fungsi khusus `EnsureFirmwareSignature` membaca/memvalidasi sebelum menulis 65 byte termasuk NUL, tanpa membaca byte ke-66 di luar objek string. Penulisan doubleword memakai footprint 72 byte sampai 0x080D003F. Melintasi batas halaman bukan kesalahan dengan sendirinya untuk programming doubleword; yang penting adalah panjang benar dan tidak merusak data lain.

Signature yang sudah benar dipertahankan, termasuk padding legacy yang mungkin berbeda. Jika ada isi berbeda/parsial atau konflik pada footprint, fungsi mengembalikan error tanpa erase/overwrite. Jika programming gagal, flash dikunci dan bootloader tetap berjalan untuk diagnosis; aplikasi tidak dijalankan selama pemeriksaan signature gagal. Pembuatan signature yang terputus dapat memerlukan recovery/provisioning terkontrol; bootloader tidak menghapus halaman yang mungkin memuat konfigurasi lain untuk memperbaikinya.

**Koreksi atas audit tahap pertama:** penghentian pembuatan signature telah dibatalkan setelah pengguna menegaskan bahwa signature diperlukan firmware. Alamat dan formatnya tidak diganti. API update aplikasi tetap tidak boleh menulis area signature; pengecualian dibatasi pada fungsi signature dengan nilai/alamat tetap.

## Setup signature dan RDP1 otomatis

Sesuai permintaan pengguna, `main()` memanggil `SetupFirmwareProtection()` sebelum jump aplikasi maupun startup scheduler:

1. `EnsureFirmwareSignature()` mempertahankan signature valid atau menulisnya jika seluruh footprint kosong; alamat dan isi tetap sama dengan kode awal.
2. Hanya setelah verifikasi signature berhasil, `EnsureRdpLevel1()` memeriksa RDP aktif dari `FLASH->OPTR`.
3. Jika RDP=0xAA (Level 0), kode memeriksa layout, unlock flash/option bytes, meminta **hanya** `OPTIONBYTE_RDP` dengan `OB_RDP_LEVEL_1` (0xBB), lalu memeriksa image register OPTR. Bit selain RDP harus tetap sama.
4. Setelah programming berhasil, kode memanggil `HAL_FLASH_OB_Launch()` untuk reload option bytes/reset. Keberhasilan programming register belum dianggap bukti proteksi aktif; boot berikutnya memeriksa lagi RDP yang sudah diload.
5. Jika sudah RDP1 (termasuk encoding selain 0xBB), tidak ada penulisan option bytes atau reset ulang. Jika sudah RDP2, kode mempertahankannya; tidak mencoba downgrade. Kode ini tidak pernah meminta RDP2 atau RDP0.
6. Signature valid yang sudah ada dengan RDP0 tetap menyebabkan setup RDP1. Ini menangani reset di antara penulisan signature dan setup proteksi.
7. Error signature menghentikan setup sebelum akses programming option bytes. Error unlock/program/verification/reload membuat kode mengunci kembali akses programming dan tetap di bootloader, tidak melompat ke aplikasi. Jika reload ternyata return HAL_OK tanpa reset, itu diperlakukan sebagai error.

**Build ini mengaktifkan RDP1 otomatis ketika dijalankan pada chip RDP0 dengan signature yang berhasil diverifikasi.** Tombol boot tidak membatalkan setup proteksi. Urutan provisioning harus memperhitungkan ini: program komponen yang diperlukan sebelum membiarkan bootloader berjalan pertama kali, atau gunakan updater aplikasi milik bootloader sesudah proteksi aktif.

Kenaikan RDP0 ke RDP1 tidak memicu mass erase main flash; penurunan RDP1 ke RDP0 dapat menghapus flash. Kode yang ditambahkan hanya meminta kenaikan 0 ke 1. Jika proteksi diaktifkan ketika debugger JTAG/SWD masih terhubung, ST mensyaratkan power-on reset; lakukan power cycle sesuai prosedur board sebelum menilai boot/update standalone. Rujukan: [RM0432 bagian 3.5.1](https://www.stmicroelectronics.com.cn/resource/en/reference_manual/dm00310109.pdf).

Host test memverifikasi urutan signature-sebelum-OBProgram, first boot, signature existing/RDP0, semua 256 encoding RDP (termasuk mempertahankan RDP2), tidak mengubah bit OPTR lainnya, tidak erase main flash, serta injeksi kegagalan signature/unlock/program/readback/reload. Reset hardware ditiru dengan longjmp. **Tidak ada perangkat yang diprogram dalam sesi ini; status RDP chip nyata dan perilaku power/reset belum diverifikasi.**

## Risiko tersisa dan batas hasil audit

- **P1 — Tidak ada checksum seluruh image, identitas target yang diverifikasi terhadap image, signature kriptografi yang diverifikasi, ataupun nomor urut/offset paket. String signature tetap yang digunakan firmware dipertahankan; mekanisme tersebut tidak melakukan verifikasi kriptografi image dalam source ini.** CRC Modbus hanya melindungi tiap frame. Paket valid yang duplikat/tertukar dapat merusak image meskipun jumlah byte tepat. Solusi lengkap memerlukan perubahan protokol uploader dan metadata persisten; tidak ditambahkan secara sepihak. Jika respons paket hilang, hentikan sesi dan mulai erase/update dari awal; jangan melanjutkan dengan retry buta.
- **P1 — Power-loss saat erase halaman vector atau programming doubleword terakhir.** Menunda vector membantu saat transfer terputus, tetapi flash erase/program bukan transaksi atomik. ES0510 2.2.4 mencatat masalah ECC terkait reset saat operasi flash. Tidak ada A/B image, recovery metadata persisten, atau rollback. Perlu fault-injection power-cut dan desain commit terpisah untuk jaminan lebih kuat. Jika pembacaan vector memicu NMI akibat ECC, tahan PC14 rendah saat reset untuk melewati pembacaan aplikasi dan masuk recovery; jalur ini juga perlu diuji di board.
- **P1 — Errata SRAM reset ES0510 2.2.6 belum ditangani startup.** Startup memanggil SystemInit sebelum inisialisasi RAM, tanpa workaround tiap instance 32 KiB. Penyesuaiannya perlu mempertimbangkan SRAM2 parity option bytes; tidak ditambahkan dummy read membabi buta pada SRAM parity yang belum diinisialisasi. Periksa silicon revision/parity dan implementasikan workaround ST yang sesuai sebelum klaim keselamatan produk.
- **P1 — Kontrak aplikasi tujuan belum diuji.** Firmware utama harus dilink di 0x08020000, mempertahankan/mengatur VTOR dengan benar, dan menangani IWDG yang sudah aktif. IWDG tidak dapat dimatikan setelah dinyalakan bootloader. Validasi vector tidak membuktikan isi instruksi, semua ISR, atau integritas image lama. Aplikasi tanpa refresh watchdog tetap dapat reset berulang.
- Stack high-water mark, heap minimum, latency IRQ, timeout updater, drift LSI/watchdog, WRP/RDP/PCROP, tegangan minimum programming, BOR, dan reliabilitas RS485 perlu pengukuran hardware. Pemeriksaan source dan stub HAL tidak mensimulasikan ini.
- Tidak dilakukan sertifikasi MISRA, IEC 61508/ISO 26262, atau pembuktian formal. Ada satu warning compiler tersisa di callback GUI: parameter `u8x8` tidak digunakan; bukan temuan crash.

## Verifikasi yang sudah dilakukan

- Build semua source dan link dengan GNU Arm 11.3.rel1 milik STM32CubeIDE, menggunakan source/include/linker **dari folder ini**. Build original O0 dan patched O0/O2 berhasil. Detail ukuran final berada di `audit/build-*/size.txt`; seluruhnya muat dalam 120 KiB linker FLASH.
- Source asli menghasilkan warning counter ring dan perbandingan signed error; warning tersebut tidak ada pada patched.
- Memeriksa disassembly handoff O0/O2: setelah `MSR MSP` hanya barrier, `CPSIE i`, dan `BX r1`; tidak ada akses frame C/call sebelum branch. Bukti di `audit/handoff-*.txt`.
- Pengujian host mengekstrak fungsi C produksi untuk parser, ring, flash, state update, dan handler FC16; register/HAL ditiru dalam proses host. **261980 assertions lulus**, termasuk 100000 frame CRC-valid/invalid/malformed, overflow ring, penolakan batas, mapping kedua bank, unaligned/overflow size, erase/unlock/program/readback error, invalid vector, DONE dini, dan update ukuran 9..716800 byte.
- Diuji stream dengan chunk 6 dan 246 byte, panjang akhir ganjil, padding, lintas bank, vector belum aktif sebelum DONE, dan byte sentinel di luar partisi tetap utuh. Tes signature mencakup nilai/alamat asli, 9 doubleword, batas 65/72 byte, valid existing/legacy padding, occupied footprint, konflik pada word terakhir, penolakan layout untuk penulisan baru, kegagalan unlock/program/readback, larangan erase, serta preservasi signature sepanjang update aplikasi.
- Tes tersebut tidak menjalankan MCU/FreeRTOS asli. UART ISR, scheduler race nyata, NMI/ECC, brownout, handoff, dan aktivasi RDP1 pada perangkat belum diuji.

## Berkas dan reproduksi

- `audit/original/`: salinan byte asli delapan file sebelum modifikasi; tujuh file produksi berubah.
- `audit/changes.patch`: perbedaan untuk review.
- `audit/manifest.json`: SHA-256 original dan current.
- `audit/build.ps1`: build terpisah, tidak menghapus atau memakai output Debug lama, dan tidak melakukan flash perangkat.
- `audit/test_host.py`: tes C produksi dengan host GCC dan HAL tiruan.
- `audit/summarize.py`: regenerasi patch/hash dan pemeriksaan assembly handoff.

Dari root proyek, jalankan PowerShell `./audit/build.ps1 -Variant Patched -Optimization O0` atau `-Optimization O2`. Script memakai path toolchain lokal yang tercantum di dalamnya. Untuk tes host, gunakan Python bundled atau Python 3 biasa: `python audit/test_host.py`; GCC host yang digunakan adalah `C:/msys64/ucrt64/bin/gcc.exe`.

Build hasil audit berupa ELF sengaja ditempatkan di subfolder audit. Output `.bin/.hex` lama dalam Debug bukan hasil build source yang diperbaiki. File makefile Debug masih membawa path absolute proyek asal; rebuild dari CubeIDE perlu regenerate makefile, atau gunakan script audit.

## Uji perangkat sebelum dipakai

1. Sebelum menjalankan build dengan auto-RDP1, backup full flash dan catat option bytes/REV_ID. Uji first boot RDP0, reload/reset, boot berikutnya tanpa programming ulang, dan updater standalone pada RDP1. Jangan menurunkan RDP untuk sekadar memeriksa hasil karena regresi proteksi dapat menghapus flash. Verifikasi checksum bootloader dan area data di luar aplikasi sebelum/sesudah pengujian.
2. Uji signature kosong, signature valid existing, konflik/partial signature, dan pastikan firmware utama dapat membaca string yang sama dari alamat lama. Uji boot aplikasi lama yang diketahui baik, aplikasi kosong, MSP invalid, entry bukan Thumb, tombol boot, dan startup firmware utama dengan watchdog aktif.
3. Uji updater asli, timeout erase, paket 24/25/123 register, stream tidak kelipatan 8, ukuran ganjil, batas maksimum, dan update ulang pada bootloader yang sama.
4. Kirim CRC salah, payload terpotong, length berlebih, quantity nol, register 4999/5000, dan gangguan/overrun UART. Pastikan komunikasi pulih atau watchdog bekerja sesuai desain.
5. Verifikasi erase/program melintasi 0x08080000 dan batas akhir 0x080CF000, termasuk WRP/program error.
6. Putus daya saat erase awal, erase bank kedua, tiap tahap program, dan commit vector. Pastikan perangkat dapat masuk recovery; tanpa hasil ini jangan menyatakan tahan power-loss.
7. Ukur stack task, free heap, interval watchdog terburuk, serta tegangan/suhu operasional. Periksa dan tangani errata SRAM dengan konfigurasi parity aktual.
