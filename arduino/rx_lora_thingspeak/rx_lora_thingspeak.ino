#include "LoRaWan_APP.h"
#include "HT_SSD1306Wire.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include "secrets.h"   // copy secrets.example.h to secrets.h and fill it in

// ---------- WiFi ----------
const char* WIFI_SSID = SECRET_WIFI_SSID;
const char* WIFI_PASS = SECRET_WIFI_PASS;
const bool  SSID_HIDDEN = false;

// ---------- ThingSpeak ----------
const char* TS_KEY = SECRET_TS_WRITE_KEY;
const char* TS_URL = "http://api.thingspeak.com/update";

const unsigned long UPLOAD_INTERVAL = 20000UL;
const unsigned long WIFI_RETRY_MS   = 10000UL;
const unsigned long HTTP_TIMEOUT_MS = 8000UL;

// true = upload one dummy reading at every boot (diagnostics only)
#define TEST_UPLOAD_ON_BOOT  false

// ---------- LoRa ----------
#define RF_FREQUENCY          868000000
#define LORA_BANDWIDTH        0
#define LORA_SPREADING_FACTOR 7
#define LORA_CODINGRATE       1
#define LORA_PREAMBLE_LENGTH  8
#define LORA_SYMBOL_TIMEOUT   0
#define BUFFER_SIZE           200

static RadioEvents_t RadioEvents;
static SSD1306Wire display(0x3c, 500000, SDA_OLED, SCL_OLED, GEOMETRY_128_64, RST_OLED);

char rxBuf[BUFFER_SIZE];
char lastPacket[BUFFER_SIZE];

volatile bool newData = false;
bool pendingUpload = false;

int16_t rssi = 0;
int rxCount = 0;
int uploadCount = 0;
int failCount = 0;
int lastHttpCode = 0;
String lastEntry = "-";

unsigned long lastUpload = 0;
unsigned long lastWifiTry = 0;

const char  KEYS[8]   = {'T','P','D','E','S','G','O','C'};
const char* FIELDS[8] = {"field1","field2","field3","field4",
                         "field5","field6","field7","field8"};

void VextON(void) {
  pinMode(Vext, OUTPUT);
  digitalWrite(Vext, LOW);
}

void OnRxDone(uint8_t *payload, uint16_t size, int16_t r, int8_t snr) {
  if (size >= BUFFER_SIZE) size = BUFFER_SIZE - 1;
  memcpy(rxBuf, payload, size);
  rxBuf[size] = '\0';
  rssi = r;
  newData = true;
  Radio.Rx(0);
}

String getField(const String &data, char key) {
  int start = 0;
  int len = data.length();
  while (start < len) {
    int end = data.indexOf(',', start);
    if (end < 0) end = len;
    if (data.charAt(start) == key)
      return data.substring(start + 1, end);
    start = end + 1;
  }
  return "";
}

bool isNumeric(const String &s) {
  if (s.length() == 0) return false;
  bool digit = false, dot = false;
  for (int i = 0; i < (int)s.length(); i++) {
    char c = s.charAt(i);
    if (c >= '0' && c <= '9')    digit = true;
    else if (c == '.' && !dot)   dot = true;
    else if (c == '-' && i == 0) continue;
    else return false;
  }
  return digit;
}

void wifiConnect(bool blocking) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  if (SSID_HIDDEN)
    WiFi.begin(WIFI_SSID, WIFI_PASS, 0, NULL, true);
  else
    WiFi.begin(WIFI_SSID, WIFI_PASS);

  if (!blocking) return;

  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 40) {
    delay(500);
    Serial.print(".");
    tries++;
  }
}

void ensureWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastWifiTry < WIFI_RETRY_MS) return;
  lastWifiTry = millis();
  Serial.println("WiFi down -> reconnecting");
  WiFi.disconnect();
  wifiConnect(false);
}

