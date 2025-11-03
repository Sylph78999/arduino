#include <esp_now.h>
#include <WiFi.h>

const char* ssid = "animal_shelter";
const char* password = "";

// Replace with your ESP32-CAM's MAC Address
// Format: {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}
uint8_t cameraAddress[] = {0xEC, 0xE3, 0x34, 0xB4, 0x70, 0x40};

void onSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.print("Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Failed");
}

void setup() {
  Serial.begin(115200);
  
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
  
  Serial.println("\nESP32 Trigger Test");
  Serial.print("ESP32 MAC Address: ");
  Serial.println(WiFi.macAddress());
  Serial.print("WiFi Channel: ");
  Serial.println(WiFi.channel());
  
  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }
  
  // Register send callback
  esp_now_register_send_cb(onSent);
  
  // Register peer (ESP32-CAM)
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, cameraAddress, 6);
  peerInfo.channel = 0;  // Use 0 for auto channel (same as WiFi)
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }
  
  Serial.println("ESP-NOW initialized successfully!");
  Serial.println("Sending trigger every 10 seconds...\n");
}

void loop() {
  Serial.println("Sending trigger...");
  
  uint8_t trigger = 1;
  esp_err_t result = esp_now_send(cameraAddress, &trigger, sizeof(trigger));
  
  if (result == ESP_OK) {
    Serial.println("Trigger sent!");
  } else {
    Serial.println("Send error");
  }
  
  delay(10000); // Wait 10 seconds before next trigger
}