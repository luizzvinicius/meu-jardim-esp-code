#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>

#if defined(ESP32)
  #include <time.h>
  #include <sys/time.h>
#else
  #error "This code is for ESP32 only"
#endif

// Módulos do sistema de irrigação
#include "config.h"
#include "firebase_config.h"
#include "firebase_realtime.h"
#include "relay.h"
#include "irrigation.h"

// ============================================
// CONFIGURAÇÕES SENSÍVEIS
// ============================================
// As credenciais estão em secrets.h (não commitado)
// Copie secrets.h.example para secrets.h e preencha com suas credenciais
#include "secrets.h"

// ============================================
// CONFIGURAÇÕES
// ============================================

// --- Configurações do Sensor ---
#define PINO_SENSOR 33
#define VALOR_SECO 4095
#define VALOR_MOLHADO 1400

// --- Configurações de Tempo (NTP) ---
#define NTP_SERVER "pool.ntp.org"
#define GMT_OFFSET_SEC -10800  // UTC-3 (Brasil) = -3 * 3600
#define DAYLIGHT_OFFSET_SEC 0  // Brasil não usa horário de verão

// ============================================
// FIREBASE VARIABLES
// ============================================

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ============================================
// SISTEMA DE IRRIGAÇÃO - INSTÂNCIAS
// ============================================

ConfigManager configManager;
FirebaseConfigReader firebaseConfigReader(&fbdo, &configManager);
FirebaseRealtimeListener firebaseRealtimeListener(&configManager);
RelayController relayController;
IrrigationScheduler irrigationScheduler(&configManager, &relayController);

// ============================================
// VARIÁVEIS GLOBAIS
// ============================================

unsigned long lastSensorUpdate = 0;
const unsigned long SENSOR_UPDATE_INTERVAL = 5000; // 5 segundos

// ============================================
// FUNÇÕES WIFI
// ============================================

bool connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(300);
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi: Conectado");
    return true;
  }
  
  Serial.println("WiFi: Desconectado");
  Serial.print(WIFI_SSID);
  return false;
}

bool isWiFiConnected() {
  return WiFi.status() == WL_CONNECTED;
}

// ============================================
// FUNÇÕES DE TEMPO
// ============================================

void initTime() {
  #if defined(ESP32)
    configTzTime("BRT3", NTP_SERVER);
    
    struct tm timeinfo;
    int attempts = 0;
    while (!getLocalTime(&timeinfo) && attempts < 20) {
      delay(500);
      attempts++;
    }
  #else
    #error "This code is for ESP32 only"
  #endif
}

String getCurrentTimestamp() {
  #if defined(ESP32)
    struct tm timeinfo;
    
    // Tenta obter o horário local, com timeout
    int attempts = 0;
    while (!getLocalTime(&timeinfo) && attempts < 10) {
      delay(100);
      attempts++;
    }
    
    if (!getLocalTime(&timeinfo)) {
      Serial.println("⚠️ Aviso: Falha ao obter horário local para timestamp");
      return "";
    }
  
    char buffer[30];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02dT%02d:%02d:%02dZ",
             timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
             timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    return String(buffer);
  #else
    return "";
  #endif
}

String getCurrentTime() {
  #if defined(ESP32)
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
    return "";
  }
  
  char buffer[6];
    snprintf(buffer, sizeof(buffer), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
    return String(buffer);
  #else
    return "";
  #endif
}

String getCurrentDateTime() {
  #if defined(ESP32)
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
    return "";
  }
  
  char buffer[30];
  snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d",
           timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday,
           timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
    return String(buffer);
  #else
    return "";
  #endif
}

// ============================================
// FUNÇÕES DO SENSOR
// ============================================

int readHumiditySensor() {
  return analogRead(PINO_SENSOR);
}

int calculateHumidityPercentage(int rawValue) {
  int percentage = map(rawValue, VALOR_SECO, VALOR_MOLHADO, 0, 100);
  return constrain(percentage, 0, 100);
}

// ============================================
// FUNÇÕES FIREBASE
// ============================================

bool initFirebase() {
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  
  if (Firebase.signUp(&config, &auth, "", "")) {
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);
    Serial.println("Firebase: Conectado");
    return true;
  } else {
    Serial.println("Firebase: Desconectado");
    return false;
  }
}

bool isFirebaseReady() {
  return Firebase.ready();
}

void updateHumiditySensor(int porcentagem) {
  if (isFirebaseReady()) {
    String timestamp = getCurrentTimestamp();
    
    if (timestamp.length() == 0) {
      return;
    }
    
    FirebaseJson json;
    json.set("value", porcentagem);
    json.set("updatedAt", timestamp);
    
    Firebase.RTDB.setJSON(&fbdo, "/sensores/umidade_solo", &json);
  }
}

