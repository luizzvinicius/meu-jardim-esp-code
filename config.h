#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// Estrutura de configuração armazenada na EEPROM
struct IrrigationConfig {
  char scheduleTime[6];        // "HH:MM" formato
  uint8_t weekDays[7];        // 0 ou 1 para cada dia (Segunda=0, Domingo=6)
  uint8_t humidityLimit;      // 0-100
  char zone1Duration[6];      // "MM:SS" formato
  char zone2Duration[6];      // "MM:SS" formato
  uint32_t zone1ShutdownTime; // Unix timestamp para desligar zona 1
  uint32_t zone2ShutdownTime; // Unix timestamp para desligar zona 2
  uint8_t configVersion;      // Versão da configuração (para migração futura)
  bool isValid;               // Flag para validar se a config foi carregada
};

// Endereços na EEPROM
#define EEPROM_CONFIG_START 0
#define EEPROM_SIZE 512

class ConfigManager {
public:
  ConfigManager();
  bool begin();
  bool loadFromEEPROM();
  bool saveToEEPROM();
  void setScheduleTime(const char* time);
  void setWeekDays(const char* weekDays[], int count);
  void setHumidityLimit(uint8_t limit);
  void setZone1Duration(const char* duration);
  void setZone2Duration(const char* duration);
  void setZone1ShutdownTime(uint32_t timestamp);
  void setZone2ShutdownTime(uint32_t timestamp);
  
  IrrigationConfig getConfig() const { return config; }
  const char* getScheduleTime() const { return config.scheduleTime; }
  bool isWeekDayEnabled(int dayIndex) const; // 0=Segunda, 6=Domingo
  uint8_t getHumidityLimit() const { return config.humidityLimit; }
  const char* getZone1Duration() const { return config.zone1Duration; }
  const char* getZone2Duration() const { return config.zone2Duration; }
  uint32_t getZone1ShutdownTime() const { return config.zone1ShutdownTime; }
  uint32_t getZone2ShutdownTime() const { return config.zone2ShutdownTime; }
  
  void printConfig() const;

private:
  IrrigationConfig config;
  void resetConfig();
  int getDayIndex(const char* dayName);
};

#endif



