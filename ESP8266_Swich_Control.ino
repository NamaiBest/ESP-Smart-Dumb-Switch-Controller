#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>
#include <time.h>

// ---------------- USER CONFIG ----------------
const char* ssid     = "***";
const char* password = "***";

// Timezone: India (UTC +5:30)
const long gmtOffset_sec      = 5 * 3600 + 30 * 60;
const int  daylightOffset_sec = 0;
const char* ntpServer         = "pool.ntp.org";

// Servo pin (D0 = GPIO16)
#define SERVO_PIN 16

// Default alarm: 09:15 AM
int alarmHour   = 9;
int alarmMinute = 15;

// ---------------- GLOBALS ----------------
ESP8266WebServer server(80);
Servo myServo;

bool timeSynced     = false;
int  lastTriggerDay = -1;   // day of year when alarm last fired

// ---------------- HELPER FUNCTIONS ----------------

void triggerServo() {
  Serial.println("Alarm time reached. Triggering servo...");

  if (!myServo.attached()) {
    myServo.attach(SERVO_PIN);
  }

  myServo.write(0);
  delay(2000);
  myServo.write(140);
  delay(500);
  myServo.write(0);
  delay(2000);

  myServo.detach();
}

void updateTimeSyncStatus() {
  time_t now = time(nullptr);
  if (now > 8 * 3600 * 24) {
    if (!timeSynced) {
      Serial.println("Time sync confirmed.");
    }
    timeSynced = true;
  }
}

String twoDigits(int x) {
  if (x < 10) return "0" + String(x);
  return String(x);
}

String getTimeUntilNextAlarm() {
  if (!timeSynced) return "Waiting for time sync";

  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);

  struct tm alarmTm = timeinfo;
  alarmTm.tm_hour = alarmHour;
  alarmTm.tm_min  = alarmMinute;
  alarmTm.tm_sec  = 0;

  time_t alarmEpoch = mktime(&alarmTm);

  // If today's alarm time has already passed, schedule for tomorrow
  if (alarmEpoch <= now) {
    alarmEpoch += 24 * 3600;
  }

  long diff   = alarmEpoch - now;
  int hours   = diff / 3600;
  int minutes = (diff % 3600) / 60;

  String s = String(hours) + " hour";
  if (hours != 1) s += "s";
  s += " " + String(minutes) + " minute";
  if (minutes != 1) s += "s";

  return s;
}

String getAlarmTimeString() {
  return twoDigits(alarmHour) + ":" + twoDigits(alarmMinute);
}

// ---------------- WEB HANDLERS ----------------

