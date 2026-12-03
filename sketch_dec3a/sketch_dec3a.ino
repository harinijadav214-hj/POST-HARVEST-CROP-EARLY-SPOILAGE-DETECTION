#define BLYNK_TEMPLATE_ID "TMPL4N-UXeXw"
#define BLYNK_TEMPLATE_NAME "Smart Crop Monitor"
#define BLYNK_AUTH_TOKEN "lnxdUaxBruxgc15T41OzdI-xpCXqy88v"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <ESP_Mail_Client.h>
#include <BlynkSimpleEsp32.h>

// =====================================================
// SMART CROP MONITOR - ESP32 + WEB + BLYNK + GMAIL
// =====================================================

// Wi-Fi
char ssid[] = "akshay";
char password[] = "11223344";

// Gmail
#define AUTHOR_EMAIL "akshaycm2286@gmail.com"
#define AUTHOR_PASSWORD "vgkw qthn rwtk ijdj"
#define RECIPIENT_EMAIL "harubhyresh@gmail.com"

#define SMTP_HOST "smtp.gmail.com"
#define SMTP_PORT 465

SMTPSession smtp;
Session_Config config;

// Sensors
#define DHTPIN 4
#define DHTTYPE DHT11
#define SOIL_PIN 34

DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);

// Moisture calibration - validate experimentally
const int dryValue = 3000;
const int wetValue = 1200;

// Sensor readings
float temperature = 0;
float humidity = 0;
int cropMoisture = 0;

// Phone temperature setpoint
float targetTemperature = 30.0;
String controlStatus = "Monitoring";

// Crop selection
String selectedCrop = "Rice";

// Timers
unsigned long lastSensorTime = 0;
unsigned long lastEmailTime = 0;
unsigned long lastBlynkAlertTime = 0;

const unsigned long sensorInterval = 2000;
const unsigned long emailInterval = 60000;
const unsigned long alertInterval = 60000;

bool sensorValid = false;

// =====================================================
// BLYNK
// =====================================================

BLYNK_WRITE(V3)
{
  targetTemperature = param.asFloat();

  Serial.print("Target temperature: ");
  Serial.println(targetTemperature);
}

BLYNK_CONNECTED()
{
  Blynk.syncVirtual(V3);
}

// =====================================================
// HTML DASHBOARD
// =====================================================

