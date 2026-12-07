#include "FirebaseHandler.h"
#include <HTTPClient.h>
#include <WiFi.h>

void kirimLogKeFirebase() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Firebase: WiFi tidak terhubung.");
    return;
  }

  String url = FIREBASE_URL + FIREBASE_PATH_LOGS + ".json";
  if (FIREBASE_AUTH.length() > 0) url += "?" + FIREBASE_AUTH;

  unsigned long epoch = getEpoch();

  String json = "{";
  json += "\"timestamp\":"    + String(epoch) + ",";
  json += "\"suhu\":"         + String(suhu, 2) + ",";
  json += "\"galat\":"        + String(errorSuhu, 2) + ",";
  json += "\"setpoint\":"     + String(setpointSuhu, 2) + ",";
  json += "\"deltaError\":"   + String(deltaError, 2) + ",";
  json += "\"tProses\":"      + String(tProses, 1) + ",";
  json += "\"wDetik\":"       + String(wDetik, 1) + ",";
  json += "\"state\":\""      + statusProses + "\",";
  json += "\"sisaDetik\":"    + String(sisaDetik) + ",";
  json += "\"servoPos\":"     + String(servoPos, 2) + ",";
  json += "\"tanggal\":\""    + tanggal + "\",";
  json += "\"waktu\":\""      + waktu + "\"";
  json += "}";

  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(5000);

  int httpCode = http.POST(json);

  if (httpCode == 200) {
    Serial.println("Firebase LOG OK.");
  } else {
    Serial.printf("Firebase LOG GAGAL: HTTP %d\n", httpCode);
    Serial.println(http.getString());
  }
  http.end();
}

void catatEventKeFirebase(String keterangan) {
  if (WiFi.status() != WL_CONNECTED) return;

  String url = FIREBASE_URL + FIREBASE_PATH_EVENT + ".json";
  if (FIREBASE_AUTH.length() > 0) url += "?" + FIREBASE_AUTH;

  String json = "{";
  json += "\"keterangan\":\"" + keterangan + "\",";
  json += "\"state\":\""      + statusProses + "\",";
  json += "\"tanggal\":\""    + tanggal + "\",";
  json += "\"waktu\":\""      + waktu + "\",";
  json += "\"suhu\":"         + String(suhu, 2) + ",";
  json += "\"setpoint\":"     + String(setpointSuhu, 2) + ",";
  json += "\"timestamp\":"    + String(getEpoch());
  json += "}";

  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(5000);
  int httpCode = http.PUT(json);
  if (httpCode == 200) {
    Serial.println("Firebase EVENT OK.");
  } else {
    Serial.printf("Firebase EVENT GAGAL: HTTP %d\n", httpCode);
  }
  http.end();
}