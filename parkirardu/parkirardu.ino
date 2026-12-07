#include <Servo.h>
#include <SoftwareSerial.h>
#include <math.h>

// ================= SERIAL KE ESP8266 =================
SoftwareSerial espSerial(10, 11); // RX=10, TX=11

// ================= KONFIGURASI PIN =================
const int PIN_NTC          = A0;
const int PIN_LDR          = A1;
const int PIN_TRIG_1       = 2;
const int PIN_ECHO_1       = 3;
const int PIN_TRIG_2       = 4;
const int PIN_ECHO_2       = 12;
const int PIN_SERVO        = 5;
const int PIN_LED_GRN      = 6;
const int PIN_LED_YLW      = 7;
const int PIN_LED_RED      = 8;
const int PIN_BUZZER       = 9;
const int PIN_LAMPU_PARKIR = 13;

const int BUZZER_ON  = LOW;
const int BUZZER_OFF = HIGH;

const int MAX_SLOT               = 3;
const int SERVO_TUTUP            = 0;
const int SERVO_BUKA             = 90;
const float JARAK_DETEKSI_CM     = 10.0;
const float JARAK_LEWAT_CM       = 13.0;
const unsigned long DELAY_TUTUP  = 1500;
const unsigned long JEDA_SCAN_MS = 1500; // Jeda 1.5 detik antar scan / ganti arah

const float R_FIXED = 10000.0;
const float BETA    = 3950.0;

Servo gateServo;

int slotKosong                  = MAX_SLOT;
bool mobilDiMasuk               = false;
bool mobilDiKeluar              = false;
bool palangTerbuka              = false;
bool tungguTutup                = false;
unsigned long waktuMulaiTutup   = 0;
unsigned long waktuScanTerakhir = 0;

int hitungOkupansi() {
  int terisi = MAX_SLOT - slotKosong;
  if (terisi < 0) terisi = 0;
  if (terisi > MAX_SLOT) terisi = MAX_SLOT;
  return (MAX_SLOT > 0) ? (int)(((long)terisi * 100L) / MAX_SLOT) : 0;
}

float bacaSuhuNTC() {
  long total = 0;
  for (int i = 0; i < 5; i++) {
    total += analogRead(PIN_NTC);
    delayMicroseconds(200);
  }
  float adc = total / 5.0;
  if (adc <= 5 || adc >= 1018) return -99.0;
  float rNTC = R_FIXED * (1023.0 / adc - 1.0);
  float steinhart = log(rNTC / 10000.0) / BETA;
  steinhart += 1.0 / (25.0 + 273.15);
  return (1.0 / steinhart) - 273.15;
}

// ================= KIRIM DATA KE ESP =================
void kirimKeESP() {
  int ldr = digitalRead(PIN_LDR);
  int okupansi = hitungOkupansi();
  float suhu = bacaSuhuNTC();

  // Format: DATA,slotKosong,maxSlot,okupansi,lampu,palang,suhu
  espSerial.print("DATA,");
  espSerial.print(slotKosong);             espSerial.print(",");
  espSerial.print(MAX_SLOT);               espSerial.print(",");
  espSerial.print(okupansi);               espSerial.print(",");
  espSerial.print(ldr);                    espSerial.print(",");
  espSerial.print(palangTerbuka ? 1 : 0);  espSerial.print(",");
  if (suhu == -99.0) {
    espSerial.println("0.0");
  } else {
    espSerial.println(suhu, 1);
  }
}

// ================= FUNGSI BANTU =================
float bacaJarak(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long durasi = pulseIn(echoPin, HIGH, 25000);
  if (durasi == 0) return -1;
  return (durasi * 0.0343) / 2.0;
}

void bunyiBuzzer(int kali) {
  for (int i = 0; i < kali; i++) {
    digitalWrite(PIN_BUZZER, BUZZER_ON);
    delay(100);
    digitalWrite(PIN_BUZZER, BUZZER_OFF);
    if (i < kali - 1) delay(80);
  }
}

void bukaPalang() {
  tungguTutup = false;
  if (!palangTerbuka) {
    palangTerbuka = true;
    gateServo.write(SERVO_BUKA);
  }
}

void mulaiTimerTutup() {
  if (palangTerbuka && !mobilDiMasuk && !mobilDiKeluar && !tungguTutup) {
    tungguTutup = true;
    waktuMulaiTutup = millis();
  }
}

void updateLampuSlot() {
  digitalWrite(PIN_LED_GRN, slotKosong >= 2 ? HIGH : LOW);
  digitalWrite(PIN_LED_YLW, slotKosong == 1 ? HIGH : LOW);
  digitalWrite(PIN_LED_RED, slotKosong == 0 ? HIGH : LOW);
}

