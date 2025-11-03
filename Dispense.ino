#include "HX711.h"
#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>

const char* ssid = "animal_shelter";
const char* password = "";
String DEVICE_ID = "MODULE01";
const int weight_threshold = 0;

// Load cell pins
const int LOADCELL1_DOUT = 26;
const int LOADCELL1_SCK  = 27;

const int LOADCELL2_DOUT = 25;
const int LOADCELL2_SCK  = 33;

// Servo pin
const int SERVO_PIN = 14;

// Button Pin
const int BUTTON_PIN = 34;

// Buzzer Pin
const int BUZZER_PIN = 15;

// HX711 objects
HX711 scale1;
HX711 scale2;

// Servo
Servo servo;

// Calibration factors
float calibration_factor1 = -218.784;
float calibration_factor2 = -218.784;

// rotation and stop weight target
float initialWeight = 0;
float targetDrop = 500.0;  // grams
float stopWeight = 0;

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.println(WiFi.getHostname());
  Serial.println(WiFi.localIP());

  scale1.begin(LOADCELL1_DOUT, LOADCELL1_SCK);
  scale2.begin(LOADCELL2_DOUT, LOADCELL2_SCK);

  servo.attach(SERVO_PIN);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  delay(2000);
  Serial.println("Taring scales...");
  scale1.tare();
  scale2.tare();

  scale1.set_scale(calibration_factor1);
  scale2.set_scale(calibration_factor2);

  delay(1000);

  // Get initial weight
  initialWeight = getAverageWeight();
  stopWeight = initialWeight - targetDrop;

  Serial.print("Initial Weight: ");
  Serial.println(initialWeight);
  Serial.print("Target Weight: ");
  Serial.println(stopWeight);
  
  delay(1000);
}

void loop() {

  float currentWeight = getAverageWeight();
  checkLowWeightAlert(currentWeight);
  delay(100);

  manual_dispense();
  delay(100);

  if (check_sched()) {
    Serial.println("Dispense triggered!");
    weight_update();
  }
  delay(1000);
}

bool check_sched() {
  if (WiFi.status() != WL_CONNECTED) return false;

  HTTPClient http;
  String url = "http://raspberrypi.local:8080/check_sched?device_id=" + DEVICE_ID;
  http.begin(url);
  int code = http.GET();

  if (code == 200) {
    String payload = http.getString();
    Serial.println(payload);
    http.end();
    return payload.indexOf("\"dispense\":true") != -1;
  } else {
    Serial.println("Failed to check dispense");
    http.end();
    return false;
  }
}

void weight_update() {
  Serial.println(">>> weight_update() called <<<");

  float weight = random(0, 10000) / 10000.0; 
  Serial.println(weight);

  HTTPClient http;
  http.begin("http://raspberrypi.local:8080/weight_update");
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String payload = "device_id=" + DEVICE_ID + "&weight=" + String(weight);

  int httpResponseCode = http.POST(payload);
  
  Serial.print("Response code: ");
  Serial.println(httpResponseCode);
  Serial.println(http.getString());

  http.end();
}

void checkLowWeightAlert(float weight) {
  if (weight < weight_threshold) {
    Serial.println("⚠️ WARNING: Feed is below 1kg!");
    
    // Beep pattern (active buzzer)
    digitalWrite(BUZZER_PIN, HIGH);
    delay(200);
    digitalWrite(BUZZER_PIN, LOW);
    delay(200);

  } else {
    // Ensure buzzer OFF
    digitalWrite(BUZZER_PIN, LOW);
  }
}

void dispense() {
  float currentWeight = getAverageWeight();

  Serial.print("Weight: ");
  Serial.println(currentWeight);

  // dispensing logic
  while(stopWeight < currentWeight) {
    servo.write(90);
    currentWeight = getAverageWeight();
    delay(50);
  }
}

void manual_dispense() {
  // Button active LOW (pressed = 0)
  if (digitalRead(BUTTON_PIN) == LOW) {
    Serial.println("Manual button held — dispensing...");
    
    servo.write(90); // rotate servo

    // Stay here until button released
    while (digitalRead(BUTTON_PIN) == LOW) {
      delay(10);
    }

    Serial.println("Button released — stop servo");
    servo.write(0); // stop servo
  }
}


float getAverageWeight() {
  float w1 = scale1.get_units(5);
  float w2 = scale2.get_units(5);
  return (w1 + w2) / 2.0;
}
