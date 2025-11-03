#include <WiFi.h>
#include <HTTPClient.h>
#include <esp_now.h>
#include "esp_camera.h"

// ==== WiFi Credentials ====
const char* ssid = "animal_shelter";
const char* password = "";
String CAMERA_ID = "CAMERA01";

// ==== Camera Pins (AI Thinker model) ====
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// Flag to track if trigger received
volatile bool captureTriggered = false;

// Callback when data is received via ESP-NOW
void onReceive(const uint8_t *mac, const uint8_t *data, int len) {
  Serial.println("Trigger received from ESP32!");
  captureTriggered = true;
}

void setup() {
  Serial.begin(115200);
  Serial.println("Booting...");

  // Camera config
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  config.frame_size = FRAMESIZE_QVGA; // 320x240
  config.jpeg_quality = 10;
  config.fb_count = 1;

  // Init camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: %d\n", err);
    return;
  }

  // Connect WiFi
  WiFi.setSleep(false);
  WiFi.begin(ssid, password);
  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");

  // Print MAC Address (IMPORTANT: Copy this to ESP32 sender code!)
  Serial.print("ESP32-CAM MAC Address: ");
  Serial.println(WiFi.macAddress());

  // Initialize ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    return;
  }
  
  // Register receive callback
  esp_now_register_recv_cb(onReceive);
  
  Serial.println("ESP-NOW initialized - Ready to receive triggers!");
}

void captureAndUpload() {
  Serial.println("Capturing photo...");
  
  // Capture photo
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    return;
  }

  Serial.println("Photo captured, uploading...");

  HTTPClient http;
  http.begin("http://raspberrypi.local:8080/upload_image?camera_id=" + CAMERA_ID);
  http.addHeader("Content-Type", "image/jpeg");

  int res = http.POST(fb->buf, fb->len);

  Serial.print("Upload response: ");
  Serial.println(res);
  Serial.println(http.getString());

  http.end();
  esp_camera_fb_return(fb);
  
  Serial.println("Upload complete!");
}

void loop() {
  // Check if trigger received
  if (captureTriggered) {
    captureTriggered = false; // Reset flag
    captureAndUpload();
  }
  
  delay(100); // Small delay to prevent busy-waiting
}