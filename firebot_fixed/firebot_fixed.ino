#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include "esp_camera.h"

// -------------------------------------------------------
// WiFi credentials
// -------------------------------------------------------
const char* ssid     = "Net Nai";
const char* password = "Annur112358";

// -------------------------------------------------------
// Telegram config
// -------------------------------------------------------
const char* BOT_TOKEN = "8773277278:AAGQkKPfCAKtXmgHPDlh7_QzvsPiQBp_G5A";
const char* CHAT_ID   = "5259328233";

// -------------------------------------------------------
// AI Thinker ESP32-CAM pin definitions — do NOT change
// -------------------------------------------------------
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// -------------------------------------------------------
// UART config (uncomment to enable)
// -------------------------------------------------------
// #define UART_RX   14
// #define UART_TX   15
// #define UART_BAUD 9600

// -------------------------------------------------------
// Sensor variables
// -------------------------------------------------------
float  temperature   = 34.5;
float  humidity      = 62.0;
bool   fireDetected  = false;
bool   flameDetected = false;
int    gasLevel      = 120;
bool   motorRunning  = false;
bool   pumpActive    = false;
String robotStatus   = "Standby";

// -------------------------------------------------------
// Alert state flags
// -------------------------------------------------------
bool alertFireSent  = false;
bool alertClearSent = true;

// -------------------------------------------------------
// Single HTTP server on port 80
// Stream is served at /stream on the same port
// -------------------------------------------------------
WebServer server(80);

bool cameraOK = false;

// -------------------------------------------------------
// Camera init
// -------------------------------------------------------
void initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_VGA;
  config.jpeg_quality = 12;
  config.fb_count     = 2;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("[Camera] Init FAILED: 0x%x\n", err);
    cameraOK = false;
    return;
  }
  cameraOK = true;
  Serial.println("[Camera] Init OK");
}

// -------------------------------------------------------
// MJPEG stream — served on port 80 at /stream
// Uses raw WiFiClient so the connection stays open
// -------------------------------------------------------
void handleStream() {
  if (!cameraOK) {
    server.send(503, "text/plain", "Camera not available");
    return;
  }

  WiFiClient client = server.client();

  // Send multipart headers manually
  client.print(F("HTTP/1.1 200 OK\r\n"
                 "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n"
                 "Cache-Control: no-cache\r\n"
                 "Access-Control-Allow-Origin: *\r\n"
                 "Connection: close\r\n\r\n"));

  while (client.connected()) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) { delay(10); continue; }

    client.print(F("--frame\r\n"
                   "Content-Type: image/jpeg\r\n"));
    client.printf("Content-Length: %u\r\n\r\n", fb->len);
    client.write(fb->buf, fb->len);
    client.print(F("\r\n"));
    esp_camera_fb_return(fb);

    server.handleClient(); // keep dashboard responsive during stream
    delay(40);             // ~25 fps
  }
}

// -------------------------------------------------------
// Telegram sender
// -------------------------------------------------------
void sendTelegram(String message) {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  message.replace(" ", "%20");
  message.replace("\n", "%0A");
  message.replace("!", "%21");
  String url = "https://api.telegram.org/bot";
  url += BOT_TOKEN;
  url += "/sendMessage?chat_id=";
  url += CHAT_ID;
  url += "&text=";
  url += message;
  http.begin(url);
  int code = http.GET();
  Serial.println(code > 0
    ? "[Telegram] OK: "   + String(code)
    : "[Telegram] FAIL: " + http.errorToString(code));
  http.end();
}

// -------------------------------------------------------
// Alert logic
// -------------------------------------------------------
void checkAndAlert() {
  bool danger = fireDetected || flameDetected;

  if (danger && !alertFireSent) {
    String msg = "%F0%9F%94%A5 FIRE ALERT - Robot activated%0A";
    msg += "Temp: "    + String(temperature, 1) + " C%0A";
    msg += "Gas: "     + String(gasLevel)        + " ppm%0A";
    msg += "Fire IR: " + String(fireDetected  ? "YES" : "No") + "%0A";
    msg += "Flame: "   + String(flameDetected ? "YES" : "No") + "%0A";
    msg += "Status: "  + robotStatus;
    sendTelegram(msg);
    alertFireSent  = true;
    alertClearSent = false;
  }

  if (!danger && !alertClearSent) {
    sendTelegram("%E2%9C%85 All Clear - No fire detected. Robot returning to Standby.");
    alertClearSent = true;
    alertFireSent  = false;
  }
}

