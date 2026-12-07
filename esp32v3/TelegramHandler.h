#ifndef TELEGRAM_HANDLER_H
#define TELEGRAM_HANDLER_H

#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <HardwareSerial.h>
#include "Config.h"

extern WiFiClientSecure client;
extern UniversalTelegramBot bot;
extern HardwareSerial MegaSerial;

// Perintah yang menunggu konfirmasi (ACK) dari Mega
enum KodePerintah { CMD_SETPOINT, CMD_TIME, CMD_STOP, CMD_RESET, CMD_JUMLAH };

void inisialisasiTelegram();
void prosesTelegram();                 // panggil terus-menerus dari loop()
bool bacaTelegram();
void prosesPerintahTelegram(String teks);
void kirimMonitoring();
void kirimTelegram(String pesan);      // masuk antrian, dikirim bertahap (tanpa delay)
void tampilkanMenuBawah();
void konfirmasiACK(KodePerintah kode); // dipanggil saat Mega membalas ACK
void periksaTimeoutACK();              // dipanggil dari loop()

#endif
