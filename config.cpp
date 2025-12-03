#include "config.h"
#include <EEPROM.h>

ConfigManager::ConfigManager() {
  resetConfig();
}

bool ConfigManager::begin() {
  EEPROM.begin(EEPROM_SIZE);
  return loadFromEEPROM();
}

bool ConfigManager::loadFromEEPROM() {
  EEPROM.get(EEPROM_CONFIG_START, config);
  
  if (config.configVersion != 1 || !config.isValid) {
    resetConfig();
    return false;
  }
  
  return true;
}

bool ConfigManager::saveToEEPROM() {
  config.configVersion = 1;
  config.isValid = true;
  
  EEPROM.put(EEPROM_CONFIG_START, config);
  return EEPROM.commit();
}

void ConfigManager::setScheduleTime(const char* time) {
  strncpy(config.scheduleTime, time, 5);
  config.scheduleTime[5] = '\0';
}

void ConfigManager::setWeekDays(const char* weekDays[], int count) {
  // Reset todos os dias
  for (int i = 0; i < 7; i++) {
    config.weekDays[i] = 0;
  }
  
  // Ativa os dias especificados
  for (int i = 0; i < count; i++) {
    int dayIndex = getDayIndex(weekDays[i]);
    if (dayIndex >= 0 && dayIndex < 7) {
      config.weekDays[dayIndex] = 1;
    }
  }
}

void ConfigManager::setHumidityLimit(uint8_t limit) {
  config.humidityLimit = limit;
}

void ConfigManager::setZone1Duration(const char* duration) {
  strncpy(config.zone1Duration, duration, 5);
  config.zone1Duration[5] = '\0';
}

void ConfigManager::setZone2Duration(const char* duration) {
  strncpy(config.zone2Duration, duration, 5);
  config.zone2Duration[5] = '\0';
}

void ConfigManager::setZone1ShutdownTime(uint32_t timestamp) {
  config.zone1ShutdownTime = timestamp;
}

void ConfigManager::setZone2ShutdownTime(uint32_t timestamp) {
  config.zone2ShutdownTime = timestamp;
}

bool ConfigManager::isWeekDayEnabled(int dayIndex) const {
  if (dayIndex < 0 || dayIndex >= 7) return false;
  return config.weekDays[dayIndex] == 1;
}

int ConfigManager::getDayIndex(const char* dayName) {
  // Mapeia nomes dos dias para índices (0=Segunda, 6=Domingo)
  if (strcmp(dayName, "Segunda") == 0) return 0;
  if (strcmp(dayName, "Terça") == 0) return 1;
  if (strcmp(dayName, "Quarta") == 0) return 2;
  if (strcmp(dayName, "Quinta") == 0) return 3;
  if (strcmp(dayName, "Sexta") == 0) return 4;
  if (strcmp(dayName, "Sábado") == 0) return 5;
  if (strcmp(dayName, "Domingo") == 0) return 6;
  return -1;
}

void ConfigManager::resetConfig() {
  strcpy(config.scheduleTime, "07:00");
  for (int i = 0; i < 7; i++) {
    config.weekDays[i] = 0;
  }
  config.humidityLimit = 40;
  strcpy(config.zone1Duration, "15:00");
  strcpy(config.zone2Duration, "20:00");
  config.zone1ShutdownTime = 0;
  config.zone2ShutdownTime = 0;
  config.configVersion = 1;
  config.isValid = false;
}

void ConfigManager::printConfig() const {
  Serial.println("📋 Configuração Atual:");
  Serial.printf("  Horário: %s\n", config.scheduleTime);
  
  Serial.print("  Dias da semana: ");
  const char* dayNames[] = {"Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado", "Domingo"};
  bool first = true;
  int enabledCount = 0;
  
  for (int i = 0; i < 7; i++) {
    if (config.weekDays[i] == 1) {
      if (!first) Serial.print(", ");
      Serial.print(dayNames[i]);
      first = false;
      enabledCount++;
    }
  }
  
  if (enabledCount == 0) {
    Serial.print("Nenhum dia configurado");
  }
  Serial.printf(" (%d dia%s ativado%s)\n", enabledCount, enabledCount == 1 ? "" : "s", enabledCount == 1 ? "" : "s");
  
  Serial.printf("  Limite Umidade: %d%%\n", config.humidityLimit);
  Serial.printf("  Zona 1: %s\n", config.zone1Duration);
  Serial.printf("  Zona 2: %s\n", config.zone2Duration);
  if (config.zone1ShutdownTime > 0) {
    Serial.printf("  Zona 1 desliga em: %lu\n", config.zone1ShutdownTime);
  }
  if (config.zone2ShutdownTime > 0) {
    Serial.printf("  Zona 2 desliga em: %lu\n", config.zone2ShutdownTime);
  }
}


