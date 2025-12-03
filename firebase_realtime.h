#ifndef FIREBASE_REALTIME_H
#define FIREBASE_REALTIME_H

#include <Arduino.h>
#include <Firebase_ESP_Client.h>
#include "config.h"

class FirebaseRealtimeListener {
public:
  FirebaseRealtimeListener(ConfigManager* configManager);
  
  void begin();
  void update();
  void setFirebaseReady(bool ready) { firebaseReady = ready; }
  
private:
  ConfigManager* configManager;
  bool firebaseReady;
  
  // Stream handlers - each stream needs its own FirebaseData object
  FirebaseData scheduleStream;
  FirebaseData humidityLimitStream;
  FirebaseData zonesStream;
  
  bool scheduleStreamStarted;
  bool humidityLimitStreamStarted;
  bool zonesStreamStarted;
  
  // Stream processing methods
  void processScheduleStream();
  void processHumidityLimitStream();
  void processZonesStream();
  
  // Parsing helpers
  bool parseTimeString(const char* timeStr, int& hour, int& minute);
  bool parseDurationString(const char* durationStr, int& minutes, int& seconds);
  int getDayIndex(const char* dayName);
};

#endif

