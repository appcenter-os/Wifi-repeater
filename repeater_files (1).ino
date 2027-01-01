// ESP32 WROOM-32 WiFi repeater (NAT) - needs ESP32 Arduino core 3.x
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <Update.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// Panimulang settings (mapapalitan sa web page)
String homeSsid = "Anthony", homePass = "jesus0401";
String repSsid = "wifi-repeater000918", repPass = "admin1234";

bool isFree = false;   // true = repeater na walang password

WebServer server(80);
File up;
bool failed = false;
String msgs[10], lastMsg;      // huling 10 message (nawawala pag restart)
bool redraw = false;
Preferences prefs;
Adafruit_ST7735 tft(5, 2, 4);   // CS, DC, RST

const char STYLE[] PROGMEM = R"CSS(
:root{color-scheme:dark}
*{box-sizing:border-box}
body{margin:0 auto;min-height:100vh;color:#eef0f6;font:15px/1.5 system-ui,-apple-system,Roboto,sans-serif;background:radial-gradient(600px at 0 0,#4f46e540,transparent),radial-gradient(600px at 100% 30%,#06b6d426,transparent),#0b0d14;background-attachment:fixed}
@keyframes in{from{opacity:0;transform:translateY(10px)}}
h2{font-size:28px;font-weight:800;letter-spacing:-.5px;margin:12px 0}
h3{margin:22px 0 6px;font-size:18px}
nav{display:flex;gap:4px;position:sticky;top:8px;z-index:2;background:#161926e6;border:1px solid #ffffff14;border-radius:16px;padding:5px}
nav a{flex:1;text-align:center;padding:10px 4px;border-radius:12px;color:#aab0c0;text-decoration:none;font-weight:600;font-size:13px}
nav a:active{background:#ffffff14}
body>form,body>p{background:#ffffff0a;border:1px solid #ffffff14;border-radius:20px;padding:16px;animation:in .4s ease}
body>form p{margin:8px 0;color:#aab0c0;font-size:13px}
input:not([type=checkbox]),textarea{width:100%!important;background:#0b0d14;color:#fff;border:1px solid #ffffff1f;border-radius:12px;padding:13px!important;font:inherit;font-size:16px;margin:5px 0}
input:focus,textarea:focus{outline:0;border-color:#6366f1;box-shadow:0 0 0 3px #6366f140}
input[type=checkbox]{width:20px;height:20px;accent-color:#6366f1;vertical-align:middle}
button,::file-selector-button{background:linear-gradient(135deg,#6366f1,#06b6d4);color:#fff;font-weight:700;border:0;border-radius:12px;padding:12px 18px;margin:4px 4px 4px 0}
button:active{transform:scale(.97)}
hr{border:0;margin:10px}
)CSS";

const char NAV[] = "<nav><a href=/>Settings</a><a href=/files>Files</a><a href=/msg>Messages</a></nav>";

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
             "<meta charset=utf-8><link rel=stylesheet href=/s.css><body style='padding:16px;max-width:400px;'>"
             + String(NAV) + ""
             "<h2>WiFi Repeater</h2><p>Main: ";
  h += WiFi.status() == WL_CONNECTED ? "konektado" : "hindi konektado";
  h += " | Devices: " + String(WiFi.softAPgetStationNum()) + "<form method=post action=/save>";
  h += field("Main WiFi name", "hs", homeSsid);
  h += field("Main WiFi password", "hp", homePass);
  h += field("Repeater name", "rs", repSsid);
  h += field("Repeater password (8 o higit pa)", "rp", repPass);
  h += "<p><label><input type=checkbox name=free ";
  if (isFree) h += "checked";
  h += "> Free WiFi (walang password)</label>";
  h += "<p><button style='width:100%;padding:14px'>Save</button></form>";
  h += "<form method=post action=/reboot onsubmit=\"return confirm('I-reboot?')\"><button style='width:100%'>Reboot</button></form>";
  server.send(200, "text/html", h);
}

void filesPage() {
  if (!allowed()) return;
  String h = "<meta name=viewport content='width=device-width,initial-scale=1'><meta charset=utf-8><link rel=stylesheet href=/s.css>"
             "<body style='padding:16px;max-width:480px;'>"
             + String(NAV) + ""
             "<h2>ESP32 Files</h2><p>Libre: ";
  h += String((LittleFS.totalBytes() - LittleFS.usedBytes()) / 1024) + " KB";
  h += "<form method=post action=/up enctype=multipart/form-data>"
       "<input type=file name=f required> <button>Upload</button></form><hr>";
  File root = LittleFS.open("/");
  for (File f = root.openNextFile(); f; f = root.openNextFile()) {
    String n = esc(f.name());
    h += "<p><b>" + n + "</b> (" + String(f.size() / 1024.0, 1) + " KB)<br>"
         "<form action=/dl style=display:inline><input type=hidden name=f value=\"" + n + "\"><button>Download</button></form> "
         "<form method=post action=/del style=display:inline onsubmit=\"return confirm('Burahin?')\">"
         "<input type=hidden name=f value=\"" + n + "\"><button>Delete</button></form>";
  }
  h += "<hr><h3>OTA update</h3><p>Piliin ang .ino.bin (hindi merged)"
       "<form method=post action=/ota enctype=multipart/form-data>"
       "<input type=file name=f accept=.bin required> <button>Update</button></form>";
  server.send(200, "text/html", h);
}

void back() {
  server.sendHeader("Location", "/files");
  server.send(303);
}

void onFile() {
  if (!server.authenticate("admin", repPass.c_str())) return;
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    String n = u.filename;
    if (n.length() > 60) n = n.substring(n.length() - 60);
    up = LittleFS.open("/" + n, "w");
    failed = !up;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (up && up.write(u.buf, u.currentSize) != u.currentSize) failed = true;
  } else if (up) {                       // tapos o naputol
    String path = up.path();
    up.close();
    if (failed || u.status == UPLOAD_FILE_ABORTED) LittleFS.remove(path);
  }
}

void onOta() {
  if (!server.authenticate("admin", repPass.c_str())) return;
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) Update.begin(UPDATE_SIZE_UNKNOWN);
  else if (u.status == UPLOAD_FILE_WRITE) Update.write(u.buf, u.currentSize);
  else if (u.status == UPLOAD_FILE_END) Update.end(true);
  else Update.abort();
}

void msgPage() {   // walang login: lahat ng nakakonekta ay puwede
  String h = "<meta name=viewport content='width=device-width,initial-scale=1'><meta charset=utf-8><link rel=stylesheet href=/s.css>"
             "<body style='padding:16px;max-width:480px;'>"
             + String(NAV) + ""
             "<h2>Messages</h2><form method=post>"
             "<input name=n placeholder=Pangalan maxlength=16 required style='width:100%;padding:10px'>"
             "<textarea name=m placeholder='Message o link' maxlength=200 required style='width:100%;padding:10px'></textarea>"
             "<button style='width:100%;padding:12px'>Send</button></form><a href=/msg>Refresh</a>";
  for (int i = 0; i < 10; i++)
    if (msgs[i].length()) h += "<p style='word-break:break-all'>" + esc(msgs[i]);
  server.send(200, "text/html", h);
}

void msgSend() {
  String n = server.arg("n").substring(0, 16), m = server.arg("m").substring(0, 200);
  if (n.length() && m.length()) {
    for (int i = 9; i > 0; i--) msgs[i] = msgs[i - 1];
    msgs[0] = n + ": " + m;
    lastMsg = msgs[0];
    redraw = true;
  }
  server.sendHeader("Location", "/msg");
  server.send(303);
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
  prefs.putBool("free", server.hasArg("free"));
  server.send(200, "text/plain", "Saved. Magre-restart, kumonekta ulit.");
  delay(1500);
  ESP.restart();
}

void setup() {
  pinMode(0, INPUT_PULLUP);                 // BOOT button
  LittleFS.begin(true);
  prefs.begin("rep");
  homeSsid = prefs.getString("hs", homeSsid); homePass = prefs.getString("hp", homePass);
  repSsid = prefs.getString("rs", repSsid);   repPass = prefs.getString("rp", repPass);
  isFree = prefs.getBool("free", false);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.fillScreen(ST77XX_BLACK);

  WiFi.mode(WIFI_AP_STA);
  WiFi.AP.begin();
  WiFi.AP.config(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1),
                 IPAddress(255, 255, 255, 0), IPAddress(192, 168, 4, 2),
                 IPAddress(8, 8, 8, 8));
  WiFi.AP.create(repSsid.c_str(), isFree ? "" : repPass.c_str());
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(homeSsid.c_str(), homePass.c_str());
  server.on("/", page);
  server.on("/save", HTTP_POST, save);
  server.on("/reboot", HTTP_POST, [] {
    if (!allowed()) return;
    server.send(200, "text/plain", "Nagre-reboot. Kumonekta ulit pagkalipas ng ilang segundo.");
    delay(1000);
    ESP.restart();
  });
  server.on("/files", filesPage);
  server.on("/s.css", [] { server.send_P(200, "text/css", STYLE); });
  server.on("/msg", HTTP_GET, msgPage);
  server.on("/msg", HTTP_POST, msgSend);
  server.on("/up", HTTP_POST, [] {
    if (!allowed()) return;
    if (failed) server.send(507, "text/plain", "Hindi na-save. Puno na yata.");
    else back();
  }, onFile);
  server.on("/dl", [] {
    if (!allowed()) return;
    String n = server.arg("f");
    File f = LittleFS.open("/" + n, "r");
    if (!f || f.isDirectory()) { server.send(404, "text/plain", "Wala"); return; }
    server.sendHeader("Content-Disposition", "attachment; filename=\"" + n + "\"");
    server.streamFile(f, "application/octet-stream");
    f.close();
  });
  server.on("/del", HTTP_POST, [] {
    if (!allowed()) return;
    LittleFS.remove("/" + server.arg("f"));
    back();
  });
  server.on("/ota", HTTP_POST, [] {
    if (!allowed()) return;
    bool ok = Update.isFinished() && !Update.hasError();
    server.send(200, "text/plain", ok ? "OK, magre-restart na" : "Hindi nag-update");
    if (ok) { delay(1000); ESP.restart(); }
  }, onOta);
  server.begin();
}

void loop() {
  server.handleClient();
  static uint32_t held = 0;                  // BOOT nang 5 segundo = default
  if (digitalRead(0) == HIGH) held = 0;
  else if (!held) held = millis();
  else if (millis() - held > 5000) {
    prefs.remove("rs"); prefs.remove("rp"); prefs.remove("free");
    tft.fillScreen(ST77XX_BLACK);
    tft.setCursor(8, 50); tft.print("RESET sa default");
    delay(1500);
    ESP.restart();
  }
  static uint32_t tick = 0;
  if (millis() - tick < 1000) return;
  tick = millis();
  static int last = -1;
  bool up = WiFi.status() == WL_CONNECTED;
  if (up) WiFi.AP.enableNAPT(true);

  int state = up * 100 + WiFi.softAPgetStationNum();
  if (state != last || redraw) {
    redraw = false;
    last = state;
    tft.fillScreen(ST77XX_BLACK);
    tft.setTextColor(ST77XX_WHITE);
    tft.setCursor(8, 10); tft.print("WIFI REPEATER");
    tft.setCursor(8, 34); tft.print("Main: "); tft.print(up ? "OK" : "hindi konektado");
    tft.setCursor(8, 50); tft.print("Name: "); tft.print(repSsid);
    tft.setCursor(8, 98); tft.print(isFree ? "FREE WiFi" : "May password");
    tft.setCursor(8, 82); tft.print("Web: 192.168.4.1");
    tft.setCursor(0, 112); tft.print(lastMsg.substring(0, 52));
    tft.setCursor(8, 66); tft.print("Devices: "); tft.print(WiFi.softAPgetStationNum());
  }
}
