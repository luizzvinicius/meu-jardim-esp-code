#include "irrigation.h"
#include <time.h>

IrrigationScheduler::IrrigationScheduler(ConfigManager* configManager, RelayController* relayController)
  : configManager(configManager), relayController(relayController), 
    irrigating(false), lastCheckTime(0), irrigationStartTime(0) {
}

void IrrigationScheduler::update() {
  unsigned long now = millis();
  
  // Verifica agendamento a cada 10 segundos
  if (now - lastCheckTime >= 10000) {
    lastCheckTime = now;
    
    if (!irrigating) {
      if (checkSchedule()) {
        startIrrigation();
      }
    } else {
      checkZoneShutdown();
    }
  }
  
  // Verifica shutdown das zonas periodicamente quando irrigando
  static unsigned long lastShutdownCheck = 0;
  if (irrigating && (now - lastShutdownCheck >= 1000)) {
    lastShutdownCheck = now;
    checkZoneShutdown();
  }
}

bool IrrigationScheduler::checkSchedule() {
  if (!isScheduledDay()) {
    return false;
  }
  
  if (!isScheduledTime()) {
    return false;
  }
  
  return true;
}

bool IrrigationScheduler::isScheduledDay() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return false;
  }
  
  // tm_wday: 0=Domingo, 1=Segunda, ..., 6=Sábado
  // Nosso índice: 0=Segunda, 6=Domingo
  int dayIndex;
  if (timeinfo.tm_wday == 0) {
    dayIndex = 6; // Domingo
  } else {
    dayIndex = timeinfo.tm_wday - 1; // Segunda=0, Terça=1, etc.
  }
  
  return configManager->isWeekDayEnabled(dayIndex);
}

bool IrrigationScheduler::isScheduledTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return false;
  }
  
  const char* scheduleTime = configManager->getScheduleTime();
  int scheduleHour, scheduleMinute;
  
  // Parse do horário agendado (formato "HH:MM")
  if (sscanf(scheduleTime, "%d:%d", &scheduleHour, &scheduleMinute) != 2) {
    return false;
  }
  
  // Verifica se o horário atual corresponde (com tolerância de 1 minuto)
  int currentHour = timeinfo.tm_hour;
  int currentMinute = timeinfo.tm_min;
  
  if (currentHour == scheduleHour && 
      (currentMinute == scheduleMinute || currentMinute == scheduleMinute + 1)) {
    return true;
  }
  
  return false;
}

void IrrigationScheduler::startIrrigation() {
  irrigating = true;
  irrigationStartTime = millis();
  
  calculateShutdownTimes();
  
  relayController->turnOnZone1();
  relayController->turnOnZone2();
  
  Serial.println("Irrigando - Zona 1: ON, Zona 2: ON");
}

void IrrigationScheduler::stopIrrigation() {
  relayController->turnOffAll();
  irrigating = false;
  
  configManager->setZone1ShutdownTime(0);
  configManager->setZone2ShutdownTime(0);
  configManager->saveToEEPROM();
}

void IrrigationScheduler::checkZoneShutdown() {
  uint32_t currentTime = getCurrentUnixTime();
  
  if (currentTime == 0) {
    return;
  }
  
  uint32_t zone1Shutdown = configManager->getZone1ShutdownTime();
  uint32_t zone2Shutdown = configManager->getZone2ShutdownTime();
  
  if (zone1Shutdown > 0 && currentTime >= zone1Shutdown && relayController->isZone1On()) {
    relayController->turnOffZone1();
    Serial.println("Irrigando - Zona 1: OFF, Zona 2: ON");
  }
  
  if (zone2Shutdown > 0 && currentTime >= zone2Shutdown && relayController->isZone2On()) {
    relayController->turnOffZone2();
    Serial.println("Irrigando - Zona 1: OFF, Zona 2: OFF");
  }
  
  if (!relayController->isZone1On() && !relayController->isZone2On() && irrigating) {
    stopIrrigation();
  }
}

uint32_t IrrigationScheduler::getCurrentUnixTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return 0;
  }
  
  // Converte struct tm para Unix timestamp
  time_t now = mktime(&timeinfo);
  if (now == -1) {
    return 0;
  }
  return (uint32_t)now;
}

uint32_t IrrigationScheduler::parseDurationToSeconds(const char* duration) {
  // Formato esperado: "MM:SS" ou "MM:00"
  int minutes, seconds;
  if (sscanf(duration, "%d:%d", &minutes, &seconds) == 2) {
    return (uint32_t)(minutes * 60 + seconds);
  }
  return 0;
}

void IrrigationScheduler::calculateShutdownTimes() {
  uint32_t currentTime = getCurrentUnixTime();
  
  if (currentTime == 0) {
    return;
  }
  
  const char* zone1Duration = configManager->getZone1Duration();
  uint32_t zone1Seconds = parseDurationToSeconds(zone1Duration);
  if (zone1Seconds > 0) {
    uint32_t zone1Shutdown = currentTime + zone1Seconds;
    configManager->setZone1ShutdownTime(zone1Shutdown);
  }
  
  const char* zone2Duration = configManager->getZone2Duration();
  uint32_t zone2Seconds = parseDurationToSeconds(zone2Duration);
  if (zone2Seconds > 0) {
    uint32_t zone2Shutdown = currentTime + zone2Seconds;
    configManager->setZone2ShutdownTime(zone2Shutdown);
  }
  
  configManager->saveToEEPROM();
}

String IrrigationScheduler::getTimeUntilNextIrrigation() {
  if (!configManager) {
    return "--";
  }
  
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "--";
  }
  
  const char* scheduleTime = configManager->getScheduleTime();
  int scheduleHour, scheduleMinute;
  if (sscanf(scheduleTime, "%d:%d", &scheduleHour, &scheduleMinute) != 2) {
    return "--";
  }
  
  int today = timeinfo.tm_wday;
  int dayIndex = (today == 0) ? 6 : today - 1;
  
  if (!configManager->isWeekDayEnabled(dayIndex)) {
    return "--";
  }
  
  int currentHour = timeinfo.tm_hour;
  int currentMinute = timeinfo.tm_min;
  int currentSecond = timeinfo.tm_sec;
  
  int currentTotalMinutes = currentHour * 60 + currentMinute;
  int scheduleTotalMinutes = scheduleHour * 60 + scheduleMinute;
  
  int minutesUntil = scheduleTotalMinutes - currentTotalMinutes;
  
  if (minutesUntil < 0) {
    return "Hoje passou";
  }
  
  if (minutesUntil == 0 && currentSecond < 60) {
    return "Agora";
  }
  
  int hours = minutesUntil / 60;
  int minutes = minutesUntil % 60;
  
  char buffer[20];
  if (hours > 0) {
    snprintf(buffer, sizeof(buffer), "%dh %dm", hours, minutes);
  } else {
    snprintf(buffer, sizeof(buffer), "%dm", minutes);
  }
  
  return String(buffer);
}

