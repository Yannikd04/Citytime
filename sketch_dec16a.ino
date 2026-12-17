#include <WiFi.h>
#include <WiFiManager.h>
#include <U8g2lib.h>
#include <time.h>

#define PIN_SCL 10
#define PIN_SDA 8

U8G2_SSD1306_64X48_ER_F_SW_I2C u8g2(U8G2_R0, PIN_SCL, PIN_SDA, U8X8_PIN_NONE);

// Name (max. 6 Zeichen) und Zeitzone (POSIX-Format, inkl. Sommerzeit). Maximal 6 Einträge.
struct City { const char* name; const char* tz; };
const City cities[] = {
  {"Berlin", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Rio",  "<-03>3"},
  {"London", "GMT0BST,M3.5.0/1,M10.5.0"},
  {"NYC",    "EST5EDT,M3.2.0,M11.1.0"},
  {"Sydney", "AEST-10AEDT,M10.1.0,M4.1.0/3"},
  {"Tokio",  "JST-9"},
};
const int CITY_COUNT = sizeof(cities) / sizeof(cities[0]);

void showMessage(const char* l1, const char* l2 = "", const char* l3 = "") {
  u8g2.clearBuffer();
  u8g2.drawStr(0, 0, l1);
  u8g2.drawStr(0, 8, l2);
  u8g2.drawStr(0, 16, l3);
  u8g2.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  u8g2.begin();
  u8g2.setFont(u8g2_font_5x8_mf);
  u8g2.setFontPosTop();

  showMessage("WLAN?", "Netz:", "Weltuhr");
  WiFiManager wm;
  wm.setConfigPortalTimeout(180);
  if (!wm.autoConnect("Weltuhr")) {      // öffnet bei Bedarf das Konfigurationsportal
    showMessage("Kein WLAN", "Neustart...");
    delay(3000);
    ESP.restart();
  }

  showMessage("Zeit holen");
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");   // Zeit in UTC holen
  time_t now = 0;
  int tries = 0;
  while (now < 1700000000 && tries < 40) {              // warten bis synchronisiert
    delay(500);
    time(&now);
    tries++;
  }
  if (now < 1700000000) {
    showMessage("NTP-Fehler", "Neustart...");
    delay(3000);
    ESP.restart();
  }
}

void loop() {
  static unsigned long last = 0;
  if (millis() - last < 1000) return;
  last = millis();

  time_t now;
  time(&now);
  u8g2.clearBuffer();

  char buf[20];
  for (int i = 0; i < CITY_COUNT && i < 6; i++) {
    setenv("TZ", cities[i].tz, 1);
    tzset();
    struct tm t;
    localtime_r(&now, &t);
    snprintf(buf, sizeof(buf), "%-6s %02d%c%02d",
             cities[i].name, t.tm_hour, (t.tm_sec % 2) ? ' ' : ':', t.tm_min);
    u8g2.drawStr(0, i * 8, buf);
  }
  u8g2.sendBuffer();
}