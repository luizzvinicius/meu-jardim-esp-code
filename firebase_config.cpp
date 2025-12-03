#include "firebase_config.h"

FirebaseConfigReader::FirebaseConfigReader(FirebaseData* fbdo, ConfigManager* configManager) 
  : fbdo(fbdo), configManager(configManager), firebaseReady(false) {
}

bool FirebaseConfigReader::fetchSchedule() {
  if (!firebaseReady) {
    return false;
  }
  
  if (Firebase.RTDB.getJSON(fbdo, "/config/agendamento")) {
    FirebaseJson json = fbdo->jsonObject();
    FirebaseJsonData jsonData;
    
    if (json.get(jsonData, "time")) {
      String timeStr = jsonData.stringValue;
      configManager->setScheduleTime(timeStr.c_str());
      Serial.printf("Horário: %s\n", timeStr.c_str());
    } else {
      return false;
    }
    
    const char* allDays[] = {"Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado", "Domingo"};
    String weekDaysStrings[7];
    const char* weekDays[7];
    int validCount = 0;
    
    for (int i = 0; i < 7; i++) {
      char path[50];
      snprintf(path, sizeof(path), "weekDays/%s", allDays[i]);
      
      FirebaseJsonData dayData;
      if (json.get(dayData, path)) {
        if (dayData.boolValue || dayData.intValue == 1) {
          weekDaysStrings[validCount] = String(allDays[i]);
          weekDays[validCount] = weekDaysStrings[validCount].c_str();
          validCount++;
        }
      }
    }
    
    if (validCount > 0) {
      configManager->setWeekDays(weekDays, validCount);
      Serial.printf("Dias: ");
      for (int i = 0; i < validCount; i++) {
        Serial.print(weekDays[i]);
        if (i < validCount - 1) Serial.print(", ");
      }
      Serial.println();
    } else {
      return false;
    }
    
    return true;
  } else {
    return false;
  }
}

bool FirebaseConfigReader::fetchHumidityLimit() {
  if (!firebaseReady) {
    return false;
  }
  
  if (Firebase.RTDB.getInt(fbdo, "/config/umidade_limite")) {
    int limit = fbdo->intData();
    if (limit >= 0 && limit <= 100) {
      configManager->setHumidityLimit(limit);
      Serial.printf("Limite umidade: %d%%\n", limit);
      return true;
    }
    return false;
  } else {
    return false;
  }
}

bool FirebaseConfigReader::fetchZones() {
  if (!firebaseReady) {
    return false;
  }
  
  String path1 = "/config/zonas/zona1";
  if (Firebase.RTDB.getString(fbdo, path1)) {
    String zone1 = fbdo->stringData();
    configManager->setZone1Duration(zone1.c_str());
    Serial.printf("Zona 1: %s\n", zone1.c_str());
  } else {
    return false;
  }
  
  String path2 = "/config/zonas/zona2";
  if (Firebase.RTDB.getString(fbdo, path2)) {
    String zone2 = fbdo->stringData();
    configManager->setZone2Duration(zone2.c_str());
    Serial.printf("Zona 2: %s\n", zone2.c_str());
    return true;
  } else {
    return false;
  }
}

bool FirebaseConfigReader::fetchAllConfig() {
  bool scheduleSuccess = fetchSchedule();
  bool humiditySuccess = fetchHumidityLimit();
  bool zonesSuccess = fetchZones();
  
  if (scheduleSuccess || humiditySuccess || zonesSuccess) {
    configManager->saveToEEPROM();
  }
  
  return scheduleSuccess && humiditySuccess && zonesSuccess;
}
