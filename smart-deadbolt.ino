#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const int SERVO_PIN = 13;
const int BUTTON_PIN = 14;
const int LED_PIN = 27;

const int UNLOCKED_ANGLE = 0;
const int LOCKED_ANGLE = 90;

Servo lockServo;
WebServer server(80);

bool isLocked = false;
int lastButtonState = HIGH;

void setLockState(bool lock) {
  isLocked = lock;
  if (isLocked) {
    lockServo.write(LOCKED_ANGLE);
    digitalWrite(LED_PIN, HIGH);
    Serial.println("Status: LOCKED");
  } else {
    lockServo.write(UNLOCKED_ANGLE);
    digitalWrite(LED_PIN, LOW);
    Serial.println("Status: UNLOCKED");
  }
}

void handleRoot() {
  String html = "<html><head><meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<style>body{font-family:sans-serif;text-align:center;margin-top:50px;}";
  html += "button{font-size:24px;padding:20px 40px;margin:10px;border-radius:10px;border:none;color:white;cursor:pointer;}";
  html += ".lock{background:#d9534f;} .unlock{background:#5cb85c;}</style></head><body>";
  html += "<h1>Smart Deadbolt</h1>";
  html += "<p>Current State: <strong>" + String(isLocked ? "LOCKED" : "UNLOCKED") + "</strong></p>";
  html += "<a href='/lock'><button class='lock'>LOCK</button></a><br>";
  html += "<a href='/unlock'><button class='unlock'>UNLOCK</button></a>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);

  lockServo.attach(SERVO_PIN);
  setLockState(false);

  Serial.print("Connecting to Wi-Fi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP Address: " + WiFi.localIP().toString());

  server.on("/", handleRoot);
  server.on("/lock", []() {
    setLockState(true);
    server.sendHeader("Location", "/");
    server.send(303);
  });
  server.on("/unlock", []() {
    setLockState(false);
    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.begin();
}

void loop() {
  server.handleClient();

  int currentButtonState = digitalRead(BUTTON_PIN);
  if (lastButtonState == HIGH && currentButtonState == LOW) {
    setLockState(!isLocked);
    delay(250);
  }
  lastButtonState = currentButtonState;
}
