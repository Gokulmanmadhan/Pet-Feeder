#include <WiFi.h>
#include <time.h>
#include <Stepper.h>


// WiFi credentials
const char* ssid = "realme 8";
const char* password = "ywi4x7s5";

// Stepper setup
const int stepsPerRevolution = 4096;
#define IN1 19
#define IN2 18
#define IN3 5
#define IN4 17
Stepper myStepper(stepsPerRevolution, IN1, IN3, IN2, IN4);

// Feeding times (24-hour format)
int feedHours[] = {9, 12, 19};
int feedMinutes[] = {48, 51, 30};
bool hasFed[3] = {false, false, false};

// Timezone for India (GMT+5:30)
const long gmtOffset_sec = 19800;
const int daylightOffset_sec = 0;

void setup() {
  Serial.begin(115200);
  delay(1000); // Give serial time to initialize
  
  Serial.println("\n\n=== ESP32 Pet Feeder Starting ===");
  Serial.print("Attempting to connect to WiFi SSID: ");
  Serial.println(ssid);
  
  // Connect WiFi with timeout
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
    
    // Print status every 5 attempts
    if (attempts % 5 == 0) {
      Serial.print(" Status: ");
      printWiFiStatus(WiFi.status());
    }
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✓ WiFi connected successfully!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal strength (RSSI): ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    
    // Configure time from NTP
    Serial.println("Configuring time from NTP server...");
    configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org", "time.nist.gov");
    
    // Wait for time to be set
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      Serial.println("Time synchronized!");
      Serial.printf("Current time: %02d:%02d:%02d\n", 
                    timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    }
  } else {
    Serial.println("\n✗ Failed to connect to WiFi!");
    Serial.println("Please check:");
    Serial.println("1. WiFi credentials (SSID and password)");
    Serial.println("2. WiFi hotspot is enabled");
    Serial.println("3. ESP32 is in range");
    Serial.println("Restarting in 10 seconds...");
    delay(10000);
    ESP.restart();
  }
  
  myStepper.setSpeed(5);  //lower is faster
  Serial.println("Setup complete! Monitoring feeding times...\n");
}

void printWiFiStatus(int status) {
  switch(status) {
    case WL_NO_SHIELD:
      Serial.print("No WiFi shield");
      break;
    case WL_IDLE_STATUS:
      Serial.print("Idle");
      break;
    case WL_NO_SSID_AVAIL:
      Serial.print("SSID not available");
      break;
    case WL_SCAN_COMPLETED:
      Serial.print("Scan completed");
      break;
    case WL_CONNECTED:
      Serial.print("Connected");
      break;
    case WL_CONNECT_FAILED:
      Serial.print("Connection failed");
      break;
    case WL_CONNECTION_LOST:
      Serial.print("Connection lost");
      break;
    case WL_DISCONNECTED:
      Serial.print("Disconnected");
      break;
    default:
      Serial.print("Unknown");
      break;
  }
}

void loop() {
  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected! Attempting to reconnect...");
    WiFi.reconnect();
    delay(5000);
    return;
  }
  
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to obtain time");
    delay(2000);
    return;
  }

  int currentHour = timeinfo.tm_hour;
  int currentMinute = timeinfo.tm_min;
  int currentSecond = timeinfo.tm_sec;

  // Print time every minute (when seconds = 0)
  if (currentSecond == 0) {
    Serial.printf("Time: %02d:%02d:%02d - ", currentHour, currentMinute, currentSecond);
    Serial.print("Next feeding: ");
    printNextFeedingTime(currentHour, currentMinute);
  }

  // Check feeding times
  for (int i = 0; i < 3; i++) {
    if (currentHour == feedHours[i] && currentMinute == feedMinutes[i] && !hasFed[i]) {
      feedNow(i);
    }
  }

  // Reset flags at midnight
  if (currentHour == 0 && currentMinute == 0 && currentSecond == 0) {
    for (int i = 0; i < 3; i++) {
      hasFed[i] = false;
    }
    Serial.println("Feeding flags reset for new day");
  }

  delay(1000); // Check every second for more accuracy
}

void printNextFeedingTime(int currentHour, int currentMinute) {
  for (int i = 0; i < 3; i++) {
    if (!hasFed[i] && (feedHours[i] > currentHour || 
        (feedHours[i] == currentHour && feedMinutes[i] > currentMinute))) {
      Serial.printf("%02d:%02d\n", feedHours[i], feedMinutes[i]);
      return;
    }
  }
  Serial.printf("%02d:%02d (tomorrow)\n", feedHours[0], feedMinutes[0]);
}

void feedNow(int index) {
  Serial.println("\n=======================");
  Serial.printf("🐾 FEEDING TIME! %02d:%02d\n", feedHours[index], feedMinutes[index]);
  Serial.println("Dispensing food...");
  
  myStepper.step(stepsPerRevolution*6);   // rotate forward one revolution
  delay(1000); 
  
  hasFed[index] = true;
  Serial.println("Feeding complete!");
  Serial.println("=======================\n");
}