// -------------------------------------------------------
// UART parser (uncomment to enable)
// -------------------------------------------------------
// void readUART() {
//   if (Serial2.available()) {
//     String line = Serial2.readStringUntil('\n');
//     line.trim();
//     if (line.length() == 0) return;
//     int i0 = line.indexOf(',');
//     int i1 = line.indexOf(',', i0+1);
//     int i2 = line.indexOf(',', i1+1);
//     int i3 = line.indexOf(',', i2+1);
//     int i4 = line.indexOf(',', i3+1);
//     int i5 = line.indexOf(',', i4+1);
//     int i6 = line.indexOf(',', i5+1);
//     if (i0<0||i1<0||i2<0||i3<0||i4<0||i5<0||i6<0) return;
//     temperature   = line.substring(0,    i0).toFloat();
//     humidity      = line.substring(i0+1, i1).toFloat();
//     fireDetected  = line.substring(i1+1, i2).toInt();
//     flameDetected = line.substring(i2+1, i3).toInt();
//     gasLevel      = line.substring(i3+1, i4).toInt();
//     motorRunning  = line.substring(i4+1, i5).toInt();
//     pumpActive    = line.substring(i5+1, i6).toInt();
//     robotStatus   = line.substring(i6+1);
//   }
// }

// -------------------------------------------------------
// Dashboard HTML — broken into F() chunks to stay in flash
// not heap, preventing OOM crashes on large HTML
// -------------------------------------------------------
void handleRoot() {
  Serial.printf("[HTTP] Free heap before page build: %d\n", ESP.getFreeHeap());

  String ip      = WiFi.localIP().toString();
  unsigned long secs = millis() / 1000;
  bool danger    = fireDetected || flameDetected;

  // Derived display strings
  String tempVal    = String(temperature, 1);
  String humVal     = String(humidity, 1);
  String gasVal     = String(gasLevel);
  String fireVal    = fireDetected  ? "FIRE"    : "Clear";
  String flameVal   = flameDetected ? "FLAME"   : "Clear";
  String motorVal   = motorRunning  ? "Active"  : "Idle";
  String pumpVal    = pumpActive    ? "Spraying": "Off";

  String fireClass  = fireDetected  ? "alert"  : "active";
  String flameClass = flameDetected ? "alert"  : "active";
  String gasClass   = gasLevel > 200 ? "alert" : gasLevel > 150 ? "warn" : "";
  String tempClass  = temperature > 45 ? "warn" : "";

  String robotBadge = (robotStatus == "Fighting Fire") ? "red" : "green";
  String pumpBadge  = pumpActive ? "red" : "muted";
  String statusDot  = (robotStatus == "Fighting Fire") ? "red" : "green";

  String camBadge  = cameraOK ? "green" : "red";
  String camStatus = cameraOK ? "Streaming" : "Offline";
  String camDot    = cameraOK ? "green" : "red";
  String camRec    = cameraOK ? "<span class='rec-badge'>&#9679; REC</span>" : "";

  String streamURL = "http://" + ip + "/stream";
  String camFeedHTML;
  if (cameraOK) {
    camFeedHTML  = "<img src='" + streamURL + "' alt='stream' "
                   "onerror=\"this.style.display='none';"
                   "document.getElementById('co').style.display='flex';\">";
    camFeedHTML += "<div class='cam-offline' id='co' style='display:none;'>"
                   "<div class='cam-offline-icon'>&#128247;</div>STREAM UNAVAILABLE</div>";
  } else {
    camFeedHTML  = "<div class='cam-offline'>"
                   "<div class='cam-offline-icon'>&#128247;</div>CAMERA OFFLINE</div>";
  }

  String uptimeStr = String(secs/3600) + "h " + String((secs%3600)/60) + "m " + String(secs%60) + "s";

  // Build page in chunks using F() for static strings
  String page;
  page.reserve(8000);

  page += F("<!DOCTYPE html><html lang='en'><head>"
            "<meta charset='UTF-8'>"
            "<meta name='viewport' content='width=device-width,initial-scale=1'>"
            "<title>FireBot</title>"
            "<link href='https://fonts.googleapis.com/css2?family=Share+Tech+Mono&family=Barlow:wght@400;600;700&display=swap' rel='stylesheet'>"
            "<style>"
            ":root{--bg:#080c10;--surface:#0d1117;--border:#1c2535;--accent:#e83a2f;"
            "--amber:#f59e0b;--green:#10b981;--blue:#3b82f6;--muted:#4b5563;"
            "--text:#e2e8f0;--subtext:#64748b;"
            "--mono:'Share Tech Mono',monospace;--sans:'Barlow',sans-serif;}"
            "*,*::before,*::after{box-sizing:border-box;margin:0;padding:0;}"
            "body{font-family:var(--sans);background:var(--bg);color:var(--text);min-height:100vh;overflow-x:hidden;}"
            "body::before{content:'';position:fixed;inset:0;"
            "background:repeating-linear-gradient(0deg,transparent,transparent 2px,rgba(0,0,0,.07) 2px,rgba(0,0,0,.07) 4px);"
            "pointer-events:none;z-index:9999;}"
            ".topbar{display:flex;align-items:center;justify-content:space-between;"
            "padding:14px 28px;background:var(--surface);border-bottom:1px solid var(--border);"
            "position:sticky;top:0;z-index:100;}"
            ".topbar-left{display:flex;align-items:center;gap:12px;}"
            ".logo-icon{width:36px;height:36px;background:var(--accent);border-radius:8px;"
            "display:flex;align-items:center;justify-content:center;font-size:18px;"
            "box-shadow:0 0 16px rgba(232,58,47,.5);}"
            ".logo-text{font-family:var(--mono);font-size:15px;letter-spacing:2px;color:var(--text);}"
            ".logo-sub{font-size:10px;color:var(--subtext);letter-spacing:1px;text-transform:uppercase;margin-top:1px;}"
            ".topbar-right{display:flex;align-items:center;gap:20px;}"
            ".status-pill{display:flex;align-items:center;gap:6px;font-family:var(--mono);"
            "font-size:11px;color:var(--subtext);letter-spacing:1px;text-transform:uppercase;}"
            ".pulse-dot{width:8px;height:8px;border-radius:50%;background:var(--green);"
            "animation:pulse 2s infinite;}"
            ".pulse-dot.red{background:var(--accent);}"
            ".pulse-dot.amber{background:var(--amber);}"
            "@keyframes pulse{0%{box-shadow:0 0 0 0 currentColor;}70%{box-shadow:0 0 0 6px transparent;}100%{box-shadow:0 0 0 0 transparent;}}"
            ".alert-banner{display:none;background:linear-gradient(90deg,#7f1d1d,#991b1b);"
            "border-bottom:2px solid var(--accent);padding:10px 28px;font-family:var(--mono);"
            "font-size:13px;letter-spacing:2px;color:#fca5a5;text-align:center;"
            "animation:flash 1s infinite alternate;}"
            ".alert-banner.active{display:block;}"
            "@keyframes flash{from{opacity:1;}to{opacity:.6;}}"
            ".main{display:grid;grid-template-columns:1fr 340px;grid-template-rows:auto auto;"
            "gap:16px;padding:20px 28px;max-width:1280px;margin:0 auto;}"
            "@media(max-width:900px){.main{grid-template-columns:1fr;}}"
            ".camera-panel{grid-row:1/3;background:var(--surface);border:1px solid var(--border);"
            "border-radius:12px;overflow:hidden;display:flex;flex-direction:column;}"
            ".panel-header{display:flex;align-items:center;justify-content:space-between;"
            "padding:12px 16px;border-bottom:1px solid var(--border);}"
            ".panel-title{font-family:var(--mono);font-size:11px;letter-spacing:2px;"
            "color:var(--subtext);text-transform:uppercase;display:flex;align-items:center;gap:8px;}"
            ".rec-badge{background:var(--accent);color:white;font-size:9px;font-family:var(--mono);"
            "letter-spacing:1px;padding:2px 6px;border-radius:3px;animation:flash 1s infinite alternate;}"
            ".camera-feed{flex:1;position:relative;background:#000;min-height:340px;}"
            ".camera-feed img{width:100%;height:100%;object-fit:cover;display:block;}"
            ".cam-overlay{position:absolute;inset:0;pointer-events:none;}"
            ".cam-overlay::before,.cam-overlay::after{content:'';position:absolute;"
            "width:20px;height:20px;border-color:rgba(232,58,47,.6);border-style:solid;}"
            ".cam-overlay::before{top:12px;left:12px;border-width:2px 0 0 2px;}"
            ".cam-overlay::after{bottom:12px;right:12px;border-width:0 2px 2px 0;}"
            ".cam-hud{position:absolute;bottom:10px;left:12px;font-family:var(--mono);"
            "font-size:10px;color:rgba(232,58,47,.7);letter-spacing:1px;line-height:1.8;}"
            ".cam-offline{position:absolute;inset:0;display:flex;flex-direction:column;"
            "align-items:center;justify-content:center;background:#050810;"
            "color:var(--muted);font-family:var(--mono);font-size:12px;letter-spacing:2px;gap:10px;}"
            ".cam-offline-icon{font-size:32px;opacity:.4;}"
            ".sensor-grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;}"
            ".sensor-card{background:var(--surface);border:1px solid var(--border);"
            "border-radius:10px;padding:14px;position:relative;overflow:hidden;transition:border-color .3s,background .3s;}"
            ".sensor-card::after{content:'';position:absolute;top:0;left:0;right:0;height:2px;"
            "background:var(--border);transition:background .3s;}"
            ".sensor-card.alert{border-color:rgba(232,58,47,.4);background:#130a09;}"
            ".sensor-card.alert::after{background:var(--accent);}"
            ".sensor-card.active{border-color:rgba(16,185,129,.3);}"
            ".sensor-card.active::after{background:var(--green);}"
            ".sensor-card.warn{border-color:rgba(245,158,11,.3);}"
            ".sensor-card.warn::after{background:var(--amber);}"
            ".sc-label{font-size:10px;font-family:var(--mono);color:var(--subtext);"
            "letter-spacing:1.5px;text-transform:uppercase;margin-bottom:10px;}"
            ".sc-value{font-family:var(--mono);font-size:28px;font-weight:700;color:var(--text);line-height:1;}"
            ".sc-unit{font-size:11px;color:var(--subtext);margin-top:4px;font-family:var(--mono);}"
            ".sc-icon{position:absolute;top:12px;right:14px;font-size:18px;opacity:.25;}"
            ".status-panel{background:var(--surface);border:1px solid var(--border);border-radius:10px;padding:16px;}"
            ".status-row{display:flex;align-items:center;justify-content:space-between;"
            "padding:10px 0;border-bottom:1px solid var(--border);font-size:13px;}"
            ".status-row:last-child{border-bottom:none;}"
            ".status-key{font-family:var(--mono);font-size:10px;color:var(--subtext);letter-spacing:1.5px;text-transform:uppercase;}"
            ".status-val{font-family:var(--mono);font-size:12px;color:var(--text);display:flex;align-items:center;gap:6px;}"
            ".badge{padding:2px 8px;border-radius:4px;font-size:10px;font-family:var(--mono);letter-spacing:1px;text-transform:uppercase;}"
            ".badge.green{background:rgba(16,185,129,.15);color:var(--green);border:1px solid rgba(16,185,129,.3);}"
            ".badge.red{background:rgba(232,58,47,.15);color:var(--accent);border:1px solid rgba(232,58,47,.3);animation:flash .8s infinite alternate;}"
            ".badge.amber{background:rgba(245,158,11,.15);color:var(--amber);border:1px solid rgba(245,158,11,.3);}"
            ".badge.muted{background:rgba(75,85,99,.2);color:var(--muted);border:1px solid rgba(75,85,99,.3);}"
            ".footer{text-align:center;padding:14px;font-family:var(--mono);font-size:10px;"
            "color:var(--muted);letter-spacing:1px;border-top:1px solid var(--border);margin-top:4px;}"
            "</style></head><body>");

  // Alert banner
  page += "<div class='alert-banner ";
  page += danger ? "active" : "";
  page += F("' id='ab'>&#9888; &nbsp; FIRE DETECTED &mdash; ROBOT ENGAGED &mdash; EXTINGUISHING IN PROGRESS &nbsp; &#9888;</div>");

  // Topbar
  page += F("<div class='topbar'><div class='topbar-left'>"
            "<div class='logo-icon'>&#128293;</div>"
            "<div><div class='logo-text'>FIREBOT</div>"
            "<div class='logo-sub'>Command Center v2.0</div></div></div>"
            "<div class='topbar-right'>"
            "<div class='status-pill'><div class='pulse-dot green'></div>WiFi</div>");
  page += "<div class='status-pill'><div class='pulse-dot "; page += camDot;
  page += F("'></div>Camera</div>");
  page += "<div class='status-pill'><div class='pulse-dot "; page += statusDot;
  page += "'></div>"; page += robotStatus; page += F("</div></div></div>");

  // Main grid
  page += F("<div class='main'>");

  // Camera panel
  page += F("<div class='camera-panel'>"
            "<div class='panel-header'>"
            "<div class='panel-title'>&#128247; Live Feed ");
  page += camRec;
  page += F("</div>"
            "<div style='font-family:var(--mono);font-size:10px;color:var(--subtext);'>"
            "VGA &middot; MJPEG &middot; ~25fps</div></div>"
            "<div class='camera-feed'>");
  page += camFeedHTML;
  page += F("<div class='cam-overlay'></div>"
            "<div class='cam-hud'>RES: 640&#215;480<br>SRC: ESP32-CAM<br>STREAM: /stream</div>"
            "</div></div>");

  // Sensor grid
  page += F("<div class='sensor-grid'>");

  // Temp
  page += "<div class='sensor-card "; page += tempClass;
  page += F("'><div class='sc-label'>Temperature</div>");
  page += "<div class='sc-value'>"; page += tempVal;
  page += F("</div><div class='sc-unit'>&#176;C</div><div class='sc-icon'>&#127777;</div></div>");

  // Humidity
  page += F("<div class='sensor-card'><div class='sc-label'>Humidity</div>");
  page += "<div class='sc-value'>"; page += humVal;
  page += F("</div><div class='sc-unit'>% RH</div><div class='sc-icon'>&#128167;</div></div>");

  // Gas
  page += "<div class='sensor-card "; page += gasClass;
  page += F("'><div class='sc-label'>Gas Level</div>");
  page += "<div class='sc-value'>"; page += gasVal;
  page += F("</div><div class='sc-unit'>ppm</div><div class='sc-icon'>&#9729;</div></div>");

  // Fire IR
  page += "<div class='sensor-card "; page += fireClass;
  page += F("'><div class='sc-label'>Fire IR</div>");
  page += "<div class='sc-value'>"; page += fireVal;
  page += F("</div><div class='sc-unit'>IR detection</div><div class='sc-icon'>&#128262;</div></div>");

  // Flame
  page += "<div class='sensor-card "; page += flameClass;
  page += F("'><div class='sc-label'>Flame</div>");
  page += "<div class='sc-value'>"; page += flameVal;
  page += F("</div><div class='sc-unit'>analog sensor</div><div class='sc-icon'>&#128293;</div></div>");

  // Motors
  page += "<div class='sensor-card "; page += (motorRunning ? "active" : "");
  page += F("'><div class='sc-label'>Motors</div>");
  page += "<div class='sc-value'>"; page += motorVal;
  page += F("</div><div class='sc-unit'>drive system</div><div class='sc-icon'>&#9881;</div></div>");

  page += F("</div>"); // end sensor-grid

  // Status panel
  page += F("<div class='status-panel'>"
            "<div class='panel-header' style='padding:0 0 12px 0;border-bottom:1px solid var(--border);margin-bottom:4px;'>"
            "<div class='panel-title'>System Status</div></div>");

  // Robot state
  page += F("<div class='status-row'><div class='status-key'>Robot State</div>"
            "<div class='status-val'><span class='badge ");
  page += robotBadge; page += "'>"; page += robotStatus;
  page += F("</span></div></div>");

  // Pump
  page += F("<div class='status-row'><div class='status-key'>Water Pump</div>"
            "<div class='status-val'><span class='badge ");
  page += pumpBadge; page += "'>"; page += pumpVal;
  page += F("</span></div></div>");

  // ESP32 online
  page += F("<div class='status-row'><div class='status-key'>ESP32-CAM</div>"
            "<div class='status-val'><span class='badge green'>Online</span></div></div>");

  // Camera feed
  page += F("<div class='status-row'><div class='status-key'>Camera Feed</div>"
            "<div class='status-val'><span class='badge ");
  page += camBadge; page += "'>"; page += camStatus;
  page += F("</span></div></div>");

  // Data source
  page += F("<div class='status-row'><div class='status-key'>Data Source</div>"
            "<div class='status-val'><span class='badge amber'>Simulated</span></div></div>");
  // UART switch: change "Simulated" → "UART Live" above

  // Telegram
  page += F("<div class='status-row'><div class='status-key'>Telegram</div>"
            "<div class='status-val'><span class='badge green'>Active</span></div></div>");

  // Uptime
  page += F("<div class='status-row' style='border-bottom:none;'><div class='status-key'>Uptime</div>"
            "<div class='status-val' id='ut' style='font-family:var(--mono);font-size:11px;'>");
  page += uptimeStr; page += F("</div></div></div>"); // end status-panel

  page += F("</div>"); // end main grid

  // Footer
  page += F("<div class='footer'>FIREBOT ESP32-CAM &middot; Simulated test values &mdash; UART pending &middot; Auto-refresh 3s</div>");

  // Uptime JS counter
  page += "<script>var b="; page += String(secs);
  page += F(";function f(s){var h=Math.floor(s/3600),m=Math.floor((s%3600)/60),sec=s%60;"
            "return [h,m,sec].map(v=>String(v).padStart(2,'0')).join(':');}"
            "setInterval(()=>{b++;var e=document.getElementById('ut');if(e)e.textContent=f(b);},1000);"
            "</script>");

  page += F("<meta http-equiv='refresh' content='3'></body></html>");

  Serial.printf("[HTTP] Page built: %d bytes, free heap: %d\n", page.length(), ESP.getFreeHeap());
  server.send(200, "text/html", page);
}

