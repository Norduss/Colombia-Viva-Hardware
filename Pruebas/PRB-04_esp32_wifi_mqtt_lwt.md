# PRB-04: Enlace Wi-Fi, control MQTT, telemetría y LWT en placa ESP32 física

- **ID y nombre de la prueba:** PRB-04 — Enlace Wi-Fi, control MQTT, telemetría y LWT en placa ESP32 física
- **Fecha y hora local:** 2026-12-10 17:10 (UTC-5)
- **Clasificación de evidencia:** Probado por el usuario (hardware físico ESP32)
- **Entorno de ejecución:** Placa física ESP32 Dev Module conectada por Wi-Fi 2.4 GHz a PC Windows con Mosquitto LAN (`192.168.10.10:1884`)
- **Rama Git:** `camilo`
- **Autor / Observador:** Camilo (Equipo Hardware)

## Objetivo y alcance

Validar el núcleo base modular del firmware (`AndokeNodo`) ejecutándose en una placa ESP32 física: conexión Wi-Fi, suscripción MQTT, ejecución de comandos remotos (`PLAY`, `MODE_MANUAL`, `STOP`), envío periódico de telemetría (IP, RSSI, RAM libre, tiempo activo) y publicación automática de presencia (`ONLINE`/`OFFLINE` vía LWT).

## Archivos y versiones utilizadas

- `Configuraciones_Lab/mosquitto_lan.conf` (listener `0.0.0.0:1884`, acceso anónimo temporal en red local)
- `Firmware_ESP32/AndokeNodo/AndokeNodo.ino`
- `Firmware_ESP32/AndokeNodo/config.example.h` y `config.h` local (excluido en `.gitignore`)
- `Firmware_ESP32/AndokeNodo/protocolo.h`
- `Firmware_ESP32/AndokeNodo/pins.h`
- `Firmware_ESP32/AndokeNodo/audio_driver.h` (simulación lógica por Monitor Serie)
- Arduino IDE (paquete `esp32`, `PubSubClient`, `ArduinoJson`)
- Eclipse Mosquitto 2.1.x

## Estado inicial y nodos activos

- 1 placa física ESP32 Dev Module sin periféricos externos conectados.
- 1 broker Mosquitto local escuchando en `0.0.0.0:1884`.
- 1 monitor MQTT en PC suscrito a `andoke/lab/bafle01/#`.

## Comandos ejecutados y tópicos usados

- **Tópico de comando:** `andoke/lab/bafle01/cmd`
- **Tópicos publicados por el ESP32:** `andoke/lab/bafle01/online`, `andoke/lab/bafle01/state`, `andoke/lab/bafle01/telemetry`

Secuencia ejecutada:

```text
1. Encender Mosquitto LAN y monitor MQTT en PC.
2. Cargar firmware AndokeNodo en ESP32 física y observar conexión y telemetría.
3. Enviar PLAY, MODE_MANUAL y STOP desde PC hacia andoke/lab/bafle01/cmd.
4. Verificar reconexión y publicación de LWT (OFFLINE / ONLINE).
```

## Salidas observadas

Extracto del Monitor Serie de la ESP32 (`115200 baud`, SSID anonimizado):

```text
17:10:36.975 -> [WIFI] Conectando a [SSID_LOCAL]
17:10:41.877 -> [MQTT] Conectando a 192.168.10.10:1884
17:10:42.638 -> [MQTT] Conectado al broker
17:10:42.638 -> [ESTADO] DETENIDO
17:10:42.638 -> [TELEMETRIA] {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-68,"heap_libre":229132,"uptime_s":7}
17:10:56.895 -> [TELEMETRIA] {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-69,"heap_libre":232560,"uptime_s":21}
```

Salida literal registrada en el monitor MQTT de VS Code (`mosquitto_sub.exe -t "andoke/lab/bafle01/#" -v`):

```text
andoke/lab/bafle01/online ONLINE
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-68,"heap_libre":229132,"uptime_s":7}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-69,"heap_libre":232560,"uptime_s":21}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-68,"heap_libre":232560,"uptime_s":36}
andoke/lab/bafle01/online OFFLINE
andoke/lab/bafle01/online ONLINE
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-73,"heap_libre":225468,"uptime_s":67}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-71,"heap_libre":232520,"uptime_s":79}
andoke/lab/bafle01/cmd PLAY
andoke/lab/bafle01/state REPRODUCIENDO
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"REPRODUCIENDO","modo":"AUTO","ip":"192.168.10.27","rssi":-74,"heap_libre":232520,"uptime_s":94}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"REPRODUCIENDO","modo":"AUTO","ip":"192.168.10.27","rssi":-70,"heap_libre":232520,"uptime_s":109}
andoke/lab/bafle01/cmd MODE_MANUAL
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"REPRODUCIENDO","modo":"MANUAL","ip":"192.168.10.27","rssi":-69,"heap_libre":232520,"uptime_s":114}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"REPRODUCIENDO","modo":"MANUAL","ip":"192.168.10.27","rssi":-69,"heap_libre":232520,"uptime_s":124}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"REPRODUCIENDO","modo":"MANUAL","ip":"192.168.10.27","rssi":-71,"heap_libre":232544,"uptime_s":139}
andoke/lab/bafle01/cmd STOP
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"MANUAL","ip":"192.168.10.27","rssi":-70,"heap_libre":232544,"uptime_s":154}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"MANUAL","ip":"192.168.10.27","rssi":-70,"heap_libre":232544,"uptime_s":169}
andoke/lab/bafle01/online OFFLINE
andoke/lab/bafle01/online ONLINE
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-39,"heap_libre":229116,"uptime_s":6}
```

## Criterio de éxito y resultado

- **Criterio de éxito:** La ESP32 física debe conectarse al broker LAN, publicar `ONLINE`, responder a `PLAY`, `MODE_MANUAL` y `STOP` actualizando estado/telemetría con RAM estable, y disparar `OFFLINE`/`ONLINE` ante cortes o reinicios.
- **Resultado:** **Aprobado**

## Limitaciones conocidas y siguiente verificación

- **Limitaciones:** Sin DFPlayer Mini, sin lector microSD físico, sin sensores externos conectados todavía, usando tópicos temporales de laboratorio (pendiente contrato `TEL-04`), broker anónimo local y sin topología Mesh (`HW-03`).
- **Siguiente verificación:** Paso B.3 — conectar un pulsador físico en `GPIO 4` como simulador de evento NFC para validar *debounce*, *cooldown* y prioridad frente al modo manual.