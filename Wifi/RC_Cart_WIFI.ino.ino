#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char* ssid     = "RC_CART";
const char* password = "12345678";

ESP8266WebServer server(80);

const char MAIN_page[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>RC Cart Control</title>
  <style>
    body { font-family: Arial; text-align: center; margin-top: 40px; }
    h1 { font-size: 26px; }
    button {
      width: 120px; height: 60px;
      font-size: 20px; margin: 10px;
    }
    .mode-btn {
      width: 200px; height: 60px;
      background-color: #4CAF50;
      color: white;
      font-size: 22px;
    }
  </style>
</head>
<body>
  <h1>RC Cart Control</h1>

  <!-- Mode Buttons -->
  <div>
    <button class="mode-btn" onclick="setMode(0)">Remote Mode</button>
    <button class="mode-btn" onclick="setMode(1)">Autonomous Mode</button>
  </div>

  <hr>

  <!-- Directional Control -->
  <div>
    <button onclick="sendCmd('F')">Forward</button>
  </div>

  <div>
    <button onclick="sendCmd('L')">Left</button>
    <button onclick="sendCmd('S')">Stop</button>
    <button onclick="sendCmd('R')">Right</button>
  </div>

  <div>
    <button onclick="sendCmd('B')">Backward</button>
  </div>

  <p id="msg"></p>

  <script>
    function sendCmd(c) {
      fetch('/cmd?c=' + c)
        .then(res => res.text())
        .then(t => {
          document.getElementById("msg").innerText = "Sent command: " + c;
        });
    }

    function setMode(m) {
      fetch('/mode?m=' + m)
        .then(res => res.text())
        .then(t => {
          document.getElementById("msg").innerText =
            "Mode Set To: " + (m == 0 ? "REMOTE" : "AUTONOMOUS");
        });
    }
  </script>
</body>
</html>
)rawliteral";

// ------------ Web Handlers ---------------------

void handleRoot() {
  server.send(200, "text/html", MAIN_page);
}

void handleCmd() {
  if (server.hasArg("c")) {
    char cmd = server.arg("c")[0];
    Serial.write(cmd);         // Send to TM4C
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Missing command");
  }
}

// MODE HANDLER — sends only '0' or '1'
void handleMode() {
  if (server.hasArg("m")) {
    char modeChar = server.arg("m")[0];  // '0' or '1'
    Serial.write(modeChar);              // Send directly
    server.send(200, "text/plain", "Mode Updated");
  } else {
    server.send(400, "text/plain", "Missing mode value");
  }
}

void setup() {
  Serial.begin(9600);               // matches TM4C UART1
  delay(500);

  WiFi.softAP(ssid, password);
  Serial.println("AP started");
  Serial.print("IP address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/cmd", handleCmd);
  server.on("/mode", handleMode);
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}