void tampilStatusSerial(String kejadian) {
  int ldr = digitalRead(PIN_LDR);
  float suhu = bacaSuhuNTC();
  int okupansi = hitungOkupansi();

  Serial.println(F("--------------------------------"));
  Serial.print(F("Event    : ")); Serial.println(kejadian);
  Serial.print(F("Slot     : ")); Serial.print(slotKosong);
  Serial.print(F(" / ")); Serial.print(MAX_SLOT);
  Serial.print(F(" (Okupansi: ")); Serial.print(okupansi); Serial.println(F("%)"));
  Serial.print(F("Palang   : ")); Serial.println(palangTerbuka ? F("BUKA") : F("TUTUP"));
  Serial.print(F("Lampu    : ")); Serial.println(ldr == HIGH ? F("ON (Gelap)") : F("OFF (Terang)"));
  Serial.print(F("Suhu     : "));
  if (suhu == -99.0) Serial.println(F("ERR"));
  else { Serial.print(suhu, 1); Serial.println(F(" C")); }
}

// ================= SETUP =================
void setup() {
  Serial.begin(9600);
  espSerial.begin(9600);

  pinMode(PIN_TRIG_1, OUTPUT); pinMode(PIN_ECHO_1, INPUT);
  pinMode(PIN_TRIG_2, OUTPUT); pinMode(PIN_ECHO_2, INPUT);
  pinMode(PIN_LDR, INPUT);
  pinMode(PIN_LED_GRN, OUTPUT);
  pinMode(PIN_LED_YLW, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LAMPU_PARKIR, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, BUZZER_OFF);

  gateServo.attach(PIN_SERVO);
  gateServo.write(SERVO_TUTUP);

  updateLampuSlot();
  Serial.println(F("=== SISTEM PARKIR PINTAR SIAP ==="));
  tampilStatusSerial("Sistem Menyala");
  kirimKeESP();
}

// ================= LOOP =================
void loop() {
  unsigned long sekarang = millis();
  bool bolehScan = (waktuScanTerakhir == 0) || (sekarang - waktuScanTerakhir >= JEDA_SCAN_MS);

  // 1. Lampu Otomatis
  int statusLDR = digitalRead(PIN_LDR);
  digitalWrite(PIN_LAMPU_PARKIR, statusLDR == HIGH ? HIGH : LOW);

  // 2. Sensor Masuk
  float jarakMasuk = bacaJarak(PIN_TRIG_1, PIN_ECHO_1);
  if (jarakMasuk > 0 && jarakMasuk < JARAK_DETEKSI_CM && !mobilDiMasuk && bolehScan) {
    mobilDiMasuk = true;
    waktuScanTerakhir = sekarang;
    if (slotKosong > 0) {
      slotKosong--;
      updateLampuSlot();
      bukaPalang();
      bunyiBuzzer(1);
      tampilStatusSerial("MOBIL MASUK -> Palang BUKA");
      kirimKeESP();
    } else {
      bunyiBuzzer(2);
      tampilStatusSerial("PARKIR PENUH!");
      kirimKeESP();
    }
  } else if ((jarakMasuk == -1 || jarakMasuk > JARAK_LEWAT_CM) && mobilDiMasuk) {
    mobilDiMasuk = false;
    mulaiTimerTutup();
  }

  delay(15);

  // 3. Sensor Keluar
  float jarakKeluar = bacaJarak(PIN_TRIG_2, PIN_ECHO_2);
  if (jarakKeluar > 0 && jarakKeluar < JARAK_DETEKSI_CM && !mobilDiKeluar && bolehScan) {
    mobilDiKeluar = true;
    waktuScanTerakhir = sekarang;
    if (slotKosong < MAX_SLOT) {
      slotKosong++;
      updateLampuSlot();
      bukaPalang();
      bunyiBuzzer(1);
      tampilStatusSerial("MOBIL KELUAR -> Palang BUKA");
      kirimKeESP();
    }
  } else if ((jarakKeluar == -1 || jarakKeluar > JARAK_LEWAT_CM) && mobilDiKeluar) {
    mobilDiKeluar = false;
    mulaiTimerTutup();
  }

  // 4. Tutup Palang Otomatis
  if (tungguTutup && (millis() - waktuMulaiTutup >= DELAY_TUTUP)) {
    if (!mobilDiMasuk && !mobilDiKeluar) {
      tungguTutup = false;
      palangTerbuka = false;
      gateServo.write(SERVO_TUTUP);
      Serial.println(F(">> Palang TUTUP"));
      kirimKeESP();
    }
  }

  // 5. Kirim rutin setiap 2 detik
  static unsigned long lastKirim = 0;
  if (millis() - lastKirim >= 2000) {
    lastKirim = millis();
    kirimKeESP();
  }

  delay(40);
}