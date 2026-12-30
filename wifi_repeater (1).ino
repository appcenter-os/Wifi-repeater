// ESP32 WROOM-32 WiFi repeater (NAT) - needs ESP32 Arduino core 3.x
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// Panimulang settings (mapapalitan sa web page)
String homeSsid = "Anthony", homePass = "jesus0401";
String repSsid = "Anthony_EXT", repPass = "jesus0401";

WebServer server(80);
Preferences prefs;
Adafruit_ST7735 tft(5, 2, 4);   // CS, DC, RST

String esc(String v) {
  v.replace("&", "&amp;"); v.replace("\"", "&quot;"); v.replace("<", "&lt;");
  return v;
}

bool allowed() {   // login: admin + password ng repeater
  if (server.authenticate("admin", repPass.c_str())) return true;
  server.requestAuthentication();
  return false;
}

String field(const char *label, const char *name, String value) {
  return String("<p>") + label + "<br><input name=" + name + " value=\"" + esc(value) +
         "\" style='width:100%;padding:10px'>";
}

void page() {
  if (!allowed()) return;
  String h = "<meta name=viewport content='width=device-width,initial-scale=1'>"
             "<meta charset=utf-8><body style='font-family:sans-serif;max-width:400px;margin:auto;padding:16px'>"
             "<h2>WiFi Repeater</h2><p>Main: ";
  h += WiFi.status() == WL_CONNECTED ? "konektado" : "hindi konektado";
  h += " | Devices: " + String(WiFi.softAPgetStationNum()) + "<form method=post action=/save>";
  h += field("Main WiFi name", "hs", homeSsid);
  h += field("Main WiFi password", "hp", homePass);
  h += field("Repeater name", "rs", repSsid);
  h += field("Repeater password (8 o higit pa)", "rp", repPass);
  h += "<p><button style='width:100%;padding:14px'>Save</button></form>";
  server.send(200, "text/html", h);
}

void save() {
  if (!allowed()) return;
  String hs = server.arg("hs"), hp = server.arg("hp"), rs = server.arg("rs"), rp = server.arg("rp");
  if (hs.length() < 1 || hs.length() > 32 || rs.length() < 1 || rs.length() > 32 ||
      rp.length() < 8 || rp.length() > 63 || hp.length() > 63) {
    server.send(400, "text/plain", "Mali: kulang o sobra ang haba. Bumalik at ayusin.");
    return;
  }
  prefs.putString("hs", hs); prefs.putString("hp", hp);
  prefs.putString("rs", rs); prefs.putString("rp", rp);
  server.send(200, "text/plain", "Saved. Magre-restart, kumonekta ulit.");
  delay(1500);
  ESP.restart();
}

void setup() {
  prefs.begin("rep");
  homeSsid = prefs.getString("hs", homeSsid); homePass = prefs.getString("hp", homePass);
  repSsid = prefs.getString("rs", repSsid);   repPass = prefs.getString("rp", repPass);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(ST77XX_BLACK);

  WiFi.mode(WIFI_AP_STA);
  WiFi.AP.begin();
  WiFi.AP.config(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1),
                 IPAddress(255, 255, 255, 0), IPAddress(192, 168, 4, 2),
                 IPAddress(8, 8, 8, 8));
  WiFi.AP.create(repSsid.c_str(), repPass.c_str());
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(homeSsid.c_str(), homePass.c_str());
  server.on("/", page);
  server.on("/save", HTTP_POST, save);
  server.begin();
}

void loop() {
  server.handleClient();
  static uint32_t tick = 0;
  if (millis() - tick < 1000) return;
  tick = millis();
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
    tft.setCursor(8, 50); tft.print("Name: "); tft.print(repSsid);
    tft.setCursor(8, 82); tft.print("Web: 192.168.4.1");
    tft.setCursor(8, 66); tft.print("Devices: "); tft.print(WiFi.softAPgetStationNum());
  }
}
