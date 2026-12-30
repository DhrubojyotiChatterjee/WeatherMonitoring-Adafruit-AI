# WeatherMonitoring Adafruit AI

Arduino UNO R4 WiFi weather monitoring station that publishes sensor readings to Adafruit IO and answers short weather questions using the Gemini API.

## Hardware

- Arduino UNO R4 WiFi
- DHT11 temperature/humidity sensor on digital pin **D2**
- MQ-series air-quality sensor analog output on **A0**
- BMP180 pressure sensor connected over I2C

## Required libraries

Install these using Arduino IDE Library Manager:

- DHTNew (Rob Tillaart)
- Adafruit BMP085 Library
- Adafruit Unified Sensor
- Adafruit IO Arduino
- ArduinoJson (Benoit Blanchon; v7 API is used)
- ArduinoHttpClient (Arduino)

## Configure credentials

1. Copy the root-level `secrets.example.h` to `secrets.h` in the repository root.
2. Replace each placeholder in `secrets.h` with your own Adafruit IO username/key, Wi-Fi credentials, and Gemini API key.
3. Keep `secrets.h` local. It is ignored by Git; never commit or share it.
4. Open `WeatherMonitoring_Adafruit_AI/WeatherMonitoring_Adafruit_AI.ino` in Arduino IDE, select **Arduino UNO R4 WiFi**, and upload.

The credentials included in the original shared sketch should be considered compromised. Revoke/rotate the Adafruit IO key, Wi-Fi password (if it is still active), and Gemini API key before using this project.

## Adafruit IO dashboard

Create feeds named `temperature`, `humidity`, `pressure`, `airquality`, `weather`, `chat-question`, and `chat-answer`. Add a text input for `chat-question` and a text block for `chat-answer`. Sensor feeds are updated every 15 seconds; asking a question makes a Gemini API request and publishes the response to `chat-answer`.

The sketch sends the latest readings as context and asks for a one-sentence answer. Air-quality values are the raw analog reading from the MQ sensor; calibrate the sensor for meaningful measurements. Weather classification is a simple heuristic, not a forecast.

## Notes

- Do not use real credentials in screenshots, examples, or public commits.
- API availability and model names can change; update `GEMINI_MODEL` in the local sketch if your Gemini API account uses a different supported model.

<img width="1600" height="900" alt="WhatsApp Image 2026-12-30 at 8 57 23 PM" src="https://github.com/user-attachments/assets/6f045b48-efcc-4140-854d-3d2b67107cb2" />
<img width="1600" height="748" alt="WhatsApp Image 2026-12-30 at 8 57 22 PM" src="https://github.com/user-attachments/assets/dd52549e-3e79-4630-bfdd-282d2aa12294" />

