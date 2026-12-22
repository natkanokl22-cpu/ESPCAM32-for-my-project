#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>

// --- 1. ใส่ข้อมูลของพี่ตรงนี้ ---
const char* ssid = "YOUR OWN HOTSSPOT'S NAME!!!";
const char* password = "YOUR OWN HOTSHOT'S PASSWORD!!!";
const char* botToken = "YOUR OWN TOKEN!!!";
const char* chatId = "YOUR OWN CHAT ID!!!!";

// การตั้งค่ากล้อง (AI-Thinker)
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

void setup() {
  Serial.begin(115200);
  pinMode(14, INPUT_PULLUP); // Relay
  pinMode(0, INPUT_PULLUP);  // ปุ่ม FLASH
  pinMode(4, OUTPUT);        // ไฟแฟลช
  digitalWrite(4, LOW);

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM; config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM; config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM; config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM; config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM; config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM; config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM; config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM; config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000; config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA; config.jpeg_quality = 12; config.fb_count = 1;

  esp_camera_init(&config);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nReady!");
}

void loop() {
  // --- ส่วนแอบกดปุ่ม (สแกนผิด) ---
  if (digitalRead(0) == LOW) { 
    delay(100); 
    if (digitalRead(0) == LOW) {
      digitalWrite(4, HIGH); 
      sendPhotoTelegram(); 
      digitalWrite(4, LOW);
      while(digitalRead(0) == LOW) { delay(10); } 
      delay(2000);
    }
  }

  // --- ส่วนสแกนถูก (Relay ขา 14) ---
  if (digitalRead(14) == LOW) {
    Serial.println("Owner Scan OK");
    // ถ้าอยากให้ถ่ายรูปตอนสแกนถูกด้วย ให้เอา // ข้างล่างออกครับ
    // sendPhotoTelegram(); 
    delay(5000); 
  }
}

void sendPhotoTelegram() {
  camera_fb_t * fb = esp_camera_fb_get();
  if(!fb) return;
  WiFiClientSecure client;
  client.setInsecure();
  if (client.connect("api.telegram.org", 443)) {
    String head = "--Boundary\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n" + String(chatId) + "\r\n--Boundary\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"a.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n";
    String tail = "\r\n--Boundary--\r\n";
    client.println("POST /bot" + String(botToken) + "/sendPhoto HTTP/1.1");
    client.println("Host: api.telegram.org");
    client.println("Content-Type: multipart/form-data; boundary=Boundary");
    client.println("Content-Length: " + String(fb->len + head.length() + tail.length()));
    client.println();
    client.print(head);
    client.write(fb->buf, fb->len);
    client.print(tail);
  }
  esp_camera_fb_return(fb);
}
