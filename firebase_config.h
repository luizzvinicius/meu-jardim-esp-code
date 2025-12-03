#ifndef FIREBASE_CONFIG_H
#define FIREBASE_CONFIG_H

#include <Arduino.h>
#include <Firebase_ESP_Client.h>
#include "config.h"

class FirebaseConfigReader {
public:
  FirebaseConfigReader(FirebaseData* fbdo, ConfigManager* configManager);
  
  bool fetchSchedule();
  bool fetchHumidityLimit();
  bool fetchZones();
  bool fetchAllConfig();
  
  void setFirebaseReady(bool ready) { firebaseReady = ready; }

private:
  FirebaseData* fbdo;
  ConfigManager* configManager;
  bool firebaseReady;
  
  bool parseTimeString(const char* timeStr, int& hour, int& minute);
  bool parseDurationString(const char* durationStr, int& minutes, int& seconds);
  int getDayIndex(const char* dayName);
};

#endif



