#pragma once

// ==========================================
// COLOMBIA VIVA - PLANTILLA DE CONFIGURACION
// Copiar como "config.h" y completar con los datos de la red actual.
// En Andoke, solo editar config.h y volver a cargar el firmware.
// ==========================================

// Identidad de la estacion (ej: bafle01, zona1)
#define NODO_ID "bafle01"

// Red Wi-Fi (ESP32 requiere banda 2.4 GHz)
#define WIFI_SSID "TU_RED_WIFI_2_4GHZ"
#define WIFI_PASSWORD "TU_CONTRASENA_WIFI"

// Broker MQTT (IPv4 de tu PC en laboratorio, o mqtt.andoke.local en intranet)
#define MQTT_HOST "192.168.1.100"
#define MQTT_PORT 1884

// Dejar vacio ("") en laboratorio anonimo; completar cuando Teleco entregue TEL-04
#define MQTT_USER ""
#define MQTT_PASSWORD ""

// API HTTP local (para paso B.4 y sincronizacion en Andoke)
#define API_BASE_URL "http://192.168.1.100:8080"

// Intervalo de telemetria / heartbeat (milisegundos)
#define HEARTBEAT_INTERVAL_MS 15000UL