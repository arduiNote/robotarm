#include <WiFi.h>
#include <ESP32Servo.h>

 
// Wi-Fi
const char* ssid = "SSID";
const char* password = "password";

 
// Servo
Servo servo1, servo2, servo3, servo4;

 
// Current servo positions
int pos1 = 90, pos2 = 90, pos3 = 90, pos4 = 90;
int stepDelay = 10; // Default step delay

 
bool magnetsEnabled = false; // Magnet toggle state

 
WiFiServer server(80);

 
// Move servo smoothly
void moveServoSmoothly(Servo &servo, int &currentPos, int targetPos, int stepDelay) {
  if (targetPos > currentPos) {
    for (int pos = currentPos; pos <= targetPos; pos++) {
      servo.write(pos);
      delay(stepDelay);
    }
  } else {
    for (int pos = currentPos; pos >= targetPos; pos--) {
      servo.write(pos);
      delay(stepDelay);
    }
  }
  currentPos = targetPos;
}

 
void setup() {
  servo1.attach(13);
  servo2.attach(12);
  servo3.attach(15);
  servo4.attach(4);
 
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to Wi-Fi");
 
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
 
  Serial.println("\nConnected!");
  Serial.println(WiFi.localIP());
 
  server.begin();
}

 
void loop() {
  WiFiClient client = server.available();
  if (client) {
    String request = client.readStringUntil('\r');
    client.flush();
   
    if (request.indexOf("/servo1=") >= 0) {
      int angle1 = request.substring(request.indexOf("/servo1=") + 8, request.indexOf("&")).toInt();
      moveServoSmoothly(servo1, pos1, angle1, stepDelay);
    }
    if (request.indexOf("/servo2=") >= 0) {
      int angle2 = request.substring(request.indexOf("/servo2=") + 8).toInt();
      moveServoSmoothly(servo2, pos2, angle2, stepDelay);
    }
    if (request.indexOf("/servo3=") >= 0) {
      int angle3 = request.substring(request.indexOf("/servo3=") + 8).toInt();
      moveServoSmoothly(servo3, pos3, angle3, stepDelay);
    }
    if (request.indexOf("/servo4=") >= 0) {
      int angle4 = request.substring(request.indexOf("/servo4=") + 8).toInt();
      if (!magnetsEnabled) { // Prevent movement if magnets are ON
        moveServoSmoothly(servo4, pos4, angle4, stepDelay);
      }
    }
    if (request.indexOf("/magnets=") >= 0) {
      magnetsEnabled = request.indexOf("/magnets=on") >= 0;
    }
    if (request.indexOf("/speed=") >= 0) {
      stepDelay = request.substring(request.indexOf("/speed=") + 7).toInt();
    }

 
    String html = "<!DOCTYPE html>\
    <html lang='en'>\
    <head>\
    <meta charset='UTF-8'>\
    <meta name='viewport' content='width=device-width, initial-scale=1.0'>\
    <title>Servo Controller</title>\
    <style>\
      body { font-family: Arial, sans-serif; text-align: center; background: #f9f9f9; color: #333; padding: 20px; }\
      h1 { color: #444; }\
      .container { max-width: 400px; margin: auto; background: white; padding: 20px; border-radius: 8px; box-shadow: 0px 4px 8px rgba(0,0,0,0.2); }\
      .slider-container { margin: 10px 0; }\
      input[type='range'] { width: 100%; }\
      .toggle-container { display: flex; justify-content: center; align-items: center; margin-top: 10px; }\
      .toggle-container label { margin-left: 10px; font-size: 16px; cursor: pointer; }\
      .speed-control { margin-top: 20px; }\
    </style>\
    </head>\
    <body>\
    <h1>Servo Controller</h1>\
    <div class='container'>\
      <p>Base (Pin 13)</p>\
      <input type='range' min='0' max='180' value='" + String(pos1) + "' oninput='sendRequest(this.value, \"servo1\")'>\
      <p>First Joint (Pin 12)</p>\
      <input type='range' min='0' max='180' value='" + String(pos2) + "' oninput='sendRequest(this.value, \"servo2\")'>\
      <p>Second Joint (Pin 15)</p>\
      <input type='range' min='0' max='180' value='" + String(pos3) + "' oninput='sendRequest(this.value, \"servo3\")'>\
      <p>Claw (Pin 4)</p>\
      <input type='range' id='claw' min='0' max='180' value='" + String(pos4) + "' oninput='sendRequest(this.value, \"servo4\")' " + (magnetsEnabled ? "disabled" : "") + ">\
      <div class='toggle-container'>\
        <input type='checkbox' id='magnets' onchange='toggleMagnets()' " + (magnetsEnabled ? "checked" : "") + ">\
        <label for='magnets'>Magnets</label>\
      </div>\
      <div class='speed-control'>\
        <label for='speed'>Reaction Time (ms):</label>\
        <input type='number' id='speed' min='1' max='50' value='" + String(stepDelay) + "' onchange='setSpeed(this.value)'>\
      </div>\
    </div>\
    <script>\
      function sendRequest(value, servo) {\
        fetch('/' + servo + '=' + value);\
      }\
      function toggleMagnets() {\
        let state = document.getElementById('magnets').checked ? 'on' : 'off';\
        fetch('/magnets=' + state);\
        document.getElementById('claw').disabled = state === 'on';\
      }\
      function setSpeed(value) {\
        fetch('/speed=' + value);\
      }\
    </script>\
    </body>\
    </html>";

 
    client.println("HTTP/1.1 200 OK");
    client.println("Content-type:text/html");
    client.println();
    client.println(html);
    client.println();
  }
}
