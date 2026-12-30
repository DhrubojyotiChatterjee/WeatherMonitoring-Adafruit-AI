// WeatherMonitoring_Adafruit_AI.ino
// For: Arduino UNO R4 WiFi
//
// Ask questions about current weather via Adafruit IO. The Arduino sends the
// question and live sensor data to Gemini, then publishes the answer back.
// Local credentials are defined in secrets.h (copy secrets.example.h).

#include <WiFiS3.h>
#include "AdafruitIO_WiFi.h"
#include <dhtnew.h>
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include <ArduinoJson.h>
#include <ArduinoHttpClient.h>
#include "../secrets.h"

#define DHTPIN 2
#define MQ_PIN A0

#define GEMINI_HOST    "generativelanguage.googleapis.com"
#define GEMINI_MODEL   "gemini-3.5-flash-lite"

AdafruitIO_WiFi io(IO_USERNAME, IO_KEY, WIFI_SSID, WIFI_PASS);
AdafruitIO_Feed *temperature  = io.feed("temperature");
AdafruitIO_Feed *humidity     = io.feed("humidity");
AdafruitIO_Feed *pressure     = io.feed("pressure");
AdafruitIO_Feed *airquality   = io.feed("airquality");
AdafruitIO_Feed *weather      = io.feed("weather");
AdafruitIO_Feed *chatQuestion = io.feed("chat-question");
AdafruitIO_Feed *chatAnswer   = io.feed("chat-answer");

DHTNEW dht(DHTPIN);
Adafruit_BMP085 bmp;
bool bmpOK = false;

float lastTemp = 0, lastHum = 0, lastPress = 0;
int lastAQ = 0;
String lastWeather = "Unknown";

String classify(float t, float h, float p, int aq) {
  if (p < 1000 && h > 85) return "Thunderstorm";
  if (p < 1000)           return "Rainy";
  if (h > 70)             return "Cloudy";
  if (p > 1015 && h < 60) return "Sunny";
  if (aq > 700)           return "Foggy / Smoggy";
  return "Partly Cloudy";
}

String askGemini(String userQuestion) {
  WiFiSSLClient wifiClient;
  HttpClient http(wifiClient, GEMINI_HOST, 443);

  String systemPrompt;
  systemPrompt.reserve(320);
  systemPrompt += "You are a helpful weather assistant for a home IoT station. Current readings: Temperature ";
  systemPrompt += String(lastTemp, 1);
  systemPrompt += " C, Humidity ";
  systemPrompt += String(lastHum, 1);
  systemPrompt += " %, Pressure ";
  systemPrompt += String(lastPress, 1);
  systemPrompt += " hPa, Air Quality ";
  systemPrompt += String(lastAQ);
  systemPrompt += " PPM, Weather Status: ";
  systemPrompt += lastWeather;
  systemPrompt += ". Answer the user's question in one short sentence, under 15 words, referencing these readings when relevant.";

  JsonDocument reqDoc;
  JsonObject sysInstr = reqDoc["system_instruction"].to<JsonObject>();
  JsonArray sysParts = sysInstr["parts"].to<JsonArray>();
  sysParts.add<JsonObject>()["text"] = systemPrompt;

  JsonArray contents = reqDoc["contents"].to<JsonArray>();
  JsonObject userContent = contents.add<JsonObject>();
  JsonArray userParts = userContent["parts"].to<JsonArray>();
  userParts.add<JsonObject>()["text"] = userQuestion;

  JsonObject genConfig = reqDoc["generationConfig"].to<JsonObject>();
  genConfig["maxOutputTokens"] = 150;
  JsonObject thinkingConfig = genConfig["thinkingConfig"].to<JsonObject>();
  thinkingConfig["thinkingLevel"] = "minimal";

  String body;
  serializeJson(reqDoc, body);

  String path = String("/v1beta/models/") + GEMINI_MODEL + ":generateContent?key=" + GEMINI_API_KEY;

  http.beginRequest();
  http.post(path);
  http.sendHeader("Content-Type", "application/json");
  http.sendHeader("Content-Length", body.length());
  http.beginBody();
  http.print(body);
  http.endRequest();

  int statusCode = http.responseStatusCode();
  String responseBody = http.responseBody();

  Serial.print("HTTP status: "); Serial.println(statusCode);
  wifiClient.stop();

  if (statusCode <= 0) {
    return "Error: no response from Gemini (network/timeout).";
  }

  JsonDocument resDoc;
  DeserializationError err = deserializeJson(resDoc, responseBody);
  if (err) {
    Serial.print("JSON parse error: ");
    Serial.println(err.c_str());
    return "Error: could not parse AI response.";
  }

  const char* content = resDoc["candidates"][0]["content"]["parts"][0]["text"];
  if (content == nullptr) {
    const char* errMsg = resDoc["error"]["message"];
    if (errMsg != nullptr) return String("API error: ") + errMsg;
    return "Error: unexpected response format.";
  }

  return String(content);
}

void handleChatQuestion(AdafruitIO_Data *data) {
  String question = data->toString();
  Serial.print("Received question: ");
  Serial.println(question);

  chatAnswer->save("Thinking...");

  String answer = askGemini(question);
  Serial.print("AI answer: ");
  Serial.println(answer);

  const int MAX_SAFE_ANSWER_LEN = 100;
  if (answer.length() > MAX_SAFE_ANSWER_LEN) {
    answer = answer.substring(0, MAX_SAFE_ANSWER_LEN - 3) + "...";
  }

  chatAnswer->save(answer);
}

void setup() {
  Serial.begin(9600);
  while (!Serial) { ; }

  dht.setType(11);
  dht.setDisableIRQ(false);
  delay(2000);

  bmpOK = bmp.begin();
  if (!bmpOK) {
    Serial.println("ERROR: BMP180 not detected.");
  }

  Serial.print("Connecting to Adafruit IO");
  io.connect();
  while (io.status() < AIO_CONNECTED) {
    io.run();
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  Serial.println(io.statusText());

  chatQuestion->onMessage(handleChatQuestion);
  chatQuestion->get();
}

void loop() {
  io.run();

  int chk = dht.read();
  lastHum = dht.getHumidity();
  lastTemp = dht.getTemperature();
  lastAQ = analogRead(MQ_PIN);

  if (chk != DHTLIB_OK) {
    Serial.print("WARNING: DHT11 read failed, code: ");
    Serial.println(chk);
  }

  if (bmpOK) {
    lastPress = bmp.readPressure() / 100.0;
  }

  lastWeather = (chk == DHTLIB_OK) ? classify(lastTemp, lastHum, lastPress, lastAQ) : "Sensor Error";

  Serial.print("Temp: ");    Serial.print(lastTemp);
  Serial.print(" C, Hum: "); Serial.print(lastHum);
  Serial.print(" %, Press: "); Serial.print(lastPress);
  Serial.print(" hPa, AQ: ");  Serial.print(lastAQ);
  Serial.print(", Weather: "); Serial.println(lastWeather);

  if (chk == DHTLIB_OK) temperature->save(lastTemp);
  if (chk == DHTLIB_OK) humidity->save(lastHum);
  if (bmpOK)            pressure->save(lastPress);
  airquality->save(lastAQ);
  weather->save(lastWeather);

  delay(15000);
}
