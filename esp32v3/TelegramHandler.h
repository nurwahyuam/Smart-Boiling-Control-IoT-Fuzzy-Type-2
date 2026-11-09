#ifndef TELEGRAM_HANDLER_H
#define TELEGRAM_HANDLER_H

#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include "Config.h"

extern WiFiClientSecure client;
extern UniversalTelegramBot bot;

void inisialisasiTelegram();
void bacaTelegram();
void prosesPerintahTelegram(String teks);
void kirimMonitoring();
void kirimTelegram(String pesan);
void tampilkanMenuBawah();

#endif