// Revisi 04 - Web Manual + Start Aman + Jalan Lurus (PWM)
// 28/09/2025

#include <Servo.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#define TRIG_PIN 13  // D7
#define ECHO_PIN 12  // D6

#define IN1 14  // D5
#define IN2 2   // D4
#define IN3 4   // D2
#define IN4 5   // D1

#define ENA 0   // D3 (Enable Motor Kiri)
#define ENB 3   // RX (Enable Motor Kanan)

#define SERVO_PIN 15   // D8
#define RELAY_PIN 16   // D0

const char* ssid = "ROBOT-PENGEPEL";
const char* password = "12345678";

ESP8266WebServer server(80);
Servo servo;

bool relayState = false;
bool autoMode = false;  // Mulai dalam keadaan aman (otomatis OFF)
unsigned long previousRelayMillis = 0;

// ================== KECEPATAN MOTOR ==================
int speedLeft = 850;   // kiri Sesuaikan agar robot jalan lurus (0-1023)
int speedRight = 800;  // kanan Sesuaikan agar robot jalan lurus (0-1023)

// ================== SETUP ==================
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  stopMotors();

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH); // Pompa mati (aktif LOW)

  servo.attach(SERVO_PIN);
  servo.write(90); delay(500);

  WiFi.softAP(ssid, password);
  Serial.println("AP Ready. IP: ");
  Serial.println(WiFi.softAPIP());

  // Web Route
  server.on("/", handleRoot);
  server.on("/pump_on", []() {
    digitalWrite(RELAY_PIN, LOW); relayState = true;
    server.send(200, "text/html", "Pompa ON");
  });
  server.on("/pump_off", []() {
    digitalWrite(RELAY_PIN, HIGH); relayState = false;
    server.send(200, "text/html", "Pompa OFF");
  });
  server.on("/auto_on", []() {
    autoMode = true;
    server.send(200, "text/html", "Auto Mode ON");
  });
  server.on("/auto_off", []() {
    autoMode = false;
    stopMotors();
    server.send(200, "text/html", "Auto Mode OFF");
  });
  server.on("/forward", []() {
    if (!autoMode) forward();
    server.send(200, "text/html", "Maju");
  });
  server.on("/backward", []() {
    if (!autoMode) backward();
    server.send(200, "text/html", "Mundur");
  });
  server.on("/left", []() {
    if (!autoMode) turnLeft();
    server.send(200, "text/html", "Kiri");
  });
  server.on("/right", []() {
    if (!autoMode) turnRight();
    server.send(200, "text/html", "Kanan");
  });
  server.on("/stop", []() {
    stopMotors();
    server.send(200, "text/html", "STOP");
  });

  server.begin();
}

// ================== LOOP ==================
void loop() {
  server.handleClient();

  if (autoMode) {
    handleRelay();
    int distance = readDistance();
    Serial.print("Distance: "); Serial.println(distance);

    if (distance < 20 && distance > 0) {
      stopMotors(); delay(300);
      backward(); delay(400);
      int dir = scanDirection();
      if (dir == 1) turnRight();
      else turnLeft();
      delay(400);
    } else {
      forward();
    }

    delay(100);
  }
}

// ================== FUNGSI ==================
int readDistance() {
  digitalWrite(TRIG_PIN, LOW); delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long dur = pulseIn(ECHO_PIN, HIGH, 30000);
  return dur * 0.034 / 2;
}

int scanDirection() {
  int leftDist, rightDist;
  servo.write(150); delay(500);
  leftDist = readDistance();
  servo.write(30); delay(500);
  rightDist = readDistance();
  servo.write(90); delay(300);
  servo.detach();
  return (rightDist > leftDist) ? 1 : 0;
}

// ================== GERAK MOTOR ==================
void forward() {
  analogWrite(ENA, speedLeft);
  analogWrite(ENB, speedRight);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  servo.attach(SERVO_PIN);
}

void backward() {
  analogWrite(ENA, speedLeft);
  analogWrite(ENB, speedRight);
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
  servo.attach(SERVO_PIN);
}

void turnLeft() {
  analogWrite(ENA, speedLeft);
  analogWrite(ENB, speedRight);
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void turnRight() {
  analogWrite(ENA, speedLeft);
  analogWrite(ENB, speedRight);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

void handleRelay() {
  unsigned long current = millis();
  if (!relayState && current - previousRelayMillis >= 60000) {
    digitalWrite(RELAY_PIN, LOW); relayState = true;
    previousRelayMillis = current;
  } else if (relayState && current - previousRelayMillis >= 5000) {
    digitalWrite(RELAY_PIN, HIGH); relayState = false;
    previousRelayMillis = current;
  }
}

// ================== WEB UI ==================
void handleRoot() {
  server.send(200, "text/html",
    "<html><head><meta name='viewport' content='width=device-width, initial-scale=1.0'>"
    "<style>"
    "body { font-family: sans-serif; text-align: center; background-color: #eaeaea; }"
    ".btn { font-size: 22px; padding: 15px 30px; margin: 10px; border: none; border-radius: 8px; color: white; }"
    ".green { background: #28a745; }"
    ".red { background: #dc3545; }"
    ".blue { background: #007bff; }"
    ".gray { background: #6c757d; }"
    "</style></head><body>"

    "<h2>Kontrol Robot Pengepel</h2>"
    "<button class='btn blue' onclick=\"fetch('/forward')\">MAJU</button><br>"
    "<button class='btn blue' onclick=\"fetch('/left')\">KIRI</button>"
    "<button class='btn gray' onclick=\"fetch('/stop')\">STOP</button>"
    "<button class='btn blue' onclick=\"fetch('/right')\">KANAN</button><br>"
    "<button class='btn blue' onclick=\"fetch('/backward')\">MUNDUR</button><br><br>"

    "<h3>Pompa Air</h3>"
    "<button class='btn green' onclick=\"fetch('/pump_on')\">Pompa ON</button>"
    "<button class='btn red' onclick=\"fetch('/pump_off')\">Pompa OFF</button><br><br>"

    "<h3>Mode Otomatis</h3>"
    "<button class='btn green' onclick=\"fetch('/auto_on')\">Otomatis ON</button>"
    "<button class='btn red' onclick=\"fetch('/auto_off')\">Otomatis OFF</button>"

    "</body></html>");
}