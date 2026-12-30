// ESP32 WROOM-32 WiFi repeater (NAT) - needs ESP32 Arduino core 3.x
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

const char *HOME_SSID = "Anthony";
const char *HOME_PASS = "jesus0401";
const char *REP_SSID  = "Anthony_EXT";
const char *REP_PASS  = "jesus0401";

Adafruit_ST7735 tft(5, 2, 4);   // CS, DC, RST

void setup() {
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(ST77XX_BLACK);

  WiFi.mode(WIFI_AP_STA);
  WiFi.AP.begin();
  WiFi.AP.config(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1),
                 IPAddress(255, 255, 255, 0), IPAddress(192, 168, 4, 2),
                 IPAddress(8, 8, 8, 8));
  WiFi.AP.create(REP_SSID, REP_PASS);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(HOME_SSID, HOME_PASS);
}

void loop() {
  static int last = -1;
  bool up = WiFi.status() == WL_CONNECTED;
  if (up) WiFi.AP.enableNAPT(true);

  int state = up * 100 + WiFi.softAPgetStationNum();
  if (state != last) {
    last = state;
    tft.fillScreen(ST77XX_BLACK);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(8, 10); tft.print("WIFI REPEATER");
    tft.setCursor(8, 34); tft.print("Main: "); tft.print(up ? "OK" : "hindi konektado");
    tft.setCursor(8, 50); tft.print("Name: "); tft.print(REP_SSID);
    tft.setCursor(8, 66); tft.print("Devices: "); tft.print(WiFi.softAPgetStationNum());
  }
  delay(1000);
}
