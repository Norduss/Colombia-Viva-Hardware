#include <WiFi.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#include "config.h"
#include "protocolo.h"
#include "pins.h"
#include "audio_driver.h"
#include "trigger_driver.h"

// ==========================================
// COLOMBIA VIVA - EQUIPO HARDWARE
// Firmware Base Modular v0.3
// (Wi-Fi + MQTT + Trigger NFC simulado + Cliente HTTP Manifiesto)
// ==========================================

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
AudioDriver audio;
TriggerDriver triggerSensor;

bool modoManual = false;
bool syncPendiente = false;
unsigned long ultimoIntentoWifi = 0;
unsigned long ultimoIntentoMqtt = 0;
unsigned long ultimoHeartbeat = 0;

void actualizarLedEstado() {
  bool conectado = (WiFi.status() == WL_CONNECTED) && mqttClient.connected();
  digitalWrite(PIN_LED_ESTADO, conectado ? HIGH : LOW);
}

void publicarEstado() {
  if (!mqttClient.connected()) return;
  mqttClient.publish(TOPIC_STATE, audio.estadoTexto());
  Serial.print("[ESTADO] ");
  Serial.println(audio.estadoTexto());
}

void publicarJsonEnTopico(const char* topico, const JsonDocument& doc, const char* etiqueta) {
  char buffer[384];
  size_t len = serializeJson(doc, buffer, sizeof(buffer));

  Serial.print(etiqueta);
  Serial.println(buffer);

  if (mqttClient.connected()) {
    mqttClient.publish(topico, (const uint8_t*)buffer, len);
  }
}

void publicarEventoSensor(const char* resultado) {
  JsonDocument doc;
  doc["nodo"] = NODO_ID;
  doc["origen"] = triggerSensor.tipo();
  doc["resultado"] = resultado;
  doc["modo"] = modoManual ? "MANUAL" : "AUTO";
  doc["estado"] = audio.estadoTexto();
  publicarJsonEnTopico(TOPIC_SENSOR, doc, "[SENSOR] ");
}

void publicarTelemetria() {
  if (!mqttClient.connected()) return;

  JsonDocument doc;
  doc["nodo"] = NODO_ID;
  doc["estado"] = audio.estadoTexto();
  doc["modo"] = modoManual ? "MANUAL" : "AUTO";
  doc["ip"] = WiFi.localIP().toString();
  doc["rssi"] = WiFi.RSSI();
  doc["heap_libre"] = ESP.getFreeHeap();
  doc["uptime_s"] = millis() / 1000UL;
  publicarJsonEnTopico(TOPIC_TELEMETRY, doc, "[TELEMETRIA] ");
}

void ejecutarConsultaManifiestoHttp() {
  audio.setSincronizando(true);
  publicarEstado();

  {
    JsonDocument inicio;
    inicio["evento"] = "inicio";
    inicio["zona"] = NODO_ID;
    publicarJsonEnTopico(TOPIC_SYNC, inicio, "[SYNC] ");
  }

  String url = String(API_BASE_URL) + "/api/lab/manifest/" + NODO_ID;
  Serial.print("[HTTP] GET ");
  Serial.println(url);

  HTTPClient http;
  http.setTimeout(5000);

  if (!http.begin(url)) {
    JsonDocument errDoc;
    errDoc["evento"] = "error";
    errDoc["detalle"] = "http_begin_fallo";
    publicarJsonEnTopico(TOPIC_SYNC, errDoc, "[SYNC] ");
    audio.setSincronizando(false);
    publicarEstado();
    return;
  }

  int codigoHttp = http.GET();
  if (codigoHttp == 200) {
    String cuerpo = http.getString();
    JsonDocument manifiesto;
    DeserializationError errorJson = deserializeJson(manifiesto, cuerpo);

    if (errorJson) {
      JsonDocument errDoc;
      errDoc["evento"] = "error";
      errDoc["detalle"] = errorJson.c_str();
      publicarJsonEnTopico(TOPIC_SYNC, errDoc, "[SYNC] ");
    } else {
      JsonArray archivos = manifiesto["archivos"].as<JsonArray>();
      int totalArchivos = 0;
      unsigned long totalBytes = 0;

      for (JsonObject item : archivos) {
        const char* nombre = item["nombre"] | "desconocido";
        unsigned long tamano = item["tamano_bytes"] | 0;
        const char* md5 = item["md5"] | "";
        totalArchivos++;
        totalBytes += tamano;

        Serial.print("[HTTP][MANIFIESTO] Archivo: ");
        Serial.print(nombre);
        Serial.print(" | Bytes: ");
        Serial.print(tamano);
        Serial.print(" | MD5: ");
        Serial.println(md5);
      }

      JsonDocument okDoc;
      okDoc["evento"] = "manifiesto_validado";
      okDoc["zona"] = NODO_ID;
      okDoc["archivos_detectados"] = totalArchivos;
      okDoc["bytes_totales"] = totalBytes;
      okDoc["escritura_sd"] = "pendiente_hardware_hw01";
      publicarJsonEnTopico(TOPIC_SYNC, okDoc, "[SYNC] ");
    }
  } else {
    JsonDocument errDoc;
    errDoc["evento"] = "error_http";
    errDoc["codigo"] = codigoHttp;
    publicarJsonEnTopico(TOPIC_SYNC, errDoc, "[SYNC] ");
  }

  http.end();
  audio.setSincronizando(false);
  publicarEstado();
}