void handleRoot() {
  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);

  bool localTimeSynced = timeSynced;

  String page = "";
  page += "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  page += "<meta name='viewport' content='width=device-width,initial-scale=1.0'>";
  page += "<title>ESP8266 Alarm</title>";
  page += "<style>";
  page += "body{margin:0;padding:16px;font-family:-apple-system,system-ui,Segoe UI,Roboto,sans-serif;background:#020617;color:#e5e7eb;}";
  page += ".wrap{max-width:420px;margin:0 auto;}";
  page += "h1{font-size:1.3rem;margin:0 0 8px 0;}";
  page += ".card{background:#020617;border-radius:14px;border:1px solid #1f2937;box-shadow:0 12px 30px rgba(0,0,0,0.55);padding:16px;margin-bottom:16px;}";
  page += ".label{font-size:0.8rem;text-transform:uppercase;letter-spacing:0.08em;color:#9ca3af;margin-bottom:4px;}";
  page += ".time-main{font-size:2rem;font-weight:600;}";
  page += ".pill{display:inline-block;padding:4px 10px;border-radius:999px;background:#111827;font-size:0.8rem;margin-top:4px;color:#9ca3af;}";
  page += "form{margin-top:8px;}";
  page += "label{display:block;font-size:0.85rem;margin-top:8px;margin-bottom:4px;color:#d1d5db;}";
  page += "input[type='time']{width:100%;padding:10px 12px;border-radius:10px;border:1px solid #374151;background:#020617;color:#e5e7eb;font-size:1rem;box-sizing:border-box;}";
  page += "input[type='submit']{margin-top:12px;width:100%;padding:10px;border:none;border-radius:999px;background:#22c55e;color:#022c22;font-size:1rem;font-weight:600;}";
  page += "input[type='submit']:active{transform:scale(0.98);}";
  page += ".btn-secondary{margin-top:8px;width:100%;padding:10px;border:none;border-radius:999px;background:#111827;color:#e5e7eb;font-size:0.95rem;font-weight:500;}";
  page += ".btn-secondary:active{transform:scale(0.98);}";
  page += ".footer{margin-top:12px;font-size:0.8rem;color:#6b7280;text-align:center;}";
  page += "a{color:#38bdf8;text-decoration:none;}";
  page += "a:active{opacity:0.7;}";
  page += "</style>";

  // Conditional auto refresh: only while time is not synced
  page += "<script>";
  page += "var synced=";
  page += localTimeSynced ? "true" : "false";
  page += ";";
  page += "if(!synced){setTimeout(function(){location.reload();},5000);}";  // refresh every 5 s until synced
  page += "</script>";

  page += "</head><body><div class='wrap'>";

  page += "<div class='card'>";
  page += "<h1>Bedside Alarm</h1>";
  page += "<div class='pill'>ESP8266 Wi Fi alarm switch</div>";
  page += "</div>";

  page += "<div class='card'>";
  page += "<div class='label'>Current time</div>";
  if (localTimeSynced) {
    page += "<div class='time-main'>";
    page += twoDigits(timeinfo.tm_hour);
    page += ":";
    page += twoDigits(timeinfo.tm_min);
    page += "</div>";
    page += "<div style='font-size:0.85rem;color:#9ca3af;margin-top:4px;'>Seconds ";
    page += twoDigits(timeinfo.tm_sec);
    page += "</div>";
  } else {
    page += "<div style='color:#fbbf24;font-size:0.9rem;'>Time not synced yet. Page will refresh until it locks on.</div>";
  }
  page += "</div>";

  page += "<div class='card'>";
  page += "<div class='label'>Alarm</div>";
  page += "<div style='font-size:1.4rem;font-weight:600;'>";
  page += getAlarmTimeString();
  page += "</div>";
  if (localTimeSynced) {
    page += "<div style='margin-top:6px;font-size:0.9rem;'>Next trigger in ";
    page += getTimeUntilNextAlarm();
    page += "</div>";
  } else {
    page += "<div style='margin-top:6px;font-size:0.9rem;color:#9ca3af;'>Next trigger will show after time sync.</div>";
  }

  // form with mobile friendly time input
  page += "<form action='/set' method='GET'>";
  page += "<label for='time'>Set alarm time</label>";
  page += "<input type='time' id='time' name='time' value='";
  page += getAlarmTimeString();
  page += "' required>";
  page += "<input type='submit' value='Save alarm'>";
  page += "</form>";

  // manual test button
  page += "<form action='/test' method='GET'>";
  page += "<button class='btn-secondary' type='submit'>Test servo now</button>";
  page += "</form>";

  page += "</div>";

  page += "<div class='footer'>";
  page += "Device IP: ";
  page += WiFi.localIP().toString();
  page += "<br><span style='color:#4b5563;'>Alarm drives servo on D0 (GPIO16).</span>";
  page += "</div>";

  page += "</div></body></html>";

  server.send(200, "text/html", page);
}

