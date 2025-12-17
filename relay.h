#ifndef RELAY_H
#define RELAY_H

#include <Arduino.h>

// Pinos dos relés (ajuste conforme sua placa)
#define RELAY_ZONE1_PIN 32
#define RELAY_ZONE2_PIN 26

class RelayController {
public:
  RelayController();
  void begin();
  void turnOnZone1();
  void turnOffZone1();
  void turnOnZone2();
  void turnOffZone2();
  void turnOffAll();
  bool isZone1On() const { return zone1State; }
  bool isZone2On() const { return zone2State; }
  void printStatus() const;

private:
  bool zone1State;
  bool zone2State;
};

#endif



