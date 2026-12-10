#pragma once

// ==========================================
// CONTRATO DE TOPICOS (CONVENCION TEMPORAL DE LABORATORIO)
// Adaptar cuando Teleco entregue el documento definitivo TEL-04.
// ==========================================

#define TOPIC_PREFIX "andoke/lab/"

#define TOPIC_CMD        TOPIC_PREFIX NODO_ID "/cmd"
#define TOPIC_STATE      TOPIC_PREFIX NODO_ID "/state"
#define TOPIC_ONLINE     TOPIC_PREFIX NODO_ID "/online"
#define TOPIC_TELEMETRY  TOPIC_PREFIX NODO_ID "/telemetry"
#define TOPIC_SENSOR     TOPIC_PREFIX NODO_ID "/sensor"
#define TOPIC_SYNC       TOPIC_PREFIX NODO_ID "/sync_progress"

#define MQTT_CLIENT_ID   "andoke_esp32_" NODO_ID