#include <Arduino.h>
#include <WiFi.h>  

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_STA);

  delay(1500);

  Serial.print("Adresse MAC du récepteur : ");

  Serial.println(WiFi.macAddress());
}

void loop() {}