void updateIrrigationStatus() {
  if (!isFirebaseReady()) {
    return;
  }
  
  bool isActive = irrigationScheduler.isIrrigating();
  
  if (isActive) {
    uint32_t currentTime = 0;
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      time_t now = mktime(&timeinfo);
      if (now != -1) {
        currentTime = (uint32_t)now;
      }
    }
    
    if (currentTime == 0) {
      return;
    }
    
    uint32_t zone1Shutdown = configManager.getZone1ShutdownTime();
    uint32_t zone2Shutdown = configManager.getZone2ShutdownTime();
    
    FirebaseJson json;
    json.set("isActive", true);
    json.set("startTime", currentTime);
    
    if (zone1Shutdown > 0) {
      json.set("zone1EndTime", zone1Shutdown);
    }
    if (zone2Shutdown > 0) {
      json.set("zone2EndTime", zone2Shutdown);
    }
    
    Firebase.RTDB.setJSON(&fbdo, "/irrigation/status", &json);
  } else {
    // Clear irrigation status when not active
    FirebaseJson json;
    json.set("isActive", false);
    Firebase.RTDB.setJSON(&fbdo, "/irrigation/status", &json);
  }
}

// ============================================
// FUNÇÕES DE INICIALIZAÇÃO DO SISTEMA
// ============================================

void checkActiveZonesOnStartup() {
  uint32_t currentTime = 0;
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    time_t now = mktime(&timeinfo);
    if (now != -1) {
      currentTime = (uint32_t)now;
    }
  }
  
  if (currentTime == 0) {
    relayController.turnOffAll();
    configManager.setZone1ShutdownTime(0);
    configManager.setZone2ShutdownTime(0);
    configManager.saveToEEPROM();
    return;
  }
  
  uint32_t zone1Shutdown = configManager.getZone1ShutdownTime();
  uint32_t zone2Shutdown = configManager.getZone2ShutdownTime();
  
  bool needToShutdown = false;
  
  if (zone1Shutdown > 0) {
    if (currentTime >= zone1Shutdown) {
      relayController.turnOffZone1();
      configManager.setZone1ShutdownTime(0);
      needToShutdown = true;
    } else {
      relayController.turnOnZone1();
    }
  }
  
  if (zone2Shutdown > 0) {
    if (currentTime >= zone2Shutdown) {
      relayController.turnOffZone2();
      configManager.setZone2ShutdownTime(0);
      needToShutdown = true;
    } else {
      relayController.turnOnZone2();
    }
  }
  
  if (needToShutdown) {
    configManager.saveToEEPROM();
  }
}

// ============================================
// SETUP E LOOP
// ============================================

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n===========================================");
  Serial.println("🌱 MEU JARDIM - Sistema de Irrigação");
  Serial.println("===========================================\n");
  
  pinMode(PINO_SENSOR, INPUT);
  relayController.begin();
  
  // Inicializa EEPROM e carrega configurações
  Serial.println("📦 Inicializando EEPROM...");
  bool configLoaded = configManager.begin();
  
  if (configLoaded) {
    Serial.println("✅ Configuração carregada da EEPROM");
  } else {
    Serial.println("⚠️  Nenhuma configuração válida encontrada na EEPROM");
    Serial.println("   Usando valores padrão");
  }
  
  Serial.println("\n💾 Valores armazenados na EEPROM:");
  Serial.println("-------------------------------------------");
  configManager.printConfig();
  Serial.println("-------------------------------------------\n");
  
  checkActiveZonesOnStartup();
  
  // Update initial irrigation status if zones are active
  if (irrigationScheduler.isIrrigating()) {
    // Will be updated in loop after Firebase is ready
  }
  
  if (!connectWiFi()) {
    return;
  }

  initTime();

  if (!initFirebase()) {
    return;
  }

  // Carrega configuração inicial do Firebase (fallback se streams falharem)
  firebaseConfigReader.setFirebaseReady(isFirebaseReady());
  firebaseConfigReader.fetchAllConfig();
  
  // Inicia listeners em tempo real
  firebaseRealtimeListener.setFirebaseReady(isFirebaseReady());
  firebaseRealtimeListener.begin();
  
  Serial.println("\n✅ Sistema inicializado com sucesso!");
  Serial.println("📡 Aguardando atualizações em tempo real do Firebase...\n");
}

unsigned long lastStatusUpdate = 0;
const unsigned long STATUS_UPDATE_INTERVAL = 60000;

void loop() {
  // Atualiza status do Firebase para os listeners
  bool fbReady = isFirebaseReady();
  firebaseConfigReader.setFirebaseReady(fbReady);
  firebaseRealtimeListener.setFirebaseReady(fbReady);
  
  // Processa atualizações em tempo real do Firebase
  firebaseRealtimeListener.update();
  
  // Atualiza sistema de irrigação
  irrigationScheduler.update();
  
  unsigned long now = millis();
  
  if (now - lastSensorUpdate >= SENSOR_UPDATE_INTERVAL) {
    lastSensorUpdate = now;
    
    if (isWiFiConnected()) {
      int porcentagem = calculateHumidityPercentage(readHumiditySensor());
      updateHumiditySensor(porcentagem);
    }
  }
  
  if (now - lastStatusUpdate >= STATUS_UPDATE_INTERVAL) {
    lastStatusUpdate = now;
    
    if (!irrigationScheduler.isIrrigating()) {
      String timeLeft = irrigationScheduler.getTimeUntilNextIrrigation();
      Serial.print("Próxima irrigação em: ");
      Serial.println(timeLeft);
    }
  }
  
  // Update irrigation status in Firebase
  static bool lastIrrigationState = false;
  bool currentIrrigationState = irrigationScheduler.isIrrigating();
  if (currentIrrigationState != lastIrrigationState || currentIrrigationState) {
    updateIrrigationStatus();
    lastIrrigationState = currentIrrigationState;
  }
  
  delay(100);
}
