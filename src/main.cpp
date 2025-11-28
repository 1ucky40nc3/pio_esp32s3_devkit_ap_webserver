#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include "svelteesp32.h"
#include "config.h"
#include "secrets.h"

#define LED_TYPE_SETTING (NEO_GRB + NEO_KHZ800)

Adafruit_NeoPixel pixel(NUM_LEDS, LED_PIN, LED_TYPE_SETTING);

AsyncWebServer server(80);

// --- State and Flags ---
// Flag to ensure Svelte initialization runs only once
bool svelteFilesInitialized = false;

// --- LED Control Functions (Assuming NEO_GRB format) ---

void setPixelBlue()
{
  pixel.setPixelColor(0, pixel.Color(0, 0, 255)); // Blue
  pixel.show();
}

void setPixelGreen()
{
  pixel.setPixelColor(0, pixel.Color(255, 0, 0)); // Green
  pixel.show();
}

void setPixelRed()
{
  pixel.setPixelColor(0, pixel.Color(0, 255, 0)); // Red
  pixel.show();
}

void setup()
{

  Serial.begin(SERIAL_BAUD);
  // CRITICAL FIX FOR USB ENUMERATION:
  delay(DELAY_AFTER_SERIAL_INITIALIZED);

  // CRITICAL FIX FOR NATIVE USB CDC: Wait for the port to be fully enumerated.
  int wait_count = 0;
  while (!Serial && wait_count < 50)
  {
    delay(100);
    wait_count++;
  }

  Serial.println("\n--- Starting Web Server Setup ---");
  Serial.printf("Heap before any init: %lu\n", ESP.getFreeHeap());

  // 1. Initialize Pixel and indicate bootup state (BLUE)
  pixel.begin();
  setPixelBlue();

  // 2. Start Access Point (Creates the Wi-Fi network)
  // FIX: Using WiFi.softAP() instead of WiFi.begin()
  Serial.printf("Starting Access Point: %s\n", WIFI_SSID);

  if (WiFi.softAP(WIFI_SSID, WIFI_PASSWORD))
  {
    IPAddress ip = WiFi.softAPIP();
    Serial.printf("AP Started! IP Address: %s\n", ip.toString().c_str());
  }
  else
  {
    Serial.println("AP Failed to start!");
  }

  // 3. Initialize AsyncWebServer (CRITICAL STEP - Clean Heap)
  server.begin();
  Serial.printf("Heap after server.begin() (LwIP resources allocated): %lu\n", ESP.getFreeHeap());

  // Change LED to GREEN to indicate the core server is running
  setPixelGreen();
}

void loop()
{
  // 4. Delayed Initialization of Large Assets (Svelte Files)
  // This runs only once, after the network stack is stable.
  if (!svelteFilesInitialized)
  {
    Serial.println("Initializing large Svelte static files in loop()...");

    Serial.printf("Heap before Svelte init: %lu\n", ESP.getFreeHeap());

    // CRITICAL FIX: The memory-intensive file registration happens here.
    initSvelteStaticFiles(&server);

    svelteFilesInitialized = true;

    Serial.printf("Heap after Svelte init: %lu\n", ESP.getFreeHeap());

    Serial.println("Static files loaded. Web server fully operational.");
  }
}