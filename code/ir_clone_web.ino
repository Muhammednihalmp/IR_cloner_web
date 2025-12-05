/*******************************************************
 * ESP32 IR CLONER - WEB INTERFACE V7
 * Creator: Nihal MP
 * Features:
 * - Modern glassmorphism UI design
 * - 8 Memory Slots for more storage
 * - Real-time signal monitoring
 * - Smooth animations & effects
 * - Mobile responsive
 * 
 * HARDWARE:
 * IR Receiver: GPIO 27
 * IR LED: GPIO 4 (Anode via 100Ω resistor, Cathode to GND)
 * 
 * ACCESS: Connect to WiFi "IR_Cloner_NihalMP" 
 * Password: "nihalmp123"
 * Open browser: http://192.168.4.1
 ********************************************************/

#include <Arduino.h>
#include <IRremote.hpp>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Pin Definitions
#define IR_RECEIVE_PIN 27
#define IR_SEND_PIN 4

// Display Settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// WiFi AP Settings
const char* ssid = "IR_Cloner_NihalMP";
const char* password = "nihalmp123";

WebServer server(80);

// IR Signal Storage - 8 Slots
struct IRSignal {
  bool isEmpty = true;
  decode_type_t protocol;
  uint16_t address;
  uint16_t command;
  uint32_t rawData;
  uint8_t numberOfBits;
  String protocolName;
};

IRSignal slots[8];
String lastReceivedSignal = "Waiting for signal...";

