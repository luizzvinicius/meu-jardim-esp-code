#include "firebase_realtime.h"

FirebaseRealtimeListener::FirebaseRealtimeListener(ConfigManager* configManager)
  : configManager(configManager), firebaseReady(false),
    scheduleStreamStarted(false), humidityLimitStreamStarted(false), zonesStreamStarted(false) {
}

void FirebaseRealtimeListener::begin() {
  // Streams will be started in update() when Firebase is ready
}

void FirebaseRealtimeListener::update() {
  if (!firebaseReady) {
    // Reset stream flags if Firebase is not ready
    if (scheduleStreamStarted || humidityLimitStreamStarted || zonesStreamStarted) {
      scheduleStreamStarted = false;
      humidityLimitStreamStarted = false;
      zonesStreamStarted = false;
    }
    return;
  }
  
  // Start streams if not already started
  if (!scheduleStreamStarted) {
    if (Firebase.RTDB.beginStream(&scheduleStream, "/config/agendamento")) {
      scheduleStreamStarted = true;
      Serial.println("✅ Stream de agendamento iniciado");
    } else {
      Serial.printf("❌ Falha ao iniciar stream de agendamento: %s\n", scheduleStream.errorReason().c_str());
    }
  }
  
  if (!humidityLimitStreamStarted) {
    if (Firebase.RTDB.beginStream(&humidityLimitStream, "/config/umidade_limite")) {
      humidityLimitStreamStarted = true;
      Serial.println("✅ Stream de limite de umidade iniciado");
    } else {
      Serial.printf("❌ Falha ao iniciar stream de limite de umidade: %s\n", humidityLimitStream.errorReason().c_str());
    }
  }
  
  if (!zonesStreamStarted) {
    if (Firebase.RTDB.beginStream(&zonesStream, "/config/zonas")) {
      zonesStreamStarted = true;
      Serial.println("✅ Stream de zonas iniciado");
    } else {
      Serial.printf("❌ Falha ao iniciar stream de zonas: %s\n", zonesStream.errorReason().c_str());
    }
  }
  
  // Process streams
  if (scheduleStreamStarted) {
    processScheduleStream();
  }
  
  if (humidityLimitStreamStarted) {
    processHumidityLimitStream();
  }
  
  if (zonesStreamStarted) {
    processZonesStream();
  }
}

void FirebaseRealtimeListener::processScheduleStream() {
  if (Firebase.RTDB.readStream(&scheduleStream)) {
    if (scheduleStream.streamAvailable()) {
      Serial.println("📥 Atualização recebida: Agendamento");
      
      FirebaseJson json = scheduleStream.jsonObject();
      FirebaseJsonData jsonData;
      
      // Processa horário
      if (json.get(jsonData, "time")) {
        String timeStr = jsonData.stringValue;
        configManager->setScheduleTime(timeStr.c_str());
        Serial.printf("  ⏰ Horário atualizado: %s\n", timeStr.c_str());
      }
      
      // Processa dias da semana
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
        Serial.printf("  📅 Dias atualizados: ");
        for (int i = 0; i < validCount; i++) {
          Serial.print(weekDays[i]);
          if (i < validCount - 1) Serial.print(", ");
        }
        Serial.println();
      }
      
      configManager->saveToEEPROM();
      Serial.println("  💾 Configuração salva na EEPROM");
    }
  } else {
    if (scheduleStream.streamTimeout()) {
      Serial.println("⚠️ Stream de agendamento: timeout - reconectando...");
      scheduleStreamStarted = false;
    } else {
      Serial.printf("⚠️ Stream de agendamento: erro - reconectando... (%s)\n", scheduleStream.errorReason().c_str());
      scheduleStreamStarted = false;
    }
  }
}

void FirebaseRealtimeListener::processHumidityLimitStream() {
  if (Firebase.RTDB.readStream(&humidityLimitStream)) {
    if (humidityLimitStream.streamAvailable()) {
      Serial.println("📥 Atualização recebida: Limite de Umidade");
      
      int limit = humidityLimitStream.intData();
      if (limit >= 0 && limit <= 100) {
        configManager->setHumidityLimit(limit);
        configManager->saveToEEPROM();
        Serial.printf("  💧 Limite de umidade atualizado: %d%%\n", limit);
        Serial.println("  💾 Configuração salva na EEPROM");
      } else {
        Serial.printf("  ⚠️ Valor inválido recebido: %d (deve estar entre 0-100)\n", limit);
      }
    }
  } else {
    if (humidityLimitStream.streamTimeout()) {
      Serial.println("⚠️ Stream de limite de umidade: timeout - reconectando...");
      humidityLimitStreamStarted = false;
    } else {
      Serial.printf("⚠️ Stream de limite de umidade: erro - reconectando... (%s)\n", humidityLimitStream.errorReason().c_str());
      humidityLimitStreamStarted = false;
    }
  }
}

void FirebaseRealtimeListener::processZonesStream() {
  if (Firebase.RTDB.readStream(&zonesStream)) {
    if (zonesStream.streamAvailable()) {
      Serial.println("📥 Atualização recebida: Zonas");
      
      FirebaseJson json = zonesStream.jsonObject();
      FirebaseJsonData jsonData;
      
      bool updated = false;
      
      // Processa Zona 1
      if (json.get(jsonData, "zona1")) {
        String zone1 = jsonData.stringValue;
        configManager->setZone1Duration(zone1.c_str());
        Serial.printf("  🌱 Zona 1 atualizada: %s\n", zone1.c_str());
        updated = true;
      }
      
      // Processa Zona 2
      if (json.get(jsonData, "zona2")) {
        String zone2 = jsonData.stringValue;
        configManager->setZone2Duration(zone2.c_str());
        Serial.printf("  🌱 Zona 2 atualizada: %s\n", zone2.c_str());
        updated = true;
      }
      
      if (updated) {
        configManager->saveToEEPROM();
        Serial.println("  💾 Configuração salva na EEPROM");
      }
    }
  } else {
    if (zonesStream.streamTimeout()) {
      Serial.println("⚠️ Stream de zonas: timeout - reconectando...");
      zonesStreamStarted = false;
    } else {
      Serial.printf("⚠️ Stream de zonas: erro - reconectando... (%s)\n", zonesStream.errorReason().c_str());
      zonesStreamStarted = false;
    }
  }
}

bool FirebaseRealtimeListener::parseTimeString(const char* timeStr, int& hour, int& minute) {
  return sscanf(timeStr, "%d:%d", &hour, &minute) == 2;
}

bool FirebaseRealtimeListener::parseDurationString(const char* durationStr, int& minutes, int& seconds) {
  return sscanf(durationStr, "%d:%d", &minutes, &seconds) == 2;
}

int FirebaseRealtimeListener::getDayIndex(const char* dayName) {
  if (strcmp(dayName, "Segunda") == 0) return 0;
  if (strcmp(dayName, "Terça") == 0) return 1;
  if (strcmp(dayName, "Quarta") == 0) return 2;
  if (strcmp(dayName, "Quinta") == 0) return 3;
  if (strcmp(dayName, "Sexta") == 0) return 4;
  if (strcmp(dayName, "Sábado") == 0) return 5;
  if (strcmp(dayName, "Domingo") == 0) return 6;
  return -1;
}

