#pragma once
#include <Arduino.h>

// ==========================================
// DRIVER DE DISPARO / SENSOR (INTERFAZ MODULAR)
// Estado actual: pulsador fisico con INPUT_PULLUP (simula lectura de pulsera NFC).
// Pendiente HW-01: si se confirma lector NFC (ej. PN532/RC522) u otro sensor,
// reemplazar la lectura fisica aqui sin modificar la logica de prioridades.
// ==========================================

#ifndef TRIGGER_DEBOUNCE_MS
#define TRIGGER_DEBOUNCE_MS 50UL
#endif

#ifndef TRIGGER_COOLDOWN_MS
#define TRIGGER_COOLDOWN_MS 5000UL
#endif

enum class ResultadoDisparo {
  NINGUNO,
  DISPARO_VALIDO,
  EN_COOLDOWN
};

class TriggerDriver {
 public:
  void begin(uint8_t pin) {
    pin_ = pin;
    pinMode(pin_, INPUT_PULLUP);
    estadoEstable_ = digitalRead(pin_);
    ultimaLecturaCruda_ = estadoEstable_;
    ultimoCambioMs_ = millis();
    ultimoDisparoAceptadoMs_ = 0;
    tieneDisparoPrevio_ = false;

    Serial.print("[SENSOR] Trigger inicializado en GPIO ");
    Serial.print(pin_);
    Serial.println(" (INPUT_PULLUP, simulador NFC)");
  }

  ResultadoDisparo actualizar() {
    int lectura = digitalRead(pin_);
    unsigned long ahora = millis();

    if (lectura != ultimaLecturaCruda_) {
      ultimoCambioMs_ = ahora;
      ultimaLecturaCruda_ = lectura;
    }

    if ((ahora - ultimoCambioMs_) >= TRIGGER_DEBOUNCE_MS && lectura != estadoEstable_) {
      estadoEstable_ = lectura;

      // Flanco de bajada: pulsador presionado hacia GND
      if (estadoEstable_ == LOW) {
        if (tieneDisparoPrevio_ && (ahora - ultimoDisparoAceptadoMs_) < TRIGGER_COOLDOWN_MS) {
          return ResultadoDisparo::EN_COOLDOWN;
        }
        ultimoDisparoAceptadoMs_ = ahora;
        tieneDisparoPrevio_ = true;
        return ResultadoDisparo::DISPARO_VALIDO;
      }
    }

    return ResultadoDisparo::NINGUNO;
  }

  const char* tipo() const { return "pulsador_sim_nfc"; }

 private:
  uint8_t pin_ = 4;
  int estadoEstable_ = HIGH;
  int ultimaLecturaCruda_ = HIGH;
  unsigned long ultimoCambioMs_ = 0;
  unsigned long ultimoDisparoAceptadoMs_ = 0;
  bool tieneDisparoPrevio_ = false;
};