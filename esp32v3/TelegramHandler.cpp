#include "TelegramHandler.h"

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

void inisialisasiTelegram() {
  client.setInsecure();
  bot.sendMessage(
    CHAT_ID,
    "SISTEM PEREBUSAN HERBAL\n\n"
    "ESP32 berhasil terhubung.\n"
    "Kirim /start untuk membuka menu kontrol.",
    ""
  );
}

void kirimTelegram(String pesan) {
  if (WiFi.status() != WL_CONNECTED) return;
  bot.sendMessage(CHAT_ID, pesan, "");
}

void tampilkanMenuBawah() {
  String keyboardJson = "[[\"Set Suhu\"], [\"Set Waktu\"], [\"Status Sistem\"], [\"Mulai Proses\"]]";
  bot.sendMessageWithReplyKeyboard(
    CHAT_ID, 
    "Menu Kontrol Perebusan aktif.\nSilakan pilih menu di bawah:", 
    "", 
    keyboardJson, 
    true, 
    false 
  );
}

void bacaTelegram() {
  int jumlahPesan = bot.getUpdates(bot.last_message_received + 1);
  while (jumlahPesan) {
    for (int i = 0; i < jumlahPesan; i++) {
      String chat_id = bot.messages[i].chat_id;
      String teks    = bot.messages[i].text;
      if (chat_id != CHAT_ID) continue;
      teks.trim();
      prosesPerintahTelegram(teks);
    }
    jumlahPesan = bot.getUpdates(bot.last_message_received + 1);
  }
}

void prosesPerintahTelegram(String teks) {
  if (teks == "/start" || teks == "/help" || teks == "/menu") {
    tampilkanMenuBawah();
    return;
  }

  if (teks == "Set Suhu") {
    bot.sendMessage(CHAT_ID, "Ketik perintah berikut untuk mengatur suhu:\n/setpoint 90", "");
    return;
  }

  if (teks == "Set Waktu") {
    bot.sendMessage(CHAT_ID, "Ketik perintah berikut untuk mengatur waktu:\n/time 30", "");
    return;
  }

  if (teks == "Status Sistem" || teks == "/status") {
    // Kirim perintah ke Mega
    extern HardwareSerial MegaSerial;
    MegaSerial.println("CMD,STATUS");
    
    String pesan = "STATUS MONITORING\n\n";
    pesan += "State: " + statusProses + "\n";
    if (dataTersedia) {
      pesan += "Suhu: " + String(suhu, 2) + " °C\n";
      pesan += "Setpoint: " + String(setpointSuhu, 2) + " °C\n";
      pesan += "Galat: " + String(errorSuhu, 2) + " °C\n";
      pesan += "Tanggal: " + tanggal + "\n";
      pesan += "Waktu: " + waktu + "\n";
      pesan += "Sisa waktu: " + formatWaktu(sisaDetik);
    } else {
      pesan += "Belum menerima data sensor.";
    }
    bot.sendMessage(CHAT_ID, pesan, "");
    return;
  }

  if (teks == "Mulai Proses") {
    bot.sendMessage(CHAT_ID, "Sistem akan otomatis mulai jika setpoint suhu dan waktu sudah diatur. Pastikan sensor dalam keadaan siap.", "");
    return;
  }

  // --- PERINTAH BAWAAN ---
  extern HardwareSerial MegaSerial;
  
  if (teks.startsWith("/setpoint")) {
    int sp = teks.indexOf(' ');
    if (sp == -1) { bot.sendMessage(CHAT_ID, "Format: /setpoint 90", ""); return; }
    float nilai = teks.substring(sp + 1).toFloat();
    if (nilai <= 0 || nilai > 150) {
      bot.sendMessage(CHAT_ID, "Setpoint tidak valid! 1-150 °C.", ""); return;
    }
    MegaSerial.print("CMD,SETPOINT,");
    MegaSerial.println(nilai, 2);
    bot.sendMessage(CHAT_ID, "Setpoint dikirim: " + String(nilai, 2) + " °C", "");
  }
  else if (teks.startsWith("/time")) {
    int sp = teks.indexOf(' ');
    if (sp == -1) { bot.sendMessage(CHAT_ID, "Format: /time 30", ""); return; }
    int nilai = teks.substring(sp + 1).toInt();
    if (nilai < 1 || nilai > 1440) {
      bot.sendMessage(CHAT_ID, "Waktu tidak valid! 1-1440 menit.", ""); return;
    }
    MegaSerial.print("CMD,TIME,");
    MegaSerial.println(nilai);
    bot.sendMessage(CHAT_ID, "Waktu dikirim: " + String(nilai) + " menit", "");
  }
  else if (teks == "/stop") {
    MegaSerial.println("CMD,STOP");
    bot.sendMessage(CHAT_ID, "Perintah STOP dikirim.", "");
  }
  else if (teks == "/reset") {
    MegaSerial.println("CMD,RESET");
    notifStarted = notifT90 = notifFinished = false;
    bot.sendMessage(CHAT_ID, "Perintah RESET dikirim.", "");
  }
}

void kirimMonitoring() {
  String pesan = "🌿 *MONITORING PEREBUSAN*\n";
  pesan += "━━━━━━━━━━━━━━━\n";
  pesan += "🌡 Suhu     : " + String(suhu, 2) + " °C\n";
  pesan += "🎯 Setpoint : " + String(setpointSuhu, 2) + " °C\n";
  pesan += "📉 Galat    : " + String(errorSuhu, 2) + " °C\n";
  pesan += "📌 Status   : " + statusProses + "\n";
  pesan += "⏳ Sisa     : " + formatWaktu(sisaDetik) + "\n";
  pesan += "━━━━━━━━━━━━━━━\n";
  pesan += "🕒 " + tanggal + "  " + waktu;

  kirimTelegram(pesan);
}