bool uploadToCloud(const char *packet) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Upload skipped: no WiFi");
    return false;
  }

  String data = String(packet);
  String url  = String(TS_URL) + "?api_key=" + TS_KEY;
  int valid = 0;

  for (int i = 0; i < 8; i++) {
    String v = getField(data, KEYS[i]);
    if (isNumeric(v)) {
      url += "&" + String(FIELDS[i]) + "=" + v;
      valid++;
    }
  }

  if (valid == 0) {
    Serial.println("Upload skipped: no valid fields");
    return false;
  }

  Serial.printf("GET (%d fields)\n", valid);

  HTTPClient http;
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.begin(url);
  int code = http.GET();
  String resp = (code > 0) ? http.getString() : "";
  http.end();

  lastHttpCode = code;

  if (code == 200 && resp.length() && resp != "0") {
    uploadCount++;
    lastEntry = resp;
    Serial.printf("OK -> entry #%s\n", resp.c_str());
    return true;
  }

  failCount++;
  Serial.printf("FAIL code=%d resp=%s\n", code, resp.c_str());
  return false;
}

void showDisplay() {
  String p = String(lastPacket);
  display.clear();
  display.drawString(0, 0,  "RSSI:" + String(rssi) + "  RX:" + String(rxCount));
  display.drawString(0, 12, "WiFi:" + String(WiFi.status() == WL_CONNECTED ? "OK" : "--")
                            + "  HTTP:" + String(lastHttpCode));
  display.drawString(0, 26, p.substring(0, 21));
  display.drawString(0, 38, p.substring(21, 42));
  display.drawString(0, 52, "Up:" + String(uploadCount)
                            + " Fail:" + String(failCount)
                            + " #" + lastEntry);
  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);

  lastPacket[0] = '\0';

  VextON();
  delay(100);
  display.init();
  display.setFont(ArialMT_Plain_10);
  display.clear();
  display.drawString(0, 0, "Connecting WiFi...");
  display.display();

  wifiConnect(true);

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi OK: " + WiFi.localIP().toString());
    display.clear();
    display.drawString(0, 0,  "WiFi OK");
    display.drawString(0, 16, WiFi.localIP().toString());
    display.display();
  } else {
    Serial.println("\nWiFi FAILED");
    display.clear();
    display.drawString(0, 0, "WiFi FAILED");
    display.display();
  }
  delay(1200);

#if TEST_UPLOAD_ON_BOOT
  Serial.println("--- boot test upload ---");
  uploadToCloud("T25.0,P7.00,D200,E400,S230,G0.999,O300.0,C4.0");
  lastUpload = millis();
#endif

  RadioEvents.RxDone = OnRxDone;
  Radio.Init(&RadioEvents);
  Radio.SetChannel(RF_FREQUENCY);
  Radio.SetRxConfig(MODEM_LORA, LORA_BANDWIDTH, LORA_SPREADING_FACTOR,
                    LORA_CODINGRATE, 0, LORA_PREAMBLE_LENGTH,
                    LORA_SYMBOL_TIMEOUT, false, 0, true, 0, 0, false, true);

  Serial.println("RX + Cloud ready");
  Radio.Rx(0);
  showDisplay();
}

void loop() {
  Radio.IrqProcess();

  if (newData) {
    newData = false;
    strncpy(lastPacket, rxBuf, BUFFER_SIZE - 1);
    lastPacket[BUFFER_SIZE - 1] = '\0';
    rxCount++;
    pendingUpload = true;
    Serial.printf("RX #%d: %s (RSSI %d)\n", rxCount, lastPacket, rssi);
    showDisplay();
  }

  ensureWiFi();

  if (pendingUpload && (millis() - lastUpload >= UPLOAD_INTERVAL)) {
    lastUpload = millis();
    bool ok = uploadToCloud(lastPacket);
    if (ok) pendingUpload = false;
    Radio.Rx(0);
    showDisplay();
  }
}
