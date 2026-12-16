#include "LoRaWan_APP.h"
#include "HT_SSD1306Wire.h"

#define RF_FREQUENCY          868000000
#define TX_OUTPUT_POWER       14
#define LORA_BANDWIDTH        0
#define LORA_SPREADING_FACTOR 7
#define LORA_CODINGRATE       1
#define LORA_PREAMBLE_LENGTH  8

static RadioEvents_t RadioEvents;
static SSD1306Wire display(0x3c, 500000, SDA_OLED, SCL_OLED, GEOMETRY_128_64, RST_OLED);

char lineBuf[200];
int  lineIdx = 0;
int  sentCount = 0;

void VextON(void) {
  pinMode(Vext, OUTPUT);
  digitalWrite(Vext, LOW);
}

void OnTxDone(void)    { Radio.Sleep(); }
void OnTxTimeout(void) { Radio.Sleep(); }

void setup() {
  Serial.begin(115200);
  Mcu.begin(HELTEC_BOARD, SLOW_CLK_TPYE);

  VextON();
  delay(100);
  display.init();
  display.setFont(ArialMT_Plain_10);
  display.clear();
  display.drawString(0, 0, "TX READY");
  display.drawString(0, 20, "waiting data...");
  display.display();

  RadioEvents.TxDone = OnTxDone;
  RadioEvents.TxTimeout = OnTxTimeout;
  Radio.Init(&RadioEvents);
  Radio.SetChannel(RF_FREQUENCY);
  Radio.SetTxConfig(MODEM_LORA, TX_OUTPUT_POWER, 0, LORA_BANDWIDTH,
                    LORA_SPREADING_FACTOR, LORA_CODINGRATE,
                    LORA_PREAMBLE_LENGTH, false, true, 0, 0, false, 3000);
}

void sendPacket(char *data) {
  sentCount++;
  display.clear();
  display.drawString(0, 0, "SENDING #" + String(sentCount));
  display.drawString(0, 16, String(data).substring(0, 21));
  display.drawString(0, 32, String(data).substring(21, 42));
  display.drawString(0, 48, String(data).substring(42, 63));
  display.display();
  Radio.Send((uint8_t *)data, strlen(data));
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (lineIdx > 0) {
        lineBuf[lineIdx] = '\0';
        sendPacket(lineBuf);
        lineIdx = 0;
      }
    } else if (lineIdx < sizeof(lineBuf) - 1) {
      lineBuf[lineIdx++] = c;
    }
  }
  Radio.IrqProcess();
}
