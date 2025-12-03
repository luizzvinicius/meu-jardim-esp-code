#include "relay.h"

RelayController::RelayController() : zone1State(false), zone2State(false) {
}

void RelayController::begin() {
  pinMode(RELAY_ZONE1_PIN, OUTPUT);
  pinMode(RELAY_ZONE2_PIN, OUTPUT);
  turnOffAll();
  Serial.println("✅ Relés inicializados");
}

void RelayController::turnOnZone1() {
  digitalWrite(RELAY_ZONE1_PIN, HIGH);
  zone1State = true;
  Serial.println("🔵 Zona 1 LIGADA");
}

void RelayController::turnOffZone1() {
  digitalWrite(RELAY_ZONE1_PIN, LOW);
  zone1State = false;
  Serial.println("⚪ Zona 1 DESLIGADA");
}

void RelayController::turnOnZone2() {
  digitalWrite(RELAY_ZONE2_PIN, HIGH);
  zone2State = true;
  Serial.println("🟢 Zona 2 LIGADA");
}

void RelayController::turnOffZone2() {
  digitalWrite(RELAY_ZONE2_PIN, LOW);
  zone2State = false;
  Serial.println("⚪ Zona 2 DESLIGADA");
}

void RelayController::turnOffAll() {
  turnOffZone1();
  turnOffZone2();
}

void RelayController::printStatus() const {
  Serial.printf("📊 Status dos Relés: Zona1=%s, Zona2=%s\n", 
                zone1State ? "ON" : "OFF",
                zone2State ? "ON" : "OFF");
}