void procesarTriggerFisico() {
  ResultadoDisparo evento = triggerSensor.actualizar();
  if (evento == ResultadoDisparo::NINGUNO) return;

  if (evento == ResultadoDisparo::EN_COOLDOWN) {
    publicarEventoSensor("ignorado_cooldown");
    return;
  }

  if (audio.estado() == EstadoAudio::SINCRONIZANDO) {
    publicarEventoSensor("ignorado_sincronizando");
    return;
  }

  if (modoManual) {
    publicarEventoSensor("ignorado_modo_manual");
    return;
  }

  if (audio.estado() == EstadoAudio::REPRODUCIENDO) {
    publicarEventoSensor("ignorado_en_reproduccion");
    return;
  }

  audio.play();
  publicarEstado();
  publicarEventoSensor("disparo_play");
}

void procesarComando(String comando) {
  comando.trim();
  comando.toUpperCase();

  Serial.print("[COMANDO RECIBIDO] ");
  Serial.println(comando);

  if (comando == "PLAY") {
    audio.play();
  } else if (comando == "PAUSE") {
    audio.pause();
  } else if (comando == "STOP") {
    audio.stop();
  } else if (comando == "STATUS") {
    publicarEstado();
    publicarTelemetria();
    return;
  } else if (comando == "MODE_MANUAL") {
    modoManual = true;
    Serial.println("[MODO] Cambiado a MANUAL (sensores bloqueados)");
    publicarTelemetria();
    return;
  } else if (comando == "MODE_AUTO") {
    modoManual = false;
    Serial.println("[MODO] Cambiado a AUTO (sensores habilitados)");
    publicarTelemetria();
    return;
  } else if (comando == "SYNC" || comando == "SYNC_SD") {
    // Se ejecuta fuera del callback MQTT para no bloquear PubSubClient
    syncPendiente = true;
    return;
  } else {
    Serial.println("[ERROR] Comando no reconocido");
    return;
  }

  publicarEstado();
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String mensaje;
  mensaje.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    mensaje += static_cast<char>(payload[i]);
  }
  procesarComando(mensaje);
}

void gestionarWifi() {
  if (WiFi.status() == WL_CONNECTED) return;

  unsigned long ahora = millis();
  if (ahora - ultimoIntentoWifi < 5000UL) return;
  ultimoIntentoWifi = ahora;

  Serial.print("[WIFI] Conectando a ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void gestionarMqtt() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqttClient.connected()) return;

  unsigned long ahora = millis();
  if (ahora - ultimoIntentoMqtt < 3000UL) return;
  ultimoIntentoMqtt = ahora;

  Serial.print("[MQTT] Conectando a ");
  Serial.print(MQTT_HOST);
  Serial.print(":");
  Serial.println(MQTT_PORT);

  const char* user = (strlen(MQTT_USER) > 0) ? MQTT_USER : nullptr;
  const char* pass = (strlen(MQTT_PASSWORD) > 0) ? MQTT_PASSWORD : nullptr;

  bool conectado = mqttClient.connect(
    MQTT_CLIENT_ID,
    user,
    pass,
    TOPIC_ONLINE,
    1,
    true,
    "OFFLINE"
  );

  if (conectado) {
    Serial.println("[MQTT] Conectado al broker");
    mqttClient.publish(TOPIC_ONLINE, "ONLINE", true);
    mqttClient.subscribe(TOPIC_CMD, 1);
    publicarEstado();
    publicarTelemetria();
    ultimoHeartbeat = ahora;
  } else {
    Serial.print("[MQTT] Fallo de conexion, rc=");
    Serial.println(mqttClient.state());
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(PIN_LED_ESTADO, OUTPUT);
  digitalWrite(PIN_LED_ESTADO, LOW);

  Serial.println("========================================");
  Serial.println("COLOMBIA VIVA - ANDOKE (ESP32 FISICO)");
  Serial.print("Nodo: ");
  Serial.println(NODO_ID);
  Serial.println("========================================");

  audio.begin();
  triggerSensor.begin(PIN_BOTON_PRUEBA);

  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setBufferSize(512);
  mqttClient.setCallback(onMqttMessage);

  gestionarWifi();
}

void loop() {
  gestionarWifi();
  gestionarMqtt();

  if (mqttClient.connected()) {
    mqttClient.loop();

    if (syncPendiente) {
      syncPendiente = false;
      ejecutarConsultaManifiestoHttp();
    }

    unsigned long ahora = millis();
    if (ahora - ultimoHeartbeat >= HEARTBEAT_INTERVAL_MS) {
      ultimoHeartbeat = ahora;
      publicarTelemetria();
    }
  }

  if (audio.actualizar()) {
    publicarEstado();
  }

  procesarTriggerFisico();
  actualizarLedEstado();
}