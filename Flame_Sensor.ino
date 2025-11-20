/********************************************************************
   ESP32 Fire Alarm BLE - FULLY COMPATIBLE WITH NimBLE-Arduino 2.x (2025+)
   Tested with Arduino-ESP32 core 3.x + NimBLE-Arduino 2.1.0+
********************************************************************/

#include <Arduino.h>
#include <Preferences.h>
#include <NimBLEDevice.h>

// ========================= CONFIG =========================
#define USE_FLAME_SENSOR true
#define USE_LM35         false
#define USE_DHT11        false

// ========================= PINS =========================
#define FLAME_PIN       34    // Input-only, active LOW
#define TEMP_PIN        35
#define BUZZER_PIN      25
#define LED_PIN         26
#define ONBOARD_LED     2

// ========================= BLE UUIDs =========================
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHAR_SENSOR_UUID    "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define CHAR_STATE_UUID     "05252574-046c-4234-8c46-9532185799a7"
#define CHAR_COMMAND_UUID   "8687353f-45d6-4357-92a3-7c73797669a8"
#define CHAR_LOG_UUID       "0122955f-1e47-443b-936d-e9029a73e659"

// ========================= Globals =========================
Preferences prefs;
NimBLEServer* pServer = nullptr;
NimBLECharacteristic* pSensor = nullptr;
NimBLECharacteristic* pState = nullptr;
NimBLECharacteristic* pCmd = nullptr;
NimBLECharacteristic* pLog = nullptr;

struct Config {
  float tempTh = 55.0f;
  uint8_t duration = 30;
} cfg;

bool connected = false;
bool alarmOn = false;
bool silenced = false;
unsigned long alarmStart = 0;
unsigned long lastFlame = 0;
const unsigned long DEBOUNCE = 1000;

// ======================== Helpers ========================
bool flameDetected() {
#if USE_FLAME_SENSOR
  return digitalRead(FLAME_PIN) == LOW;
#else
  return false;
#endif
}

float readTemp() {
#if USE_LM35
  int raw = analogRead(TEMP_PIN);
  return (raw / 4095.0f) * 3.3f * 100.0f;
#elif USE_DHT11
  static bool started = false;
  #include <DHT.h>
  static DHT dht(TEMP_PIN, DHT11);
  if (!started) { dht.begin(); started = true; delay(2000); }
  float t = dht.readTemperature();
  return isnan(t) ? -99.0f : t;
#else
  return -99.0f;
#endif
}

void log(const String& s) {
  Serial.println("[LOG] " + s);
  if (pLog && connected) {
    pLog->setValue(s.c_str());
    pLog->notify();
  }
}

void setAlarm(bool on) {
  alarmOn = on;
  digitalWrite(BUZZER_PIN, (on && !silenced) ? HIGH : LOW);
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  uint8_t st = on ? 1 : 0;
  if (pState) {
    pState->setValue(&st, 1);
    pState->notify();
  }
  if (on) alarmStart = millis();
}

void sendSensor() {
  float t = readTemp();
  bool f = flameDetected();
  uint8_t data[5];
  memcpy(data, &t, 4);
  data[4] = f ? 1 : 0;
  if (pSensor) {
    pSensor->setValue(data, 5);
    pSensor->notify();
  }
}

// ======================== BLE Callbacks (NimBLE 2.x API) ========================
class ServerCB : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo) override {
    connected = true;
    digitalWrite(ONBOARD_LED, HIGH);
    log("Dashboard connected");

    // Optional: improve iOS/Android connection stability
    pServer->updateConnParams(connInfo.getConnHandle(), 24, 48, 0, 300);
  }

  void onDisconnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo, int reason) override {
    connected = false;
    digitalWrite(ONBOARD_LED, LOW);
    log("Dashboard disconnected - restarting advertising");
    NimBLEDevice::startAdvertising();
  }
};

