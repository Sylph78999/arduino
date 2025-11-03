#include "HX711.h"
#include <ESP32Servo.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <esp_now.h>

const char* ssid = "animal_shelter";
const char* password = "";
String DEVICE_ID = "MODULE01";
const int weight_threshold = 1000;
int feed_amount = 0;

// Replace with your ESP32-CAM's MAC Address
uint8_t cameraAddress[] = {0xEC, 0xE3, 0x34, 0xB4, 0x70, 0x40};

// Load cell pins
const int LOADCELL1_DOUT = 26;
const int LOADCELL1_SCK  = 27;

const int LOADCELL2_DOUT = 25;
const int LOADCELL2_SCK  = 33;

// Servo pin
const int SERVO_PIN = 14;

// Button Pin
const int BUTTON_PIN = 32;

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

// ESP-NOW callback
void onSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.print("Camera trigger status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Failed");
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n\nESP32 Dispenser Module Initializing...");
  Serial.println("======================================");

  // Connect to WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("Hostname: ");
  Serial.println(WiFi.getHostname());
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());
  Serial.print("WiFi Channel: ");
  Serial.println(WiFi.channel());

  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
  } else {
    Serial.println("ESP-NOW initialized successfully!");
    
    // Register send callback
    esp_now_register_send_cb(onSent);
    
    // Register peer (ESP32-CAM)
    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, cameraAddress, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;
    
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
      Serial.println("Failed to add ESP32-CAM peer");
    } else {
      Serial.println("ESP32-CAM peer added successfully!");
    }
  }

  // Initialize load cells
  scale1.begin(LOADCELL1_DOUT, LOADCELL1_SCK);
  scale2.begin(LOADCELL2_DOUT, LOADCELL2_SCK);

  // Initialize servo
  servo.attach(SERVO_PIN);
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  delay(2000);
  Serial.println("\nTaring scales...");
  scale1.tare();
  scale2.tare();

  scale1.set_scale(calibration_factor1);
  scale2.set_scale(calibration_factor2);

  delay(1000);

  // Get initial weight
  initialWeight = getAverageWeight();
  //stopWeight = initialWeight - targetDrop;

  Serial.print("Initial Weight: ");
  Serial.print(initialWeight);
  Serial.println(" g");
  Serial.print("Target Weight: ");
  Serial.print(stopWeight);
  Serial.println(" g");
  
  Serial.println("\n======================================");
  Serial.println("System ready! Waiting for schedule...");
  Serial.println("======================================\n");
  
  delay(1000);
}

void loop() {
  float currentWeight = 1003; // temp weight
  // float currentWeight = getAverageWeight();
  checkLowWeightAlert(currentWeight);
  delay(500);

  if (digitalRead(BUTTON_PIN) == LOW) {
    manual_dispense();
  }
  delay(500);

  if (check_sched(feed_amount)) {
    Serial.println("\n>>> DISPENSE TRIGGERED! <<<");
    
    // Send trigger to ESP32-CAM BEFORE dispensing
    sendCameraTrigger();
    delay(500); // Small delay to ensure camera receives trigger
    
    // Dispense food
    dispense(feed_amount);
    
    // Update weight after dispensing
    weight_update();
    
    Serial.println(">>> Dispense cycle complete <<<\n");
  }
  delay(1000);
}

void sendCameraTrigger() {
  Serial.println("Sending trigger to ESP32-CAM...");
  uint8_t trigger = 1;
  esp_err_t result = esp_now_send(cameraAddress, &trigger, sizeof(trigger));
  
  if (result == ESP_OK) {
    Serial.println("✓ Camera trigger sent!");
  } else {
    Serial.println("✗ Camera trigger send failed");
  }
}

bool check_sched(int &amount) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected!");
    return false;
  }

  HTTPClient http;
  String url = "http://raspberrypi.local:8080/check_sched?device_id=" + DEVICE_ID;
  http.begin(url);
  int code = http.GET();

  if (code == 200) {
    String payload = http.getString();
    Serial.print("Server response: ");
    Serial.println(payload);

    http.end();

    // Parse values from JSON
    bool dispense = payload.indexOf("\"dispense\":true") != -1;

    int startIndex = payload.indexOf("\"amount\":") + 9;
    int endIndex = payload.indexOf("}", startIndex);
    amount = payload.substring(startIndex, endIndex).toInt();

    return dispense;
  } else {
    Serial.print("Failed to check schedule. HTTP code: ");
    Serial.println(code);
    http.end();
    amount = 0;
    return false;
  }
}

void weight_update() {
  Serial.println("Updating weight on server...");

  float weight = random(0, 10000) / 10000.0; 
  // float weight = getAverageWeight(); // Use actual weight
  Serial.print("Current weight: ");
  Serial.print(weight);
  Serial.println(" g");

  HTTPClient http;
  http.begin("http://raspberrypi.local:8080/weight_update");
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String payload = "device_id=" + DEVICE_ID + "&weight=" + String(weight);

  int httpResponseCode = http.POST(payload);
  
  Serial.print("Weight update response: ");
  Serial.println(httpResponseCode);
  
  if (httpResponseCode == 200) {
    Serial.println("✓ Weight updated successfully!");
  } else {
    Serial.println("✗ Weight update failed");
  }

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

void dispense(int feed_amount) {
  Serial.println("Starting dispense...");
  //float currentWeight = getAverageWeight();
  float currentWeight = 1000;

  stopWeight = currentWeight - feed_amount;

  Serial.print("Start weight: ");
  Serial.print(currentWeight);
  Serial.println(" g");

  // Dispensing logic
  while(stopWeight < currentWeight) {
    servo.write(90); // Rotate servo
    delay(50);
    // currentWeight = getAverageWeight();
    currentWeight = currentWeight - 10;
  }
  
  servo.write(0); // Stop servo
  
  Serial.print("Dispense complete! Final weight: ");
  Serial.print(currentWeight);
  Serial.println(" g");
  Serial.print("Dispensed amount: ");
  Serial.print(initialWeight - currentWeight);
  Serial.println(" g");
}

void manual_dispense() {

  while (digitalRead(BUTTON_PIN) == LOW) {
    servo.write(90); // rotate servo
    delay(10);
  }

  Serial.println("Button released — stop servo");
  servo.write(0); // stop servo
}

float getAverageWeight() {
  float w1 = scale1.get_units(5);
  float w2 = scale2.get_units(5);
  return (w1 + w2) / 2.0;
}