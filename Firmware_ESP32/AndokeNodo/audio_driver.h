#pragma once
#include <Arduino.h>

// ==========================================
// DRIVER DE AUDIO (INTERFAZ MODULAR)
// Estado actual: simulacion logica por Monitor Serie con fin automatico de pista.
// Pendiente HW-01/HW-02: reemplazar cuerpo por comandos UART del DFPlayer Mini
// y deteccion real de fin de pista (pin BUSY o evento DFPlayerPlayFinished).
// ==========================================

#ifndef DURACION_PISTA_MOCK_MS
#define DURACION_PISTA_MOCK_MS 8000UL
#endif

enum class EstadoAudio {
  DETENIDO,
  REPRODUCIENDO,
  PAUSADO,
  SINCRONIZANDO
};

class AudioDriver {
 public:
  void begin() {
    estado_ = EstadoAudio::DETENIDO;
    inicioReproduccionMs_ = 0;
    Serial.println("[AUDIO][MOCK] Driver inicializado (sin DFPlayer fisico)");
  }

  void play() {
    estado_ = EstadoAudio::REPRODUCIENDO;
    inicioReproduccionMs_ = millis();
    Serial.println("[AUDIO][MOCK] -> PLAY (simulado, fin automatico en 8 s)");
  }

  void pause() {
    if (estado_ == EstadoAudio::REPRODUCIENDO) {
      estado_ = EstadoAudio::PAUSADO;
      Serial.println("[AUDIO][MOCK] -> PAUSE (simulado)");
    }
  }

  void stop() {
    estado_ = EstadoAudio::DETENIDO;
    Serial.println("[AUDIO][MOCK] -> STOP (simulado)");
  }

  void setSincronizando(bool activo) {
    estado_ = activo ? EstadoAudio::SINCRONIZANDO : EstadoAudio::DETENIDO;
  }

  // Devuelve true si la pista termino de sonar y cambio automaticamente a DETENIDO
  bool actualizar() {
    if (estado_ == EstadoAudio::REPRODUCIENDO) {
      if ((millis() - inicioReproduccionMs_) >= DURACION_PISTA_MOCK_MS) {
        estado_ = EstadoAudio::DETENIDO;
        Serial.println("[AUDIO][MOCK] -> Fin de pista (retorno automatico a DETENIDO)");
        return true;
      }
    }
    return false;
  }

  EstadoAudio estado() const { return estado_; }

  const char* estadoTexto() const {
    switch (estado_) {
      case EstadoAudio::REPRODUCIENDO: return "REPRODUCIENDO";
      case EstadoAudio::PAUSADO:       return "PAUSADO";
      case EstadoAudio::SINCRONIZANDO: return "SINCRONIZANDO";
      default:                         return "DETENIDO";
    }
  }

 private:
  EstadoAudio estado_ = EstadoAudio::DETENIDO;
  unsigned long inicioReproduccionMs_ = 0;
};