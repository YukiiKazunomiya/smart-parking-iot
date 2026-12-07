#define BLYNK_TEMPLATE_ID   "TMPL6tKOF1dPA"
#define BLYNK_TEMPLATE_NAME "parkir pintar"
#define BLYNK_AUTH_TOKEN    "yU5M8xGMeEbjyF9oP5SPGO-JrvICF7hA"

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <SoftwareSerial.h>

char ssid[] = "Numberone";
char pass[] = "pecco1go";

// D2 = GPIO4 (RX NodeMCU <- divider dari TX pin 11 UNO)
// D1 = GPIO5 (TX NodeMCU -> RX pin 10 UNO)
SoftwareSerial unoSerial(4, 5);

#define VPIN_SLOT_KOSONG  V0
#define VPIN_MAX_SLOT     V1
#define VPIN_OKUPANSI     V2
#define VPIN_SUHU         V3
#define VPIN_PALANG       V4

// Buffer antrean data saat offline (maksimal 30 baris terbaru agar RAM ESP8266 tetap aman)
const int MAX_BUFFER = 30;
String offlineBuffer[MAX_BUFFER];
int bufferCount = 0;
int bufferHead  = 0;
int bufferTail  = 0;

unsigned long lastReconnectAttempt = 0;
unsigned long lastFlushTime        = 0;

void simpanKeBuffer(const String& line) {
  if (bufferCount < MAX_BUFFER) {
    offlineBuffer[bufferTail] = line;
    bufferTail = (bufferTail + 1) % MAX_BUFFER;
    bufferCount++;
  } else {
    // Timpa data terlama bila antrean penuh
    offlineBuffer[bufferHead] = line;
    bufferHead = (bufferHead + 1) % MAX_BUFFER;
    bufferTail = (bufferTail + 1) % MAX_BUFFER;
  }
}

bool kirimSatuBarisKeBlynk(const String& line) {
  if (!Blynk.connected()) return false;
  if (!line.startsWith("DATA,")) return true;

  int p1 = line.indexOf(',', 5);
  int p2 = line.indexOf(',', p1 + 1);
  int p3 = line.indexOf(',', p2 + 1);
  int p4 = line.indexOf(',', p3 + 1);
  int p5 = line.indexOf(',', p4 + 1);

  if (p1 < 0 || p2 < 0 || p3 < 0 || p4 < 0) return true;

  int slotKosong = line.substring(5, p1).toInt();
  int maxSlot    = line.substring(p1 + 1, p2).toInt();
  int okupansi   = line.substring(p2 + 1, p3).toInt();
  int palang     = line.substring(p4 + 1, p5 > p4 ? p5 : line.length()).toInt();
  float suhu     = (p5 > p4) ? line.substring(p5 + 1).toFloat() : 0.0;

  Blynk.virtualWrite(VPIN_SLOT_KOSONG, slotKosong);
  Blynk.virtualWrite(VPIN_MAX_SLOT, maxSlot);
  Blynk.virtualWrite(VPIN_OKUPANSI, okupansi);
  Blynk.virtualWrite(VPIN_PALANG, palang);
  if (p5 > p4) {
    Blynk.virtualWrite(VPIN_SUHU, suhu);
  }
  return true;
}

void kirimUlangBuffer() {
  if (!Blynk.connected() || bufferCount == 0) return;

  // Kirim bertahap (maksimal 5 data per 300 ms) agar tidak membanjiri koneksi Blynk
  if (millis() - lastFlushTime < 300) return;
  lastFlushTime = millis();

  int dikirim = 0;
  while (bufferCount > 0 && dikirim < 5 && Blynk.connected()) {
    String item = offlineBuffer[bufferHead];
    bufferHead = (bufferHead + 1) % MAX_BUFFER;
    bufferCount--;
    kirimSatuBarisKeBlynk(item);
    dikirim++;
  }

  if (dikirim > 0) {
    Serial.print("Flush buffer terkirim: ");
    Serial.print(dikirim);
    Serial.print(" | Sisa antrean: ");
    Serial.println(bufferCount);
  }
}

void prosesData(String line) {
  line.trim();
  if (line.length() == 0) return;

  Serial.print("RAW: ");
  Serial.println(line);

  if (!line.startsWith("DATA,")) return;

  int p1 = line.indexOf(',', 5);
  int p2 = line.indexOf(',', p1 + 1);
  int p3 = line.indexOf(',', p2 + 1);
  int p4 = line.indexOf(',', p3 + 1);
  int p5 = line.indexOf(',', p4 + 1);

  if (p1 < 0 || p2 < 0 || p3 < 0 || p4 < 0) return;

  int slotKosong = line.substring(5, p1).toInt();
  int maxSlot    = line.substring(p1 + 1, p2).toInt();
  int okupansi   = line.substring(p2 + 1, p3).toInt();
  int palang     = line.substring(p4 + 1, p5 > p4 ? p5 : line.length()).toInt();
  float suhu     = (p5 > p4) ? line.substring(p5 + 1).toFloat() : 0.0;

  Serial.print("Slot: "); Serial.print(slotKosong);
  Serial.print("/"); Serial.print(maxSlot);
  Serial.print(" | Okupansi: "); Serial.print(okupansi);
  Serial.print("% | Palang: "); Serial.print(palang);
  Serial.print(" | Suhu: "); Serial.println(suhu, 1);

  if (WiFi.status() == WL_CONNECTED && Blynk.connected()) {
    kirimUlangBuffer();
    kirimSatuBarisKeBlynk(line);
  } else {
    simpanKeBuffer(line);
    Serial.print("Disimpan ke buffer offline (total: ");
    Serial.print(bufferCount);
    Serial.println(")");
  }
}

void cobaKonekCepat() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(ssid, pass);
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 4000) {
      delay(250);
    }
  }

  if (WiFi.status() == WL_CONNECTED && !Blynk.connected()) {
    Blynk.config(BLYNK_AUTH_TOKEN);
    Blynk.connect(2000);
  }
}

void setup() {
  Serial.begin(9600);
  unoSerial.begin(9600);
  unoSerial.setTimeout(100);

  WiFi.mode(WIFI_STA);
  Serial.println("\nMode hybrid online/offline + buffer aktif.");
  cobaKonekCepat();
  Serial.println(Blynk.connected() ? "Blynk terhubung!" : "Jalan mode offline (simpan ke buffer).");
}

void loop() {
  if (WiFi.status() == WL_CONNECTED && Blynk.connected()) {
    Blynk.run();
    kirimUlangBuffer();
  } else if (millis() - lastReconnectAttempt >= 10000) {
    lastReconnectAttempt = millis();
    cobaKonekCepat();
  }

  if (unoSerial.available()) {
    String masuk = unoSerial.readStringUntil('\n');
    prosesData(masuk);
  }
}