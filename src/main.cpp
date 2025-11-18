#include <WiFi.h>
#include <ESPmDNS.h>
#include "OV2640.h"
#include "OV2640Streamer.h"
#include "CRtspSession.h"
#include "wifi_config.h"

#define FLASH_PIN 4  // GPIO4

// RTSP server settings
const int rtspPort = 8554;
WiFiServer rtspServer(rtspPort);

// Camera and streaming objects
OV2640 cam;
OV2640Streamer *streamer = NULL;
CRtspSession *session = NULL;
WiFiClient client;

// Hostmane for mDNS
const char* hostname = "esp32cam";

// Camera will be initialized with esp32cam_aithinker_config from OV2640 library

void setup() {
  Serial.begin(115200);
  pinMode(FLASH_PIN, OUTPUT);
  digitalWrite(FLASH_PIN, LOW);  // start off

  // Set DHCP hostname so the router client list shows a friendly name
  WiFi.setHostname(hostname);
  
  // Connect to WiFi
  Serial.print("WiFi Connecting");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }  
  Serial.println(" ✓");
  
  // Initialize the camera
  auto config = esp32cam_aithinker_config;
  config.frame_size = FRAMESIZE_VGA;
  config.xclk_freq_hz = 20000000;
  esp_err_t err = cam.init(config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    return;
  }
  
  // Start RTSP server
  rtspServer.begin();

  Serial.println("Camera Ready!");
  Serial.printf("RTSP stream --->  rtsp://%s:%d/mjpeg/1\n", WiFi.localIP().toString().c_str(), rtspPort);
  
  for (int i = 0; i < 1; i++) { 
    digitalWrite(FLASH_PIN, HIGH);
    delay(400);
    digitalWrite(FLASH_PIN, LOW);
    delay(400);
  }
}

void loop() {
  uint32_t msecPerFrame = 200;
  static uint32_t lastimage = millis();

  // If we have an active client connection, just service that until gone
  if(session) {
    session->handleRequests(0); // we don't use a timeout here
    
    uint32_t now = millis();
    if(now > lastimage + msecPerFrame || now < lastimage) { // handle clock rollover
      streamer->streamImage(now);
      lastimage = now;
      
      // check if we are overrunning our max frame rate
      now = millis();
      if(now > lastimage + msecPerFrame) {
        Serial.printf("warning exceeding max frame rate of %d ms\n", now - lastimage);
      }
    }

    if(session->m_stopped) {
      delete session;
      delete streamer;
      session = NULL;
      streamer = NULL;
    }
  }
  else {
    client = rtspServer.accept();
    
    if(client) {
      streamer = new OV2640Streamer(&cam);  // our streamer for UDP/TCP based RTP transport
      session = new CRtspSession(&client, streamer); // our RTSP session and state
    }
  }
}