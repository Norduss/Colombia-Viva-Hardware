# PRB-05: Validación de pulsador físico (simulador NFC), debounce, cooldown y prioridades en ESP32

- **ID y nombre de la prueba:** PRB-05 — Validación de pulsador físico (simulador NFC), debounce, cooldown y prioridades en ESP32
- **Fecha y hora local:** 2026-12-10 17:51 (UTC-5)
- **Clasificación de evidencia:** Probado por el usuario (hardware físico ESP32 + pulsador)
- **Entorno de ejecución:** Placa física ESP32 Dev Module con pulsador entre `GPIO 4` y `GND` (`INPUT_PULLUP`), conectada por Wi-Fi 2.4 GHz a Mosquitto LAN (`192.168.10.10:1884`)
- **Rama Git:** `camilo`
- **Autor / Observador:** Camilo (Equipo Hardware)

## Objetivo y alcance

Validar en hardware físico la lógica autónoma de disparo por sensor (usando un pulsador como simulador de acercamiento de pulsera NFC): (1) disparo de `PLAY` en modo `AUTO`, (2) inhibición por `cooldown` de 5 s, (3) bloqueo mientras ya existe reproducción en curso y (4) prioridad del bloqueo remoto (`MODE_MANUAL`).

## Archivos y versiones utilizadas

- `Configuraciones_Lab/mosquitto_lan.conf`
- `Firmware_ESP32/AndokeNodo/AndokeNodo.ino` (v0.2)
- `Firmware_ESP32/AndokeNodo/trigger_driver.h` (`debounce` 50 ms, `cooldown` 5000 ms, `INPUT_PULLUP`)
- `Firmware_ESP32/AndokeNodo/audio_driver.h`, `pins.h`, `protocolo.h`, `config.h` local

## Estado inicial y nodos activos

- 1 placa física ESP32 Dev Module con pulsador físico en `GPIO 4`–`GND`.
- 1 broker Mosquitto LAN y 1 monitor MQTT suscrito a `andoke/lab/bafle01/#`.
- Estado inicial del nodo: `DETENIDO`, modo `AUTO`.

## Comandos ejecutados y tópicos usados

- **Tópico de comando:** `andoke/lab/bafle01/cmd`
- **Tópico de eventos de sensor:** `andoke/lab/bafle01/sensor`
- **Tópicos de estado/telemetría:** `andoke/lab/bafle01/state`, `andoke/lab/bafle01/telemetry`, `andoke/lab/bafle01/online`

Secuencia ejecutada:

```text
1. Presionar pulsador en estado DETENIDO y modo AUTO.
2. Presionar nuevamente antes de 5 s (validar cooldown).
3. Esperar >5 s y presionar mientras sigue en REPRODUCIENDO.
4. Enviar STOP y MODE_MANUAL por MQTT.
5. Presionar pulsador en estado DETENIDO y modo MANUAL (y repetir dentro del cooldown).
```

## Salidas observadas

Extracto literal del monitor MQTT en VS Code (`mosquitto_sub.exe -t "andoke/lab/bafle01/#" -v`):

```text
andoke/lab/bafle01/state REPRODUCIENDO
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"disparo_play","modo":"AUTO","estado":"REPRODUCIENDO"}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"REPRODUCIENDO","modo":"AUTO","ip":"192.168.10.27","rssi":-77,"heap_libre":232536,"uptime_s":36}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_cooldown","modo":"AUTO","estado":"REPRODUCIENDO"}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_cooldown","modo":"AUTO","estado":"REPRODUCIENDO"}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_en_reproduccion","modo":"AUTO","estado":"REPRODUCIENDO"}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"REPRODUCIENDO","modo":"AUTO","ip":"192.168.10.27","rssi":-75,"heap_libre":232536,"uptime_s":51}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_en_reproduccion","modo":"AUTO","estado":"REPRODUCIENDO"}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_cooldown","modo":"AUTO","estado":"REPRODUCIENDO"}
andoke/lab/bafle01/cmd STOP
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle01/cmd MODE_MANUAL
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"MANUAL","ip":"192.168.10.27","rssi":-72,"heap_libre":232540,"uptime_s":110}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_modo_manual","modo":"MANUAL","estado":"DETENIDO"}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_cooldown","modo":"MANUAL","estado":"DETENIDO"}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_modo_manual","modo":"MANUAL","estado":"DETENIDO"}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_cooldown","modo":"MANUAL","estado":"DETENIDO"}
```

## Criterio de éxito y resultado

- **Criterio de éxito:** El pulsador debe activar `REPRODUCIENDO` en modo `AUTO`, rechazar pulsaciones rápidas con `ignorado_cooldown`, rechazar nuevas pulsaciones mientras suena con `ignorado_en_reproduccion` y bloquearse totalmente tras `MODE_MANUAL` reportando `ignorado_modo_manual`.
- **Resultado:** **Aprobado**

## Limitaciones conocidas y siguiente verificación

- **Limitaciones:** El pulsador simula un evento discreto de lector NFC; el modelo real del lector (p. ej., PN532 I2C o RC522 SPI) y su pinout siguen pendientes de confirmación en `HW-01`. En esta versión del driver simulado de audio, la pista no retorna automáticamente a `DETENIDO` por tiempo (requiere `STOP` manual hasta añadir el gancho de fin de pista y, en producción, la lectura del pin `BUSY`/UART del DFPlayer Mini).
- **Siguiente verificación:** Paso B.4 — agregar detección automática de fin de pista en el driver modular y validar consulta HTTP real del manifiesto JSON desde el ESP32 físico contra el servidor mock en red local.