void handleSetAlarm() {
  // Handler expects a "time" parameter like "09:15"
  if (server.hasArg("time")) {
    String t = server.arg("time"); // format HH:MM (24-hour)
    int sepIndex = t.indexOf(':');

    if (sepIndex > 0) {
      int h = t.substring(0, sepIndex).toInt();
      int m = t.substring(sepIndex + 1).toInt();

      h = constrain(h, 0, 23);
      m = constrain(m, 0, 59);

      alarmHour   = h;
      alarmMinute = m;

      Serial.printf("Alarm updated to %02d:%02d\n", alarmHour, alarmMinute);
    }

    String page = "";
    page += "<!DOCTYPE html><html><head><meta charset='utf-8'>";
    page += "<meta name='viewport' content='width=device-width,initial-scale=1.0'>";
    page += "<title>Alarm updated</title>";
    page += "<style>";
    page += "body{margin:0;padding:16px;font-family:-apple-system,system-ui,Segoe UI,Roboto,sans-serif;background:#020617;color:#e5e7eb;}";
    page += ".card{max-width:420px;margin:40px auto;padding:16px;border-radius:14px;background:#020617;border:1px solid #1f2937;box-shadow:0 12px 30px rgba(0,0,0,0.55);}";
    page += "h1{font-size:1.2rem;margin:0 0 10px 0;}";
    page += "a{color:#38bdf8;text-decoration:none;font-weight:500;}";
    page += "a:active{opacity:0.7;}";
    page += "</style>";
    page += "</head><body><div class='card'>";
    page += "<h1>Alarm updated</h1>";
    page += "<p>New alarm time is <b>";
    page += getAlarmTimeString();
    page += "</b>.</p>";
    if (timeSynced) {
      page += "<p>Next trigger in ";
      page += getTimeUntilNextAlarm();
      page += ".</p>";
    }
    page += "<p><a href='/'>Back to main screen</a></p>";
    page += "</div></body></html>";

    server.send(200, "text/html", page);
  } else {
    server.send(400, "text/plain", "Missing time parameter.");
  }
}

void handleTest() {
  Serial.println("Manual test requested from web UI.");
  triggerServo();

  String page = "";
  page += "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  page += "<meta name='viewport' content='width=device-width,initial-scale=1.0'>";
  page += "<title>Servo test</title>";
  page += "<style>";
  page += "body{margin:0;padding:16px;font-family:-apple-system,system-ui,Segoe UI,Roboto,sans-serif;background:#020617;color:#e5e7eb;}";
  page += ".card{max-width:420px;margin:40px auto;padding:16px;border-radius:14px;background:#020617;border:1px solid #1f2937;box-shadow:0 12px 30px rgba(0,0,0,0.55);}";
  page += "h1{font-size:1.2rem;margin:0 0 10px 0;}";
  page += "a{color:#38bdf8;text-decoration:none;font-weight:500;}";
  page += "a:active{opacity:0.7;}";
  page += "</style>";
  page += "</head><body><div class='card'>";
  page += "<h1>Servo test triggered</h1>";
  page += "<p>The servo just ran the alarm motion.</p>";
  page += "<p><a href='/'>Back to main screen</a></p>";
  page += "</div></body></html>";

  server.send(200, "text/html", page);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

// ---------------- SETUP ----------------

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("ESP8266 Alarm Clock starting...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Connected to Wi-Fi!");
  Serial.print("Device IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.println();
  Serial.print("Access the web portal at: http://");
  Serial.println(WiFi.localIP());
  Serial.println("-----------------------------------------");

  // NTP time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  Serial.println("Syncing NTP time...");
  delay(2000);
  updateTimeSyncStatus();
  if (timeSynced) {
    Serial.println("Time synced successfully.");
  } else {
    Serial.println("Time not yet synced, will update soon.");
  }

  // Initialize servo once to known position
  myServo.attach(SERVO_PIN);
  myServo.write(0);
  delay(500);
  myServo.detach();

  // Web server routes
  server.on("/", handleRoot);
  server.on("/set", handleSetAlarm);
  server.on("/test", handleTest);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.println("Web server started on port 80");
  Serial.println("-----------------------------------------");
  Serial.println("Open your browser and go to the address above.");
}

// ---------------- LOOP ----------------

void loop() {
  server.handleClient();
  updateTimeSyncStatus();

  // Do nothing until time is synced
  if (!timeSynced) return;

  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);

  int currentHour   = timeinfo.tm_hour;
  int currentMinute = timeinfo.tm_min;
  int currentSecond = timeinfo.tm_sec;
  int currentDay    = timeinfo.tm_yday;

  // Trigger once per day at alarm time, small 3 second window
  if (currentHour == alarmHour &&
      currentMinute == alarmMinute &&
      currentSecond >= 0 && currentSecond <= 3) {

    if (lastTriggerDay != currentDay) {
      lastTriggerDay = currentDay;
      triggerServo();
    }
  }

  delay(200);
}