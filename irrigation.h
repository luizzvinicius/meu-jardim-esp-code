#ifndef IRRIGATION_H
#define IRRIGATION_H

#include <Arduino.h>
#include "config.h"
#include "relay.h"

class IrrigationScheduler {
public:
  IrrigationScheduler(ConfigManager* configManager, RelayController* relayController);
  
  void update();
  bool checkSchedule();
  void startIrrigation();
  void stopIrrigation();
  void checkZoneShutdown();
  bool isIrrigating() const { return irrigating; }
  String getTimeUntilNextIrrigation();
  
private:
  ConfigManager* configManager;
  RelayController* relayController;
  bool irrigating;
  unsigned long lastCheckTime;
  unsigned long irrigationStartTime;
  
  bool isScheduledDay();
  bool isScheduledTime();
  uint32_t getCurrentUnixTime();
  uint32_t parseDurationToSeconds(const char* duration);
  void calculateShutdownTimes();
};

#endif


