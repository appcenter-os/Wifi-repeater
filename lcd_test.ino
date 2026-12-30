// LCD test: dapat magpalit ng PULA, BERDE, ASUL at may numero
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

Adafruit_ST7735 tft(5, 2, 4);   // CS, DC(A0), RESET  (SDA=23, SCK=18)

void setup() {
  WiFi.softAP("LCD-TEST", "12345678");   // patunay na tumatakbo ang code
  tft.initR(INITR_BLACKTAB);
  tft.setSPISpeed(4000000);              // mabagal para sa mahabang wire
  tft.setRotation(1);
}

void loop() {
  static int n = 0;
  const uint16_t color[] = {ST77XX_RED, ST77XX_GREEN, ST77XX_BLUE};
  const char *name[] = {"PULA", "BERDE", "ASUL"};
  tft.fillScreen(color[n % 3]);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(3);
  tft.setCursor(20, 30); tft.print(name[n % 3]);
  tft.setCursor(20, 80); tft.print(n);
  n++;
  delay(1500);
}
