#include <WiFi.h>
#include <HTTPClient.h>

const char* ssid = "animal_shelter";
const char* password = "";

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");

  
}

void loop() {

  HTTPClient http;
  http.begin("http://raspberrypi.local:8080"); // <<< mDNS test
  
  int httpCode = http.GET();
  Serial.print("HTTP Response: ");
  Serial.println(httpCode);

  if (httpCode > 0) {
    String payload = http.getString();
    Serial.println("Server says: " + payload);
  } else {
    Serial.println("Failed to reach mDNS address");
  }

  http.end();
  delay(5000);
}