void handleNotFound() {
  server.send(404, "text/plain", "404 Not Found");
}

// -------------------------------------------------------
// Setup
// -------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("[MEM] Startup free heap: %d\n", ESP.getFreeHeap());

  initCamera();

  // Serial2.begin(UART_BAUD, SERIAL_8N1, UART_RX, UART_TX);  // UART: uncomment

  WiFi.begin(ssid, password);
  Serial.print("[WiFi] Connecting");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\n[WiFi] Connected!");
  Serial.print("[WiFi] IP: ");
  Serial.println(WiFi.localIP());

  server.on("/",       handleRoot);
  server.on("/stream", handleStream);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("[HTTP] Server started on port 80");
  Serial.println("[URL]  http://" + WiFi.localIP().toString() + "/");
  Serial.println("[URL]  http://" + WiFi.localIP().toString() + "/stream");

  sendTelegram("%F0%9F%9F%A2 FireBot online: http://" + WiFi.localIP().toString());
}

// -------------------------------------------------------
// Loop
// -------------------------------------------------------
void loop() {
  server.handleClient();

  // readUART();  // UART: uncomment

  // -------------------------------------------------------
  // SIMULATION BLOCK — DELETE when switching to UART
  // -------------------------------------------------------
  static unsigned long lastSim = 0;
  if (millis() - lastSim > 5000) {
    temperature   = 30.0 + random(0, 100) / 10.0;
    humidity      = 55.0 + random(0, 80)  / 10.0;
    gasLevel      = 100  + random(0, 200);
    fireDetected  = (gasLevel > 250);
    flameDetected = (gasLevel > 280);
    motorRunning  = fireDetected;
    pumpActive    = fireDetected;
    robotStatus   = fireDetected ? "Fighting Fire" : "Standby";
    lastSim       = millis();
  }
  // -------------------------------------------------------

  checkAndAlert();
}
