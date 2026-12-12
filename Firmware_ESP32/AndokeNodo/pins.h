#pragma once

// ==========================================
// MAPA DE PINES GPIO (BORRADOR DE BANCO DE PRUEBAS)
// PENDIENTE HW-01: reemplazar con el pinout estandarizado definitivo
// tras validar modelos reales de DFPlayer Mini, microSD y sensores.
// ==========================================

// LED integrado en la mayoria de placas ESP32 DevKit (usualmente GPIO 2)
#define PIN_LED_ESTADO 2

// Reservado para pruebas de sensores en Paso B.3 (sin conectar aun en B.2)
#define PIN_BOTON_PRUEBA 4

// Pendientes HW-01 (no inicializados todavia):
// - UART DFPlayer Mini (TX/RX)
// - SPI Lector microSD (CS, MOSI, MISO, SCK)