/*
  IniK-Box - Messwerte auf dem Display und auf einer eigenen Webseite
  Informatik im Kontext, WiSe 26/27

  Hardware: Carenuity C3 Mini auf der Platine IniK-Box v1.3
  In der Arduino IDE als Board "LOLIN C3 MINI" auswaehlen.

  Pin         Funktion
  ----------  ------------------------------------------
  GPIO 4      Taster Schwarz (weiter)
  GPIO 5      Taster Rot (zurueck)
  GPIO 8      SDA (I2C) - Sensor und Display
  GPIO 10     SCL (I2C) - Sensor und Display
*/

#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten

const int TASTER_SCHWARZ = 4;
const int TASTER_ROT     = 5;
int menuIndex = 0;
String nachricht = "Keine Nachricht";

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte
float druck      = 0;        // Hektopascal

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;   // alle 2 Sekunden messen

// ---------- Eingabe ----------
void messen() {
  sensors_event_t f, t;
  aht.getEvent(&f, &t);
  feuchte = f.relative_humidity;

  float bmpTemp = bmp.readTemperature();
  if (isnan(bmpTemp)) {
    temperatur = t.temperature;
  } else {
    temperatur = bmpTemp;
  }

  druck = bmp.readPressure() / 100.0;
}

// ---------- Ausgabe 1: Display ----------
void zeigeAufDisplay() {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);

  if (menuIndex == 0) {
    display.setCursor(0, 12);
    display.print("Temp:");
    display.setCursor(0, 26);
    display.print(temperatur, 1);
    display.print(" C");
  } else if (menuIndex == 1) {
    display.setCursor(0, 12);
    display.print("Feuchte:");
    display.setCursor(0, 26);
    display.print(feuchte, 1);
    display.print(" %");
  } else if (menuIndex == 2) {
    display.setCursor(0, 12);
    display.print("Druck:");
    display.setCursor(0, 26);
    if (isnan(druck)) {
      display.print("--- hPa");
    } else {
      display.print(druck, 0);
      display.print(" hPa");
    }
  } else {
    display.setCursor(0, 10);
    display.print("Nachricht:");
    display.setCursor(0, 20);
    display.print(nachricht.substring(0, 10));
    display.setCursor(0, 30);
    display.print(nachricht.substring(10, 20));
    display.setCursor(0, 40);
    display.print(nachricht.substring(20, 30));
    display.setCursor(0, 48);
    display.print(nachricht.substring(30, 40));
  }


  if (menuIndex != 3) {
    display.setFont(u8g2_font_4x6_tf);   
    display.setCursor(0, 46);
    if (WiFi.status() == WL_CONNECTED) {
      display.print(WiFi.localIP());
    } else {
      display.print("kein WLAN");
    }
  }

  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite ----------
// Wird jedes Mal aufgerufen, wenn ein Browser die Adresse der Box oeffnet.
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<meta http-equiv='refresh' content='10'>"; 
  seite += "<title>IniK Box von Andre</title></head><body>";
  seite += "<h1>IniK Box von Andre</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Luftfeuchte: " + String(feuchte, 1) + " %</p>";
  seite += "<p>Luftdruck: " + String(druck, 1) + " hPa</p>";
  seite += "<p>Aktuelle Nachricht: " + nachricht + "</p>";   
  seite += "<p><a href='/weiter'>Weiter</a> | <a href='/start'>Start</a> | <a href='/ueber'>Über diese Box</a></p>";
  seite += "<form action='/nachricht' method='post'><input name='text' maxlength='40'><button>Senden</button></form>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}
void sendeUeber() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>Über diese Box</title></head><body>";
  seite += R"(
    <h1>Über diese Box</h1>
    <h2>Steckbrief</h2>
    <p>
      Das Problem ist, dass in meiner WG zu selten gelüftet wird (Zumindest von den Mitbewohnern). Dadurch wird die Luft stickig und man kann sich dadurch schlecht konzentrieren.

Wenn man jedoch öfters lüften würde, dann würden alle Mitbewohner von einem besseren Raumklima profitieren. 

Die Box würde regelmäßig den CO2-Gehalt messen und einen automatischen Lüftungsalarm abgeben. Der Unterschied zur Kaufhaus-Wetterstation ist, dass sie individuell anpassbar und erweiterbar ist.
    </p>
    <h2>Ziele</h2>
    <ul>
      <li>Temperatur, Luftfeuchte &amp; Luftdruck regelmäßig messen und anzeigen</li>
      <li>Werte über das WLAN auf einer eigenen Webseite abrufbar machen</li>
      <li>Optische Warnung über die eingebaute RGB-LED, sobald gelüftet werden soll</li>
      <li>CO2-Gehalt / verbrauchte Raumluft direkt messen (mit zusätzlichem CO2-Sensor)</li>
      <li>Akustischer Alarm bei schlechter Luft (damit man nicht aufs Display schauen muss)</li>
    </ul>
    <p><a href='/'>Zurück zu den Messwerten</a></p>
  )";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}

void schalteWeiter() {
  menuIndex = (menuIndex + 1) % 4;
  zeigeAufDisplay();
  sendeSeite();
}

void schalteStart() {
  menuIndex = 0;
  zeigeAufDisplay();
  sendeSeite();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);

  pinMode(TASTER_SCHWARZ, INPUT_PULLUP);
  pinMode(TASTER_ROT, INPUT_PULLUP);

  display.begin();
  display.enableUTF8Print();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 14);
  display.print("IniK Box");
  display.setCursor(0, 28);
  display.print("von Andre");
  display.sendBuffer();
  delay(2000);

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x77)");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WLAN_NAME, WLAN_PASSWORT);
  // Verbindet sich deine Box nicht, entferne die beiden // vor der
  // naechsten Zeile. Sie senkt die Sendeleistung; bei manchen C3-Mini-
  // Platinen klappt die Verbindung erst dann.
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  Serial.print("Verbinde mit ");
  Serial.println(WLAN_NAME);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Keine Verbindung - WLAN-Name und Passwort in zugangsdaten.h pruefen");
  }

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);   // Adresse "/" -> Funktion sendeSeite
  server.on("/weiter", schalteWeiter);
  server.on("/start", schalteStart);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.on("/ueber", sendeUeber);
  server.begin();

  messen();
  zeigeAufDisplay();
}

void loop() {
  server.handleClient();        // Hat ein Browser angefragt? Dann antworten.

  if (digitalRead(TASTER_SCHWARZ) == LOW) {
    menuIndex = (menuIndex + 1) % 4;
    zeigeAufDisplay();
    delay(200);
  }

  if (digitalRead(TASTER_ROT) == LOW) {
    menuIndex = 0;
    zeigeAufDisplay();
    delay(200);
  }

  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeAufDisplay();
  }
}
void nimmNachricht() {
  nachricht = server.arg("text");
  menuIndex = 3;
  zeigeAufDisplay();
  server.sendHeader("Location", "/");
  server.send(303);
}
