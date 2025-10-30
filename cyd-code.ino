

#include <SPI.h>

/*  Install the "TFT_eSPI" library by Bodmer to interface with the TFT Display - https://github.com/Bodmer/TFT_eSPI
    *** IMPORTANT: User_Setup.h available on the internet will probably NOT work with the examples available at Random Nerd Tutorials ***
    *** YOU MUST USE THE User_Setup.h FILE PROVIDED IN THE LINK BELOW IN ORDER TO USE THE EXAMPLES FROM RANDOM NERD TUTORIALS ***
    FULL INSTRUCTIONS AVAILABLE ON HOW CONFIGURE THE LIBRARY: https://RandomNerdTutorials.com/cyd/ or https://RandomNerdTutorials.com/esp32-tft/   */
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
// WiFi credentials
const char* ssid = "ssid_here";
const char* password = "password_here";

// API endpoint for departures
const char* api_url = "http://<IP_ADDRESS>:5000/api/Departures";

// Install the "XPT2046_Touchscreen" library by Paul Stoffregen to use the Touchscreen - https://github.com/PaulStoffregen/XPT2046_Touchscreen
// Note: this library doesn't require further configuration
#include <XPT2046_Touchscreen.h>

TFT_eSPI tft = TFT_eSPI();

// Touchscreen pins
#define XPT2046_IRQ 36   // T_IRQ
#define XPT2046_MOSI 32  // T_DIN
#define XPT2046_MISO 39  // T_OUT
#define XPT2046_CLK 25   // T_CLK
#define XPT2046_CS 33    // T_CS

SPIClass touchscreenSPI = SPIClass(VSPI);
XPT2046_Touchscreen touchscreen(XPT2046_CS, XPT2046_IRQ);

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define FONT_SIZE 2

// Touchscreen coordinates: (x, y) and pressure (z)
int x, y, z;

// Print Touchscreen info about X, Y and Pressure (Z) on the Serial Monitor
void printTouchToSerial(int touchX, int touchY, int touchZ) {
  Serial.print("Platfrom 3");
  Serial.print(touchX);
  Serial.print(" | Y = ");
  Serial.print(touchY);
  Serial.print(" | Pressure = ");
  Serial.print(touchZ);
  Serial.println();
}

// Print Touchscreen info about X, Y and Pressure (Z) on the TFT Display
void printTouchToDisplay(int touchX, int touchY, int touchZ) {
  // Clear TFT screen
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);

  int centerX = SCREEN_WIDTH / 2;
  int textY = 80;
 
  String tempText = "X = " + String(touchX);
  tft.drawCentreString(tempText, centerX, textY, FONT_SIZE);

  textY += 20;
  tempText = "Y = " + String(touchY);
  tft.drawCentreString(tempText, centerX, textY, FONT_SIZE);

  textY += 20;
  tempText = "Pressure = " + String(touchZ);
  tft.drawCentreString(tempText, centerX, textY, FONT_SIZE);
}

void setup() {
  // Serial.begin(115200);

  // Connect to WiFi
  WiFi.begin(ssid, password);
  //tft.fillScreen(TFT_WHITE);
  //tft.drawCentreString("Connecting to WiFi...", SCREEN_WIDTH / 2, 60, FONT_SIZE);
  //while (WiFi.status() != WL_CONNECTED) {
  //  delay(500);
  //  Serial.print(".");
  //}
  //tft.drawCentreString("WiFi Connected!", SCREEN_WIDTH / 2, 80, FONT_SIZE);

  // Start the SPI for the touchscreen and init the touchscreen
  touchscreenSPI.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  touchscreen.begin(touchscreenSPI);
  // Set the Touchscreen rotation in landscape mode
  touchscreen.setRotation(1);

  // Start the tft display
  tft.init();
  // Set the TFT display rotation in landscape mode
  tft.setRotation(1);

  // Clear the screen before writing to it
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  
  // Set X and Y coordinates for center of display
  int centerX = SCREEN_WIDTH / 2;
  int centerY = SCREEN_HEIGHT / 2;

  tft.drawCentreString("Platform 1", centerX, 30, FONT_SIZE);
  tft.drawCentreString("Touch screen to test", centerX, centerY, FONT_SIZE);  // tft.drawCentreString("Touch screen to test", centerX, centerY, FONT_SIZE);
  
}

// Function to query API and return response as String
String queryAPI() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(api_url);
    int httpCode = http.GET();
    String payload = "";
    if (httpCode > 0) {
      payload = http.getString();
      // Serial.println("API Response: " + payload);
    } else {
      // Serial.println("Error on HTTP request");
    }
    http.end();
    return payload;
  }
  return "";
}

// Function to display scrolling text at bottom of screen
void displayScrollingText(String message, int y) {
  static int scrollPosition = SCREEN_WIDTH;
  static unsigned long lastScrollTime = 0;
  
  // Only update scroll every 50ms for slower movement
  if (millis() - lastScrollTime > 50) {
    // Clear the scroll area
    tft.fillRect(0, y, SCREEN_WIDTH, 16, TFT_BLACK);
    
    // Draw the scrolling text
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString(message, scrollPosition, y, FONT_SIZE);
    
    // Move text left slower
    scrollPosition -= 2;
    
    // Reset position when text has scrolled off screen
    int textWidth = tft.textWidth(message); // Use precise width
    if (scrollPosition < -textWidth) {
      scrollPosition = SCREEN_WIDTH; // Start again from the right side
    }
    
    lastScrollTime = millis();
  }
}