class CmdCB : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
    std::string v = pChar->getValue();
    if (v.empty()) return;

    String cmd = String(v.c_str());
    cmd.trim();
    cmd.toUpperCase();
    log("CMD: " + cmd);

    if (cmd == "SILENCE") {
      silenced = true;
      setAlarm(false);
      log("Silenced");
    }
    else if (cmd == "RESET") {
      silenced = false;
      if (!flameDetected() && readTemp() < cfg.tempTh) {
        setAlarm(false);
        log("Reset OK");
      }
    }
    else if (cmd.startsWith("TEST:")) {
      int sec = cmd.substring(5).toInt();
      if (sec <= 0) sec = 5;
      log("TEST alarm " + String(sec) + "s");
      setAlarm(true);
      delay(sec * 1000);
      if (!silenced) setAlarm(false);
    }
    else if (cmd.startsWith("SETTH:")) {
      float th = cmd.substring(6).toFloat();
      if (th >= 30 && th <= 150) {
        cfg.tempTh = th;
        prefs.begin("fire", false);
        prefs.putFloat("th", th);
        prefs.end();
        log("Threshold = " + String(th, 1) + "°C");
      }
    }
    else if (cmd == "ON") { setAlarm(true); log("Manual ON"); }
    else if (cmd == "OFF") { setAlarm(false); log("Manual OFF"); }
  }
};

// ======================== Setup & Loop ========================
void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(ONBOARD_LED, OUTPUT);
#if USE_FLAME_SENSOR
  pinMode(FLAME_PIN, INPUT);
#endif

  prefs.begin("fire", true);
  cfg.tempTh = prefs.getFloat("th", 55.0f);
  prefs.end();

  log("Fire Alarm starting - Th: " + String(cfg.tempTh, 1) + "°C");

  NimBLEDevice::init("Aegis Sentinel");
  pServer = NimBLEDevice::createServer();
  pServer->setCallbacks(new ServerCB());

  NimBLEService* pSvc = pServer->createService(SERVICE_UUID);

  pSensor = pSvc->createCharacteristic(CHAR_SENSOR_UUID,
              NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  pState  = pSvc->createCharacteristic(CHAR_STATE_UUID,
              NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  pCmd    = pSvc->createCharacteristic(CHAR_COMMAND_UUID,
              NIMBLE_PROPERTY::WRITE);
  pLog    = pSvc->createCharacteristic(CHAR_LOG_UUID,
              NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);

  pCmd->setCallbacks(new CmdCB());
  pSvc->start();

  NimBLEAdvertising* pAdv = NimBLEDevice::getAdvertising();
  pAdv->addServiceUUID(SERVICE_UUID);
  pAdv->enableScanResponse(true);          // ← New name in 2.x
  pAdv->setAppearance(0x00);
  // Better connection parameters for phones
  pAdv->setPreferredParams(0x06, 0x12);     // ← Replaces setMin/MaxPreferred

  // Device name is NOT advertised automatically anymore in 2.x → add manually
  pAdv->setName("Aegis Sentinel");

  pAdv->start();

  log("BLE ready - NimBLE 2.x");
}

void loop() {
  bool flame = flameDetected();
  float temp = readTemp();
  sendSensor();

  // Flame debounce
  if (flame && (millis() - lastFlame > DEBOUNCE)) {
    if (!alarmOn) {
      log("FLAME DETECTED!");
      setAlarm(true);
    }
    lastFlame = millis();
  }

  // Temperature hysteresis
  static bool tempHigh = false;
  if (temp > cfg.tempTh + 2) tempHigh = true;
  if (temp < cfg.tempTh - 3) tempHigh = false;
  if (tempHigh && !alarmOn) {
    log("HIGH TEMP: " + String(temp, 1) + "°C");
    setAlarm(true);
  }

  // Auto silence
  if (alarmOn && cfg.duration > 0 && !silenced &&
      (millis() - alarmStart > cfg.duration * 1000UL) &&
      !flame && temp < cfg.tempTh) {
    log("Auto silenced after " + String(cfg.duration) + "s");
    silenced = true;
    setAlarm(false);
  }

  delay(250);
}