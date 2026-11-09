# Multiboard IoT Project: ESP32 & Arduino Mega 2560

Proyek ini merupakan sistem IoT berbasis *multiboard* yang mengintegrasikan **ESP32 v3** dan **Arduino Mega 2560 v4** untuk melakukan monitoring dan kontrol cerdas (seperti sistem Hidroponik atau otomatisasi lainnya).

## 📁 Struktur Folder
* **`esp32v3/`**: Kode program untuk board ESP32. Berfungsi sebagai *gateway* komunikasi data ke internet.
* **`mega2560v4/`**: Kode program untuk board Arduino Mega 2560. Berfungsi sebagai pusat pemrosesan sensor dan kontrol logika.

---

## 🚀 Fitur Utama

### 🛠️ ESP32 v3 (Communication & Gateway)
* **Firebase Integration**: Mengirimkan data sensor dan menerima instruksi kontrol secara *real-time* via `FirebaseHandler`.
* **Telegram Bot**: Fitur notifikasi dan interaksi perintah langsung lewat chat aplikasi Telegram via `TelegramHandler`.

### 🧠 Arduino Mega 2560 v4 (Core Controller)
* **Fuzzy Logic Controller**: Otomatisasi keputusan cerdas berbasis logika Fuzzy (`Fuzzy.cpp`).
* **Sensor & Actuator Management**: Membaca data multi-sensor (`Sensors.cpp`) dan mengendalikan perangkat keluaran (`Control.cpp`).
* **Inter-board Communication**: Modul komunikasi data serial antar-board dengan ESP32 (`Communication.cpp`).
* **Display Interface**: Menampilkan status sistem secara lokal (`Display.cpp`).

---

## 🛠️ Persyaratan Perangkat Keras (Hardware)
* Board ESP32 (v3)
* Board Arduino Mega 2560 (v4)
* Kabel Serial/Jumper untuk interkoneksi antar-board (TX/RX)
* *Sensor & Aktuator terkait (sesuai skema rangkaian)*

---

## 💻 Cara Penggunaan

### 1. Kloning Repositori
```bash
git clone https://github.com
cd NAMA_REPOSITORI
```

### 2. Pengaturan Berkas Privat (`.gitignore`)
Pastikan Anda membuat berkas `.env` atau mengonfigurasi kredensial WiFi, Firebase Token, dan Telegram Bot Token Anda di dalam file terpisah agar data sensitif tidak terunggah ke publik.

### 3. Upload Kode
1. Buka folder `mega2560v4/mega2560v4.ino` menggunakan Arduino IDE, lalu unggah ke board Arduino Mega.
2. Buka folder `esp32v3/esp32v3.ino` menggunakan Arduino IDE, lalu unggah ke board ESP32.

---

## 📝 Catatan Pengembangan
* Pastikan *Baud Rate* komunikasi serial antara ESP32 dan Arduino Mega diatur sama pada file `Communication.h`.
* Selalu perbarui pustaka (*library*) Arduino Anda jika terjadi eror kompilasi pada modul Firebase atau Telegram.