void handleRoot()
{
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart Crop Monitor</title>

<style>
* { box-sizing: border-box; }

body {
  margin: 0;
  font-family: Arial, sans-serif;
  color: #173d24;
  min-height: 100vh;
  background: linear-gradient(to bottom,
    #bdebf2, #eaf7d8 38%, #9bcf72 65%, #4d9b45);
}

.farm {
  position: fixed;
  bottom: 0;
  left: 0;
  width: 100%;
  height: 35%;
  background:
    repeating-linear-gradient(165deg,
    rgba(40,120,50,.45) 0px,
    rgba(40,120,50,.45) 4px,
    transparent 4px,
    transparent 22px),
    linear-gradient(to top,#195b2a,#63a94f);
  z-index: -1;
}

.container {
  width: 94%;
  max-width: 1250px;
  margin: auto;
  padding: 25px 10px 50px;
}

.header {
  text-align: center;
  margin-bottom: 30px;
  position: relative;
}

.logo { font-size: 60px; }

h1 {
  font-size: 44px;
  margin: 0;
  color: #174d27;
}

.subtitle {
  display: inline-block;
  margin-top: 10px;
  padding: 10px 28px;
  border-radius: 30px;
  background: #c7efa0;
  font-size: 17px;
  font-weight: bold;
}

.connection {
  display: inline-block;
  margin-top: 15px;
  background: #f0ffe1;
  padding: 12px 22px;
  border-radius: 30px;
  color: #176128;
  font-weight: bold;
}

.sensor-grid {
  display: grid;
  grid-template-columns: repeat(3,1fr);
  gap: 24px;
  margin-top: 30px;
}

.card {
  background: rgba(255,255,255,.95);
  border-radius: 25px;
  padding: 28px;
  text-align: center;
  box-shadow: 0 10px 30px rgba(30,70,30,.18);
}

.icon { font-size: 45px; }

.label {
  font-size: 20px;
  font-weight: bold;
  margin-top: 10px;
}

.value {
  font-size: 44px;
  font-weight: 800;
  margin: 10px 0;
}

.temp-value { color: #e5482f; }
.hum-value { color: #1688d8; }
.moist-value { color: #218b3b; }

.status {
  margin-top: 15px;
  padding: 12px;
  border-radius: 12px;
  font-weight: bold;
  background: #dff4d8;
}

.crop-title {
  text-align: center;
  margin-top: 35px;
  color: white;
  font-size: 29px;
  font-weight: bold;
  text-shadow: 1px 2px 4px #333;
}

.crop-grid {
  display: grid;
  grid-template-columns: repeat(5,1fr);
  gap: 16px;
  margin-top: 20px;
}

.crop {
  background: #fffff5;
  border-radius: 20px;
  padding: 20px 10px;
  text-align: center;
  cursor: pointer;
  border: 3px solid transparent;
  box-shadow: 0 8px 20px rgba(0,0,0,.15);
}

.crop.selected {
  border-color: #16833a;
  background: #f1ffe7;
}

.crop-icon { font-size: 45px; }
.crop-name { font-size: 18px; font-weight: bold; }

.message {
  margin: 30px auto;
  max-width: 750px;
  background: #fffff5;
  padding: 20px;
  border-radius: 20px;
  text-align: center;
  font-size: 17px;
  font-weight: bold;
}

.footer {
  margin-top: 35px;
  background: #124c20;
  color: white;
  border-radius: 25px;
  padding: 22px;
  display: flex;
  justify-content: space-around;
  text-align: center;
  font-weight: bold;
}

@media(max-width:800px) {
  h1 { font-size: 32px; }
  .sensor-grid { grid-template-columns: 1fr; }
  .crop-grid { grid-template-columns: repeat(2,1fr); }
  .footer { flex-direction: column; gap: 15px; }
}
</style>
</head>

<body>
<div class="farm"></div>

<div class="container">

<div class="header">
  <div class="logo">🌼</div>
  <h1>Smart Crop Monitor</h1>
  <div class="subtitle">
    Real-time Crop Monitoring for Better Harvest
  </div>
  <div class="connection">🟢 ESP32 Connected</div>
</div>

<div class="sensor-grid">

<div class="card">
  <div class="icon">🌡️</div>
  <div class="label">Temperature</div>
  <div class="value temp-value" id="temp">--</div>
  °C
  <div class="status" id="tempStatus">Monitoring...</div>
</div>

<div class="card">
  <div class="icon">💧</div>
  <div class="label">Humidity</div>
  <div class="value hum-value" id="hum">--</div>
  %
  <div class="status" id="humStatus">Monitoring...</div>
</div>

<div class="card">
  <div class="icon">💦</div>
  <div class="label">Crop Moisture</div>
  <div class="value moist-value" id="moist">--</div>
  %
  <div class="status" id="moistStatus">Monitoring...</div>
</div>

</div>

<div class="crop-title">🌼 Select Crop</div>

<div class="crop-grid">
  <div class="crop selected" onclick="selectCrop('Rice',this)">
    <div class="crop-icon">🌾</div>
    <div class="crop-name">Rice</div>
  </div>
  <div class="crop" onclick="selectCrop('Wheat',this)">
    <div class="crop-icon">🌿</div>
    <div class="crop-name">Wheat</div>
  </div>
  <div class="crop" onclick="selectCrop('Maize',this)">
    <div class="crop-icon">🌽</div>
    <div class="crop-name">Maize</div>
  </div>
  <div class="crop" onclick="selectCrop('Pulses',this)">
    <div class="crop-icon">🫘</div>
    <div class="crop-name">Pulses</div>
  </div>
  <div class="crop" onclick="selectCrop('Vegetables',this)">
    <div class="crop-icon">🥕</div>
    <div class="crop-name">Vegetables</div>
  </div>
</div>

<div class="message">
  🌱 Monitoring storage conditions to identify patterns
  associated with crop deterioration risk.
  <br><br>
  <span id="selectedCrop">Selected Crop: Rice</span>
  <br><br>
  <span id="controlStatus">Temperature control: Monitoring</span>
  <br><br>
  <span id="target">Target temperature: 25 °C</span>
</div>

<div class="footer">
  <div>🌿 Sustainable Farming</div>
  <div>🌼 Healthy Crops</div>
  <div>🌱 Better Harvest</div>
</div>

</div>

<script>
function selectCrop(crop,element) {
  document.querySelectorAll(".crop").forEach(function(item) {
    item.classList.remove("selected");
  });

  element.classList.add("selected");

  document.getElementById("selectedCrop").innerText =
    "Selected Crop: " + crop;

  fetch("/crop?name=" + encodeURIComponent(crop));
}

function updateData() {
  fetch("/data",{cache:"no-store"})
  .then(response => response.json())
  .then(data => {
    document.getElementById("temp").innerText =
      Number(data.temp).toFixed(1);

    document.getElementById("hum").innerText =
      Number(data.hum).toFixed(1);

    document.getElementById("moist").innerText =
      data.moist;

    document.getElementById("target").innerText =
      "Target temperature: " + data.target + " °C";

    document.getElementById("controlStatus").innerText =
      "Temperature control: " + data.control;

    setStatus("tempStatus",
      data.temp >= 20 && data.temp <= 30 ?
      "Suitable for Crop Storage" :
      "Temperature Requires Attention");

    setStatus("humStatus",
      data.hum > 70 ? "High Humidity" : "Suitable Humidity");

    setStatus("moistStatus",
      data.moist > 60 ? "High Crop Moisture" :
      data.moist > 30 ? "Moderate Crop Moisture" :
      "Low Crop Moisture");
  })
  .catch(error => console.log("Connection error",error));
}

function setStatus(id,message) {
  const el = document.getElementById(id);
  el.innerText = message;
  el.style.background =
    message.includes("Attention") ||
    message.includes("High") ? "#fff0c7" : "#dff4d8";
}

setInterval(updateData,2000);
updateData();
</script>

</body>
</html>
)rawliteral";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/html; charset=utf-8", html);
}

// =====================================================
// SENSOR DATA API
// =====================================================

void handleData()
{
  String json = "{";

  json += "\"temp\":" + String(temperature, 1);
  json += ",\"hum\":" + String(humidity, 1);
  json += ",\"moist\":" + String(cropMoisture);
  json += ",\"target\":" + String(targetTemperature, 1);
  json += ",\"control\":\"" + controlStatus + "\"";

  json += "}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

// =====================================================
// CROP SELECTION FROM WEBPAGE
// =====================================================

void handleCrop()
{
  if (server.hasArg("name"))
  {
    String crop = server.arg("name");

    if (crop == "Rice" || crop == "Wheat" ||
        crop == "Maize" || crop == "Pulses" ||
        crop == "Vegetables")
    {
      selectedCrop = crop;
      Serial.println("Selected crop: " + selectedCrop);
    }
  }

  server.send(200, "text/plain", "Crop updated");
}

// =====================================================
// TEMPERATURE STATUS + BLYNK ALERT
// =====================================================

void checkCropConditions()
{
  if (!sensorValid)
  {
    controlStatus = "Sensor Error";
    return;
  }

  if (temperature > targetTemperature + 1.0)
  {
    controlStatus = "Cooling Required";
  }
  else if (temperature < targetTemperature - 1.0)
  {
    controlStatus = "Heating Required";
  }
  else
  {
    controlStatus = "Temperature Normal";
  }

  Blynk.virtualWrite(V3, targetTemperature);
  Blynk.virtualWrite(V4, controlStatus);

  bool abnormal =
    temperature > 30.0 ||
    humidity > 70.0 ||
    cropMoisture > 60;

  if (abnormal &&
      (lastBlynkAlertTime == 0 ||
       millis() - lastBlynkAlertTime >= alertInterval))
  {
    String alertMessage =
      "Crop: " + selectedCrop +
      " | Temperature: " + String(temperature,1) +
      " C | Humidity: " + String(humidity,1) +
      "% | Moisture: " + String(cropMoisture) + "%";

    Blynk.logEvent("crop_alert", alertMessage);

    lastBlynkAlertTime = millis();
  }
}

// =====================================================
// GMAIL ALERT
// =====================================================

void sendEmailAlert(String subject, String messageText)
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Wi-Fi disconnected. Email not sent.");
    return;
  }

  SMTP_Message message;

  message.sender.name = F("Smart Crop Monitor");
  message.sender.email = AUTHOR_EMAIL;
  message.subject = subject.c_str();

  message.addRecipient(F("Admin"), RECIPIENT_EMAIL);

  message.text.content = messageText.c_str();
  message.text.charSet = "utf-8";

  if (!smtp.connect(&config))
  {
    Serial.println("SMTP connection failed: " + smtp.errorReason());
    return;
  }

  if (!MailClient.sendMail(&smtp, &message))
  {
    Serial.println("Email error: " + smtp.errorReason());
  }
  else
  {
    Serial.println("Gmail alert sent successfully!");
  }

  smtp.closeSession();
  smtp.sendingResult.clear();
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
  Serial.begin(115200);

  dht.begin();

  analogReadResolution(12);

  Serial.println();
  Serial.println("SMART CROP MONITOR STARTING");

  // Connect Wi-Fi and Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);

  // Web server routes
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/crop", handleCrop);

  server.begin();

  Serial.println("Web server started");
  Serial.println("Open the ESP32 IP address in your browser");

  // Gmail SMTP configuration
  config.server.host_name = SMTP_HOST;
  config.server.port = SMTP_PORT;

  config.login.email = AUTHOR_EMAIL;
  config.login.password = AUTHOR_PASSWORD;

  config.time.ntp_server = "pool.ntp.org";
  config.time.gmt_offset = 5.5;
  config.time.day_light_offset = 0;
}

// =====================================================
// MAIN LOOP
// =====================================================

void loop()
{
  Blynk.run();
  server.handleClient();

  if (millis() - lastSensorTime >= sensorInterval)
  {
    lastSensorTime = millis();

    // Read DHT11
    float t = dht.readTemperature();
    float h = dht.readHumidity();

    sensorValid = !isnan(t) && !isnan(h);

    if (sensorValid)
    {
      temperature = t;
      humidity = h;
    }

    // Read moisture sensor
    int raw = analogRead(SOIL_PIN);

    cropMoisture = map(raw, dryValue, wetValue, 0, 100);
    cropMoisture = constrain(cropMoisture, 0, 100);

    Serial.printf(
      "Temperature: %.1f C | Humidity: %.1f %% | Moisture: %d %% | Raw: %d\n",
      temperature,
      humidity,
      cropMoisture,
      raw
    );

    // Send sensor readings to Blynk
    if (Blynk.connected() && sensorValid)
    {
      Blynk.virtualWrite(V0, temperature);
      Blynk.virtualWrite(V1, humidity);
      Blynk.virtualWrite(V2, cropMoisture);
    }

    // Update temperature status and send phone notification
    checkCropConditions();

    // Gmail alert
    bool abnormal =
      sensorValid &&
      (temperature > 30.0 ||
       humidity > 70.0 ||
       cropMoisture > 60);

    if (abnormal &&
        (lastEmailTime == 0 ||
         millis() - lastEmailTime >= emailInterval))
    {
      String subject =
        "Smart Crop Monitor: Storage Alert";

      String body =
        "Crop: " + selectedCrop + "\n" +
        "Temperature: " + String(temperature,1) + " C\n" +
        "Humidity: " + String(humidity,1) + " %\n" +
        "Crop Moisture: " + String(cropMoisture) + " %\n" +
        "Target Temperature: " +
        String(targetTemperature,1) + " C\n" +
        "Status: " + controlStatus;

      sendEmailAlert(subject, body);

      lastEmailTime = millis();
    }
  }
}