#include <esp_now.h>
#include <WiFi.h>

const char* ssid = "animal_shelter";
const char* password = "";

// Callback when data is received
void onReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  Serial.println("=============================");
  Serial.println("TRIGGER RECEIVED!");
  Serial.print("From MAC: ");
  for (int i = 0; i < 6; i++) {
    Serial.printf("%02X", info->src_addr[i]);
    if (i < 5) Serial.print(":");
  }
  Serial.println();
  Serial.print("Data length: ");
  Serial.println(len);
  Serial.print("Data value: ");
  Serial.println(data[0]);
  Serial.println("=============================");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\nESP32-CAM Trigger Test");
  Serial.println("======================");
  
  // Connect to WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  
  // Print MAC Address (COPY THIS!)
  Serial.print("ESP32-CAM MAC Address: ");
  Serial.println(WiFi.macAddress());
  Serial.print("WiFi Channel: ");
  Serial.println(WiFi.channel());
  Serial.println("Copy this MAC address to the ESP32 sender!");
  Serial.println();
  
  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ERROR: ESP-NOW init failed!");
    return;
  }
  
  Serial.println("ESP-NOW initialized successfully!");
  
  // Register receive callback
  esp_now_register_recv_cb(onReceive);
  
  Serial.println("Waiting for triggers...");
  Serial.println("======================\n");
}

void loop() {
  // Just wait for triggers
  delay(100);
}