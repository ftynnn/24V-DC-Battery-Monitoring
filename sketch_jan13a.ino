#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <ModbusMaster.h>
#include <Adafruit_MLX90614.h>
#include <LiquidCrystal_I2C.h>

#include "var.h"
#include "actu.h"
#include "temp.h"
#include "pzem.h"
#include "net.h"
#include "display.h"

void setup() {
  Serial.begin(115200);
  lcd.begin();
  lcd.backlight();
  setPzem();
  setMlx();
  setActu();
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);

  btnQueue = xQueueCreate(20, sizeof(BtnEvent));

  xTaskCreatePinnedToCore(Task_BUTTON,          "BTN",      4096,   NULL, 3, NULL, 1);
  xTaskCreatePinnedToCore(Task_UI,              "UI",       8192,   NULL, 2, NULL, 1);
  xTaskCreatePinnedToCore(Task_WiFi_SCAN,       "WiFiScan", 4096,   NULL, 2, NULL, 0);
  xTaskCreatePinnedToCore(Task_WiFi_CONNECTION, "WiFiConn", 4096,   NULL, 2, NULL, 0);
  xTaskCreatePinnedToCore(Task_SEND_DATA,       "SENDdata", 8192,   NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(Task_PZEM,            "PZEM",     4096,   NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(Task_TEMP,            "MLX",      4096,   NULL, 1, NULL, 0);
  mainMenu == MENU_WIFI;
}

void loop() {

}
