//MIT is the BEST! - Riley
#include <WiFiS3.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoHttpClient.h>
#include <Arduino_JSON.h>

// WiFi credentials
const char ssid[] = "[Insert SSID]";
const char pass[] = "[Insert Password]";

// LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2); // I2C address may vary

// NTP setup
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", -5 * 3600, 60000); // EST = UTC-5

// Weather API
const char serverAddress[] = "api.openweathermap.org";
int port = 80;
String city = "[Insert city here]";
String apiKey = "[Get API key from openweathermap]";
WiFiClient wifi;
HttpClient client = HttpClient(wifi, serverAddress, port);

// Weather data
float tempF = 0;
float windSpeed = 0;
float windDeg = 0;
String windDir = "";
String weatherMain = "";
String weatherDesc = "";
int humidity = 0;

// Timers
unsigned long lastSwitch = 0;
int screenIndex = 0;
const unsigned long screenInterval = 8000; // 8 seconds

unsigned long lastUpdate = 0;
const unsigned long refreshInterval = 15UL * 60UL * 1000UL; // 15 minutes

String getWindDirection(float degrees) {
  const char* directions[] = {
    "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
    "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"
  };
  int index = int((degrees + 11.25) / 22.5) % 16;
  return String(directions[index]);
}

void fetchWeather() {
  String requestPath = "/data/2.5/weather?q=" + city + "&appid=" + apiKey + "&units=metric";
  client.get(requestPath);

  int statusCode = client.responseStatusCode();
  String response = client.responseBody();

  JSONVar data = JSON.parse(response);
  if (JSON.typeof(data) == "undefined") {
    Serial.println("Parse Failed");
    return;
  }

  weatherMain = (const char*)data["weather"][0]["main"];
  weatherDesc = (const char*)data["weather"][0]["description"];
  float tempC = (float)(double)data["main"]["temp"];
  tempF = tempC * 9.0 / 5.0 + 32.0;
  humidity = (int)(double)data["main"]["humidity"];
  windSpeed = (float)(double)data["wind"]["speed"];
  windDeg = (float)(double)data["wind"]["deg"];
  windDir = getWindDirection(windDeg);

  lastUpdate = millis();
}

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");

  while (WiFi.begin(ssid, pass) != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connected");

  timeClient.begin();
  timeClient.update();

  fetchWeather();
  lastSwitch = millis();
}

void loop() {
  unsigned long now = millis();
  String formattedTime = timeClient.getFormattedTime(); // "HH:MM:SS"
  int hour = timeClient.getHours();
  int minute = timeClient.getMinutes();

  String ampm = "AM";
  if (hour >= 12) ampm = "PM";
  if (hour > 12) hour -= 12;
  if (hour == 0) hour = 12;

String time12hr = String(hour) + ":" + (minute < 10 ? "0" : "") + String(minute) + " " + ampm;

  timeClient.update();

  // Refresh weather every 15 minutes
  if (now - lastUpdate >= refreshInterval) {
    fetchWeather();
  }

  // Rotate screens
  if (now - lastSwitch >= screenInterval) {
    screenIndex = (screenIndex + 1) % 3;
    lcd.clear();

    switch (screenIndex) {
      case 0:
        lcd.setCursor(0, 0);
        lcd.print("Temp: " + String(tempF, 1) + " F");
        lcd.setCursor(0, 1);
        lcd.print("Humidity: " + String(humidity) + " %");
        break;
      case 1:
        lcd.setCursor(0, 0);
        lcd.print("Wind: " + String(windSpeed, 1) + " m/s");
        lcd.setCursor(0, 1);
        lcd.print("Dir: " + windDir + " (" + String(windDeg, 0) + "\xDF)");
        break;
      case 2:
        lcd.setCursor(0, 0);
        lcd.print("Weather: " + weatherMain);
        lcd.setCursor(0, 1);
        lcd.print("Time: " + time12hr);
        break;
    }

    lastSwitch = now;
  }
}
