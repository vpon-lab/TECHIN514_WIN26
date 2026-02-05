#define ENABLE_USER_AUTH
#define ENABLE_DATABASE

#include <esp_sleep.h>
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <FirebaseClient.h>

// ---------------- WiFi + Pins ----------------
const char* ssid     = "UW MPSK";
const char* password = "";
const int trigPin = 2;
const int echoPin = 3;

// ---------------- Timing ----------------
const unsigned long MODE_DURATION = 60000;   // 1 minute
const unsigned long IDLE_TIME_MS  = 6260;    // 6.26 seconds (light sleep)

// ---------------- Mode ----------------
enum Mode { FIREBASE };
Mode currentMode = FIREBASE;
unsigned long modeStartTime = 0;

// ---------------- Firebase Setup (UNCHANGED STYLE) ----------------
void processData(AsyncResult &aResult);

UserAuth user_auth(
  "",
  "vpon@uw.edu",
  ""
);

FirebaseApp app;
WiFiClientSecure ssl_client1;
using AsyncClient = AsyncClientClass;
AsyncClient async_client1(ssl_client1);
RealtimeDatabase Database;

// ---------------- Function Prototypes ----------------
float readUltrasonic();
void connectWiFi();
void sendToFirebase(float distance);

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  connectWiFi();

  ssl_client1.setInsecure();
  ssl_client1.setHandshakeTimeout(5);

  initializeApp(async_client1, app, getAuth(user_auth), processData, "🔐 authTask");
  app.getApp<RealtimeDatabase>(Database);
  Database.url("");

  modeStartTime = millis();
  Serial.println("Firebase mode started");
}

// ---------------- LOOP ----------------
void loop() {
  app.loop();

  unsigned long now = millis();

  // Restart 1-minute window (for profiling clarity)
  if (now - modeStartTime >= MODE_DURATION) {
    Serial.println("1-minute Firebase window complete\n");
    modeStartTime = millis();
  }

  // ---- Take ONE reliable measurement ----
  float distance = readUltrasonic();

  if (distance > 0) {
    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.println(" cm");

    sendToFirebase(distance);
  } else {
    Serial.println("No echo detected");
  }

  // ---- Light sleep (IDLE) ----
  Serial.println("Light sleep (idle)\n");
  esp_sleep_enable_timer_wakeup(IDLE_TIME_MS * 1000ULL);
  Serial.flush();
  esp_light_sleep_start();
}

// ---------------- FUNCTIONS ----------------
float readUltrasonic() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(5);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Longer timeout = more reliable reading
  unsigned long duration = pulseIn(echoPin, HIGH, 60000);
  if (duration == 0) return -1;

  return (duration * 0.0343) / 2.0;
}

void connectWiFi() {
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
}

void sendToFirebase(float distance) {
  Database.set<float>(
    async_client1,
    "/sensor/distance",
    distance
  );
  Serial.println("Sent to Firebase");
}

// ---------------- Firebase Callback (REQUIRED) ----------------
void processData(AsyncResult &aResult) {
  if (!aResult.isResult()) return;
}
