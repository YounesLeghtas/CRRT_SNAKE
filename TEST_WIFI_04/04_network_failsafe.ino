

//PBEL MADIRO RUN L HAD LCODE CHOFO WACH 3NDKOM HAD LES BIBLOTHEQUE HOMA LWLIN
// BIBLIO 1 : "WebSockets" by Markus Sattler, BIBLIO 2 : "ArduinoJson" by Benoit Blanchon (v7)



//HAD TEST KANDIRHO BACH N3RDO WACH L WIFI CONNECTION RAH MZYANAN , O WACH LES DONNES KASTBLHOM ESP32 3ADE BLA 7TA MOCHKIL
//HADE NDIRO UPLAOD L CODE GHADE ESP32 DIR LWIFI DIALHA , O 7NA KANDKHLO LIH O APRES KAN7LO HADE FL BROWSER http://192.168.4.1
//SAFE KATL3 LIK INTERFACE LI FIHA WA7D JOYSTICK LI KAYSIFT DATA L ESP32 
//HADA GHIR TEST DIAL WIFI ALORS JOYSTICK MAKAYT7KMOCH FL LES SERVO 7IT ASLAN GHADE NDIRO GHIR ESP32 BO7DHA BLA PCA BLA SERVO


#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
#include "web_page.h"

#define AP_SSID              "CRRT-SNAKE" //SMYA DIAL WIFI
#define AP_PASS              "snake1234"     //CODE DIAL WIFI DIAL ESP32
#define HEARTBEAT_TIMEOUT_MS 2000  //HADE 2s DRAHA BACH ILA ESP32 MAWSLHA 7TA DONNE FOR 2 SECOND KATFI L LED O KATKEB FAILSAFE FL SERIAL MONITO WLKN LWIFI KATB9A CHA3L // T9DR TBDLAH DIR 3s...
#define LED_PIN              2              // HADE LED ZR9A(BLEU) LI KATKON FL ESP32 O N9DRO NCONTROLIHA //ON = ESP32 RECEIVE DATA or OFF=ESP32 DO NOT RECEIVE DATA

WebServer http(80);
WebSocketsServer ws(81); //protocol port howa nfso li khdmt bih fl application final

unsigned long lastMsg = 0, lastState = 0, lastPrint = 0;
bool linkAlive = false, failsafe = false, running = false; //running=1 c-a-d receive o ila kant running=0 c-a-d do not receive
float joyX = 0, joyY = 0; //hadok les valeur dial joystick f wa7d le plan (X,Y)
int clients = 0;

void sendState() {
  JsonDocument d;
  d["t"] = "state";
  d["run"] = running;
  d["link"] = linkAlive;
  d["failsafe"] = failsafe;
  d["dir"] = joyY > 0.1 ? 1 : joyY < -0.1 ? -1 : 0;
  d["amp"] = 0;
  d["f"] = joyY;
  d["g"] = joyX * 20;
  JsonArray j = d["j"].to<JsonArray>();
  for (int i = 0; i < 10; i++) j.add(0);
  String out; serializeJson(d, out);
  ws.broadcastTXT(out);
}

void sendHello(uint8_t num) {
  JsonDocument d;
  d["t"] = "hello"; d["n"] = 10; d["fw"] = "test4";
  d["amp"] = 40; d["waves"] = 1.0; d["fmax"] = 1.2; d["turnmax"] = 20;
  JsonArray tr = d["trim"].to<JsonArray>();
  for (int i = 0; i < 10; i++) tr.add(0);
  String out; serializeJson(d, out);
  ws.sendTXT(num, out);
}

void onWs(uint8_t num, WStype_t type, uint8_t* payload, size_t len) {
  if (type == WStype_CONNECTED) {
    clients++;
    Serial.printf("[ws] client %u connected (%d total)\n", num, clients);
    sendHello(num);
  } else if (type == WStype_DISCONNECTED) {
    clients = max(0, clients - 1);
    Serial.printf("[ws] client %u disconnected\n", num);
  } else if (type == WStype_TEXT) {
    lastMsg = millis();
    if (!linkAlive) { linkAlive = true; failsafe = false; Serial.println("[link] alive"); }

    JsonDocument d;
    if (deserializeJson(d, payload, len)) { Serial.println("[ws] bad JSON"); return; }
    const char* t = d["t"] | "";
    if (!strcmp(t, "joy")) { joyX = d["x"] | 0.0f; joyY = d["y"] | 0.0f; }
    else if (!strcmp(t, "run"))   { running = d["on"] | false; Serial.printf("[cmd] run %d\n", running); }
    else if (!strcmp(t, "estop")) { running = false; Serial.println("[cmd] EMERGENCY STOP"); }
    else { Serial.print("[cmd] "); serializeJson(d, Serial); Serial.println(); }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.println();
  Serial.print("WiFi: "); Serial.print(AP_SSID);
  Serial.print("  open http://"); Serial.println(WiFi.softAPIP());

  http.on("/", []() { http.send_P(200, "text/html", WEB_PAGE); });
  http.begin();
  ws.begin();
  ws.onEvent(onWs);
}

void loop() {
  http.handleClient();
  ws.loop();

  unsigned long now = millis();

  if (linkAlive && now - lastMsg > HEARTBEAT_TIMEOUT_MS) {
    linkAlive = false;
    failsafe = true;
    running = false;
    joyX = joyY = 0;
    Serial.println("[link] FAILSAFE: no message for 2 s -> snake would stop and straighten"); //HAD L MESSAGE KAYTKEB ILA ESP32 MADARCH RECEIVE L7TA CHI DONNES FOR 2 SECOND
  }
  digitalWrite(LED_PIN, linkAlive ? HIGH : LOW);

  if (now - lastState >= 100) { lastState = now; if (clients) sendState(); }

  if (linkAlive && now - lastPrint >= 250) {
    lastPrint = now;
    Serial.printf("joy x=%5.2f y=%5.2f  run=%d\n", joyX, joyY, running); //HNA KATKRB LES VALEURS DIAL HADOK LES DONNES LI ST9BLAAT
  }
}