// HTML Web Interface - Part 1
const char HTML_PART1[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>IR Cloner V7</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{font-family:Arial,sans-serif;background:linear-gradient(45deg,#0f0c29,#302b63,#24243e);background-size:400% 400%;animation:bg 15s ease infinite;min-height:100vh;color:#fff;padding:20px}
@keyframes bg{0%,100%{background-position:0 50%}50%{background-position:100% 50%}}
.container{max-width:1200px;margin:0 auto}
.header{text-align:center;margin-bottom:30px;padding:25px;background:rgba(255,255,255,0.1);backdrop-filter:blur(15px);border-radius:20px;border:2px solid rgba(255,255,255,0.2);box-shadow:0 8px 32px rgba(0,0,0,0.3)}
.header h1{font-size:2.5em;background:linear-gradient(45deg,#00f5ff,#ff00ff);-webkit-background-clip:text;-webkit-text-fill-color:transparent;margin-bottom:10px}
.version{color:#00f5ff;font-size:1.1em;letter-spacing:2px}
.creator{color:rgba(255,255,255,0.7);margin-top:8px}
.card{background:rgba(255,255,255,0.1);backdrop-filter:blur(15px);border-radius:18px;padding:25px;margin-bottom:25px;border:2px solid rgba(255,255,255,0.2);box-shadow:0 8px 32px rgba(0,0,0,0.3)}
.card:hover{transform:translateY(-5px);box-shadow:0 12px 40px rgba(0,245,255,0.3)}
.title{font-size:1.6em;color:#00f5ff;margin-bottom:18px;display:flex;align-items:center;gap:10px}
.title::before{content:'';width:4px;height:25px;background:#00f5ff;border-radius:5px}
.monitor{background:#0a0a0a;border:2px solid #00f5ff;border-radius:12px;padding:20px;font-family:monospace;color:#00ff00;font-size:15px;min-height:140px;box-shadow:inset 0 0 20px rgba(0,245,255,0.2)}
.stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(180px,1fr));gap:15px;margin-bottom:25px}
.stat{background:rgba(0,0,0,0.3);padding:18px;border-radius:12px;border:2px solid rgba(0,245,255,0.3);text-align:center}
.stat-val{font-size:2em;color:#00f5ff;font-weight:700}
.stat-lbl{color:rgba(255,255,255,0.7);margin-top:5px}
.slots{display:grid;grid-template-columns:repeat(auto-fill,minmax(260px,1fr));gap:18px;margin-top:20px}
.slot{background:linear-gradient(135deg,rgba(0,245,255,0.15),rgba(255,0,255,0.15));backdrop-filter:blur(12px);border:2px solid rgba(255,255,255,0.2);border-radius:15px;padding:20px;transition:all 0.3s}
.slot:hover{transform:translateY(-8px) scale(1.02);box-shadow:0 15px 40px rgba(0,245,255,0.4);border-color:#00f5ff}
.slot-hdr{display:flex;justify-content:space-between;align-items:center;margin-bottom:12px}
.slot-num{font-size:1.3em;font-weight:700;color:#00f5ff}
.badge{padding:4px 12px;border-radius:15px;font-size:0.75em;font-weight:600;letter-spacing:1px}
.empty{background:rgba(255,0,0,0.2);border:1px solid #ff0066;color:#ff0066}
.saved{background:rgba(0,255,0,0.2);border:1px solid #00ff00;color:#00ff00}
.info{background:rgba(0,0,0,0.3);padding:10px;border-radius:8px;margin:8px 0;font-size:0.85em;border-left:3px solid #00f5ff}
.info strong{color:#00f5ff}
.btns{display:flex;gap:8px;margin-top:12px}
.btn{flex:1;padding:12px;border:none;border-radius:10px;font-size:0.9em;font-weight:700;cursor:pointer;transition:all 0.3s;text-transform:uppercase}
.btn:active{transform:scale(0.95)}
.rec{background:linear-gradient(135deg,#ff0066,#ff6b00);color:#fff;box-shadow:0 4px 15px rgba(255,0,102,0.4)}
.rec:hover{transform:translateY(-2px);box-shadow:0 6px 20px rgba(255,0,102,0.6)}
.play{background:linear-gradient(135deg,#00ff88,#00d4ff);color:#000;box-shadow:0 4px 15px rgba(0,255,136,0.4)}
.play:hover{transform:translateY(-2px);box-shadow:0 6px 20px rgba(0,255,136,0.6)}
.play:disabled{background:#333;color:#666;cursor:not-allowed;box-shadow:none}
.clr{background:linear-gradient(135deg,#667eea,#764ba2);color:#fff;box-shadow:0 4px 15px rgba(102,126,234,0.4)}
.clr:hover{transform:translateY(-2px);box-shadow:0 6px 20px rgba(102,126,234,0.6)}
.refresh{background:linear-gradient(135deg,#f093fb,#f5576c);color:#fff;padding:14px;border:none;border-radius:10px;font-size:1em;font-weight:700;cursor:pointer;margin-top:15px;width:100%;box-shadow:0 4px 15px rgba(245,87,108,0.4)}
.refresh:hover{transform:translateY(-2px);box-shadow:0 6px 20px rgba(245,87,108,0.6)}
.notif{position:fixed;top:20px;right:20px;padding:18px 25px;border-radius:12px;backdrop-filter:blur(15px);border:2px solid;font-weight:600;box-shadow:0 8px 32px rgba(0,0,0,0.3);z-index:1000;display:none;animation:slide 0.5s}
@keyframes slide{from{transform:translateX(400px);opacity:0}to{transform:translateX(0);opacity:1}}
.success{background:rgba(0,255,136,0.2);border-color:#00ff88;color:#00ff88}
.error{background:rgba(255,0,102,0.2);border-color:#ff0066;color:#ff0066}
.info-n{background:rgba(0,212,255,0.2);border-color:#00d4ff;color:#00d4ff}
.footer{text-align:center;margin-top:40px;padding:18px;background:rgba(255,255,255,0.1);backdrop-filter:blur(10px);border-radius:12px}
@media (max-width:768px){.header h1{font-size:2em}.slots{grid-template-columns:1fr}.stats{grid-template-columns:1fr}}
</style>
</head>
<body>
<div class="container">
<div class="header">
<h1>⚡ IR CLONER ⚡</h1>
<div class="version">VERSION 7.0</div>
<div class="creator">Created by Nihal MP</div>
</div>
<div class="stats">
<div class="stat">
<div class="stat-val" id="saved">0</div>
<div class="stat-lbl">Saved Signals</div>
</div>
<div class="stat">
<div class="stat-val">8</div>
<div class="stat-lbl">Total Slots</div>
</div>
<div class="stat">
<div class="stat-val" id="empty">8</div>
<div class="stat-lbl">Empty Slots</div>
</div>
</div>
<div class="card">
<div class="title">📡 LIVE SIGNAL</div>
<div class="monitor" id="signal">Waiting for IR signal...</div>
<button class="refresh" onclick="refresh()">🔄 REFRESH</button>
</div>
<div class="card">
<div class="title">💾 MEMORY SLOTS</div>
<div class="slots" id="slots"></div>
</div>
<div class="footer">
<p style="font-size:1.1em;margin-bottom:8px">ESP32 IR CLONER V7</p>
<p>WiFi: IR_Cloner_NihalMP | IP: 192.168.4.1</p>
<p style="margin-top:8px;opacity:0.7">© 2024 Nihal MP</p>
</div>
</div>
<div id="notif" class="notif"></div>
<script>
function show(m,t){const n=document.getElementById('notif');n.textContent=m;n.className='notif '+t;n.style.display='block';setTimeout(()=>n.style.display='none',3000)}
function update(s){const sv=s.filter(x=>!x.isEmpty).length;document.getElementById('saved').textContent=sv;document.getElementById('empty').textContent=8-sv}
function refresh(){fetch('/getSignal').then(r=>r.json()).then(d=>document.getElementById('signal').innerHTML=d.signal).catch(()=>show('Failed to refresh','error'))}
function load(){fetch('/getSlots').then(r=>r.json()).then(d=>{update(d.slots);let h='';for(let i=0;i<8;i++){const s=d.slots[i];const st=s.isEmpty?'empty':'saved';const tx=s.isEmpty?'EMPTY':'SAVED';h+=`<div class="slot"><div class="slot-hdr"><div class="slot-num">SLOT ${i+1}</div><div class="badge ${st}">${tx}</div></div>${s.isEmpty?'<div class="info">No signal stored</div>':`<div class="info"><strong>Proto:</strong> ${s.protocol}</div><div class="info"><strong>Cmd:</strong> 0x${s.command}</div><div class="info"><strong>Addr:</strong> 0x${s.address}</div>`}<div class="btns"><button class="btn rec" onclick="rec(${i})">⏺ REC</button><button class="btn play" onclick="play(${i})" ${s.isEmpty?'disabled':''}>▶ PLAY</button><button class="btn clr" onclick="clr(${i})" ${s.isEmpty?'disabled':''}>🗑 CLR</button></div></div>`}document.getElementById('slots').innerHTML=h}).catch(()=>show('Failed to load','error'))}
function rec(s){show('🔴 Recording Slot '+(s+1)+'...','info-n');fetch('/record?slot='+s).then(r=>r.json()).then(d=>{if(d.success){show('✅ Saved to Slot '+(s+1),'success');load();refresh()}else show('❌ '+d.message,'error')}).catch(()=>show('❌ Failed','error'))}
function play(s){show('📡 Transmitting Slot '+(s+1)+'...','info-n');fetch('/play?slot='+s).then(r=>r.json()).then(d=>{if(d.success)show('✅ Sent from Slot '+(s+1),'success');else show('❌ '+d.message,'error')}).catch(()=>show('❌ Failed','error'))}
function clr(s){if(confirm('Clear Slot '+(s+1)+'?'))fetch('/clear?slot='+s).then(r=>r.json()).then(()=>{show('🗑 Slot '+(s+1)+' cleared','info-n');load()}).catch(()=>show('❌ Failed','error'))}
setInterval(refresh,2000);
setInterval(load,3000);
load();
refresh();
</script>
</body>
</html>
)rawliteral";

// OLED Functions
#define COLS 16
#define ROWS 8
uint8_t drops[COLS];
bool active[COLS];

void initRain() {
  for (int i = 0; i < COLS; i++) {
    drops[i] = random(0, ROWS);
    active[i] = false;
  }
}

void drawMatrixRain() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  for (int x = 0; x < COLS; x++) {
    int colX = x * 8;
    if (!active[x] && random(100) < 5) active[x] = true;
    if (active[x]) {
      char c = random(33, 126);
      display.setCursor(colX, drops[x] * 8);
      display.print(c);
      display.fillRect(colX, drops[x] * 8, 7, 8, SH110X_WHITE);
      display.setCursor(colX, drops[x] * 8);
      display.setTextColor(SH110X_BLACK);
      display.print(c);
      display.setTextColor(SH110X_WHITE);
      if (drops[x] > 0) {
        display.setCursor(colX, (drops[x] - 1) * 8);
        display.print(random(33, 126));
      }
      drops[x]++;
      if (drops[x] * 8 > SCREEN_HEIGHT) {
        drops[x] = 0;
        active[x] = false;
      }
    }
  }
  display.display();
}

void glitchText(const char* text, int x, int y, int delayMs) {
  String s = text;
  for (int i = 0; i < s.length(); i++) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(10, 20);
    for (int j = 0; j <= i; j++) display.print(s[j]);
    for (int j = i + 1; j < s.length(); j++) {
      if (random(2)) display.print(s[j]);
      else display.print((char)random(33, 126));
    }
    display.display();
    delay(delayMs);
  }
  delay(300);
}

void pulseIRIcon() {
  int centerX = 64, centerY = 32;
  for (int r = 5; r <= 25; r += 3) {
    display.clearDisplay();
    display.drawCircle(centerX, centerY, r, SH110X_WHITE);
    display.fillCircle(centerX, centerY, 4, SH110X_WHITE);
    display.display();
    delay(80);
  }
  for (int r = 25; r >= 5; r -= 3) {
    display.clearDisplay();
    display.drawCircle(centerX, centerY, r, SH110X_WHITE);
    display.fillCircle(centerX, centerY, 4, SH110X_WHITE);
    display.display();
    delay(60);
  }
}

void bootAnimation() {
  display.clearDisplay();
  display.display();
  randomSeed(millis());
  initRain();
  for (int i = 0; i < 60; i++) {
    drawMatrixRain();
    delay(70);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(35, 10);
  display.println("DECODING...");
  display.display();
  delay(800);
  glitchText("Nihal MP", 15, 25, 100);
  pulseIRIcon();
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(15, 10);
  display.println("IR CLONER V7");
  display.setCursor(25, 25);
  display.println("by Nihal MP");
  display.setCursor(5, 45);
  display.println("8 Memory Slots");
  display.display();
  delay(1500);
}

void updateOLED(String line1, String line2 = "", String line3 = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println(line1);
  if (line2.length()) {
    display.setCursor(0, 20);
    display.println(line2);
  }
  if (line3.length()) {
    display.setCursor(0, 40);
    display.println(line3);
  }
  display.display();
}

// Web Handlers
void handleRoot() {
  server.send(200, "text/html", HTML_PART1);
}

void handleGetSignal() {
  String json = "{\"signal\":\"" + lastReceivedSignal + "\"}";
  server.send(200, "application/json", json);
}

void handleGetSlots() {
  String json = "{\"slots\":[";
  for (int i = 0; i < 8; i++) {
    if (i > 0) json += ",";
    json += "{\"isEmpty\":" + String(slots[i].isEmpty ? "true" : "false");
    json += ",\"protocol\":\"" + slots[i].protocolName + "\"";
    json += ",\"command\":\"" + String(slots[i].command, HEX) + "\"";
    json += ",\"address\":\"" + String(slots[i].address, HEX) + "\"}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void handleRecord() {
  int slotNum = server.arg("slot").toInt();
  updateOLED("RECORDING V7", "Slot " + String(slotNum + 1), "Point remote...");
  unsigned long startTime = millis();
  bool captured = false;
  while (millis() - startTime < 10000) {
    if (IrReceiver.decode()) {
      slots[slotNum].protocol = IrReceiver.decodedIRData.protocol;
      slots[slotNum].address = IrReceiver.decodedIRData.address;
      slots[slotNum].command = IrReceiver.decodedIRData.command;
      slots[slotNum].rawData = IrReceiver.decodedIRData.decodedRawData;
      slots[slotNum].numberOfBits = IrReceiver.decodedIRData.numberOfBits;
      slots[slotNum].protocolName = String(IrReceiver.getProtocolString());
      slots[slotNum].isEmpty = false;
      lastReceivedSignal = "✅ CAPTURED!<br>Protocol: " + slots[slotNum].protocolName;
      lastReceivedSignal += "<br>Address: 0x" + String(slots[slotNum].address, HEX);
      lastReceivedSignal += "<br>Command: 0x" + String(slots[slotNum].command, HEX);
      updateOLED("SAVED!", "Slot " + String(slotNum + 1), slots[slotNum].protocolName);
      IrReceiver.resume();
      captured = true;
      break;
    }
    delay(10);
  }
  if (captured) {
    server.send(200, "application/json", "{\"success\":true}");
  } else {
    server.send(200, "application/json", "{\"success\":false,\"message\":\"Timeout\"}");
    updateOLED("TIMEOUT", "Try again", "");
  }
  delay(1000);
  updateOLED("IR CLONER V7", "192.168.4.1", "8 Slots Ready");
}

void handlePlay() {
  int slotNum = server.arg("slot").toInt();
  if (slots[slotNum].isEmpty) {
    server.send(200, "application/json", "{\"success\":false,\"message\":\"Slot empty\"}");
    return;
  }
  updateOLED("TRANSMIT V7", "Slot " + String(slotNum + 1), slots[slotNum].protocolName);
  IrReceiver.stop();
  delay(50);
  bool sent = false;
  int repeats = 1;
  switch (slots[slotNum].protocol) {
    case NEC:
      IrSender.sendNEC(slots[slotNum].address, slots[slotNum].command, repeats);
      sent = true;
      break;
    case NEC2:
      IrSender.sendNEC2(slots[slotNum].address, slots[slotNum].command, repeats);
      sent = true;
      break;
    case SAMSUNG:
      IrSender.sendSamsung(slots[slotNum].address, slots[slotNum].command, repeats);
      sent = true;
      break;
    case SONY:
      IrSender.sendSony(slots[slotNum].address, slots[slotNum].command, repeats, slots[slotNum].numberOfBits);
      sent = true;
      break;
    case RC5:
      IrSender.sendRC5(slots[slotNum].address, slots[slotNum].command, repeats);
      sent = true;
      break;
    case RC6:
      IrSender.sendRC6(slots[slotNum].address, slots[slotNum].command, repeats);
      sent = true;
      break;
    case LG:
      IrSender.sendLG(slots[slotNum].address, slots[slotNum].command, repeats);
      sent = true;
      break;
    case PANASONIC:
      IrSender.sendPanasonic(slots[slotNum].address, slots[slotNum].command, repeats);
      sent = true;
      break;
    case JVC:
      IrSender.sendJVC((uint8_t)slots[slotNum].address, (uint8_t)slots[slotNum].command, repeats);
      sent = true;
      break;
    default:
      if (slots[slotNum].command != 0 && slots[slotNum].command != 0xFFFF) {
        IrSender.sendNEC(slots[slotNum].address, slots[slotNum].command, repeats);
        sent = true;
      }
      break;
  }
  delay(100);
  IrReceiver.start();
  if (sent) {
    updateOLED("SENT!", "Slot " + String(slotNum + 1), "Success");
    server.send(200, "application/json", "{\"success\":true}");
  } else {
    updateOLED("ERROR", "Failed", "");
    server.send(200, "application/json", "{\"success\":false,\"message\":\"Failed\"}");
  }
  delay(1000);
  updateOLED("IR CLONER V7", "192.168.4.1", "8 Slots Ready");
}

void handleClear() {
  int slotNum = server.arg("slot").toInt();
  slots[slotNum].isEmpty = true;
  slots[slotNum].protocolName = "";
  server.send(200, "application/json", "{\"success\":true}");
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n================================");
  Serial.println("  IR CLONER V7 - Nihal MP");
  Serial.println("  8 Memory Slots");
  Serial.println("================================\n");
  Wire.begin(21, 22);
  if (!display.begin(OLED_ADDR, true)) {
    Serial.println("OLED failed!");
    while (1) delay(10);
  }
  bootAnimation();
  updateOLED("Starting WiFi", "Please wait...", "");
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("WiFi: ");
  Serial.println(ssid);
  Serial.print("Pass: ");
  Serial.println(password);
  Serial.print("IP: ");
  Serial.println(IP);
  updateOLED("WiFi Ready!", "192.168.4.1", "Connect now");
  delay(2000);
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
  IrSender.begin(IR_SEND_PIN, ENABLE_LED_FEEDBACK);
  server.on("/", handleRoot);
  server.on("/getSignal", handleGetSignal);
  server.on("/getSlots", handleGetSlots);
  server.on("/record", handleRecord);
  server.on("/play", handlePlay);
  server.on("/clear", handleClear);
  server.begin();
  Serial.println("Server started!");
  Serial.println("Open: http://192.168.4.1\n");
  updateOLED("IR CLONER V7", "192.168.4.1", "8 Slots Ready");
}

void loop() {
  server.handleClient();
  if (IrReceiver.decode()) {
    String proto = String(IrReceiver.getProtocolString());
    uint16_t addr = IrReceiver.decodedIRData.address;
    uint16_t cmd = IrReceiver.decodedIRData.command;
    lastReceivedSignal = "📡 LIVE<br>Proto: " + proto;
    lastReceivedSignal += "<br>Addr: 0x" + String(addr, HEX);
    lastReceivedSignal += "<br>Cmd: 0x" + String(cmd, HEX);
    Serial.println(proto + " | 0x" + String(addr, HEX) + " | 0x" + String(cmd, HEX));
    IrReceiver.resume();
  }
  delay(10);
}