void loop() {
  static String lastApiJson = "";
  static bool displayUpdated = false;
  static String scrollingMessage = "Platform 1 - Live departure information";
  static unsigned long lastApiCall = 0;
  const unsigned long apiInterval = 5000; // 5 seconds

  static bool isAnimating = false;
  static int animationRow = 0;
  static unsigned long lastAnimationTime = 0;
  const int animationInterval = 500;
  static StaticJsonDocument<2048> animationDoc;

  // --- API Check and Update Trigger ---
  if (!isAnimating && (millis() - lastApiCall > apiInterval)) {
    lastApiCall = millis();
    if (WiFi.status() == WL_CONNECTED) {
      String apiData = queryAPI();
      if (apiData.length() > 0 && apiData != lastApiJson) {
        lastApiJson = apiData;
        DeserializationError error = deserializeJson(animationDoc, apiData);
        if (!error && animationDoc.containsKey("departures")) {
          isAnimating = true;
          animationRow = 0;
          lastAnimationTime = millis();

          // --- Clear screen and draw headers ONCE at the start of animation ---
          int centerX = SCREEN_WIDTH / 2;
          tft.fillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT - 20, TFT_BLACK); // Clear everything except scroll area
          tft.setTextColor(TFT_YELLOW, TFT_BLACK);
          tft.drawCentreString("Departures", centerX, 10, FONT_SIZE);

          // Show currentTime at top right
          String currentTime = animationDoc["currentTime"] | "";
          if (currentTime.length() > 0) {
            tft.setTextDatum(TR_DATUM);
            tft.drawString(currentTime, SCREEN_WIDTH - 2, 2, FONT_SIZE);
            tft.setTextDatum(TL_DATUM); // Reset datum to default
          }
          
          int colTime = 10, colDest = 80, colPlat = 200, colExp = 260, rowHeader = 35;
          tft.drawString("Time", colTime, rowHeader, FONT_SIZE);
          tft.drawString("Destination", colDest, rowHeader, FONT_SIZE);
          tft.drawString("Platform", colPlat, rowHeader, FONT_SIZE);
          tft.drawString("Expected", colExp, rowHeader, FONT_SIZE);
          
          // Update scrolling message
          JsonArray arr = animationDoc["departures"].as<JsonArray>();
          if (arr.size() > 0) {
            JsonObject firstDep = arr[0];
            String firstTime = firstDep["timeDeparting"] | "";
            String firstDest = firstDep["destination"] | "";
            if (firstTime.length() > 0 && firstDest.length() > 0) {
              scrollingMessage = firstTime + " to " + firstDest + " consists of 4 coaches calling at Wymondham, Kimberley Park, Thuxton and terminating at " + firstDest + " - See it. Say it. Sorted - Text the Transport Police on 61016";
            }
          }
          displayUpdated = true;
        }
      }
    }
  }

  // --- Non-Blocking Departure Animation ---
  if (isAnimating && (millis() - lastAnimationTime > animationInterval)) {
    lastAnimationTime = millis();
    JsonArray arr = animationDoc["departures"].as<JsonArray>();
    if (animationRow < arr.size() && animationRow < 4) {
      JsonObject obj = arr[animationRow];
      int rowHeader = 35, rowStep = 20;
      int colTime = 10, colDest = 80, colPlat = 200, colExp = 260;
      int rowY = rowHeader + 20 + (animationRow * rowStep);

      String time = obj["timeDeparting"] | "";
      String dest = obj["destination"] | "";
      String plat = obj["platform"] | "";
      String stat = obj["status"] | "";

      tft.drawString(time, colTime, rowY, FONT_SIZE);
      tft.drawString(dest, colDest, rowY, FONT_SIZE);
      tft.drawString(plat, colPlat, rowY, FONT_SIZE);
      tft.drawString(stat, colExp, rowY, FONT_SIZE);
      
      animationRow++;
    } else {
      isAnimating = false; // End of animation
      if (arr.size() == 0 && displayUpdated) {
          tft.drawCentreString("No departures", SCREEN_WIDTH / 2, 75, FONT_SIZE);
      }
    }
  }

  // --- Initial Display ---
  if (!displayUpdated) {
    int centerX = SCREEN_WIDTH / 2;
    int centerY = SCREEN_HEIGHT / 2;
    tft.drawCentreString("Platform 1", centerX, 30, FONT_SIZE);
    tft.drawCentreString("Connecting to WiFi...", centerX, centerY, FONT_SIZE);
    if (WiFi.status() == WL_CONNECTED) {
        lastApiCall = millis() - apiInterval; // Trigger immediate API call
    }
  }

  // --- Continuous Scrolling Text ---
  displayScrollingText(scrollingMessage, SCREEN_HEIGHT - 20);

  delay(10); // Small delay to keep things smooth and yield to other tasks
}