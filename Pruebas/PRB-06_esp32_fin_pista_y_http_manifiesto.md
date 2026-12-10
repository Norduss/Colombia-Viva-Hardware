# PRB-06: Fin automático de pista y consulta HTTP de manifiesto JSON en ESP32 físico

- **ID y nombre de la prueba:** PRB-06 — Fin automático de pista y consulta HTTP de manifiesto JSON en ESP32 físico
- **Fecha y hora local:** 2026-12-10 18:10 (UTC-5)
- **Clasificación de evidencia:** Probado por el usuario (hardware físico ESP32 + pulsador)
- **Entorno de ejecución:** Placa física ESP32 Dev Module conectada por Wi-Fi 2.4 GHz a PC Windows con Mosquitto LAN (`192.168.10.10:1884`) y servidor HTTP mock LAN (`192.168.10.10:8080`)
- **Rama Git:** `camilo`
- **Autor / Observador:** Camilo (Equipo Hardware)

## Objetivo y alcance

Validar en el firmware modular `AndokeNodo` (v0.3) dos capacidades clave del flujo de producción: (1) retorno automático del estado `REPRODUCIENDO` a `DETENIDO` al concluir la reproducción sin requerir comando `STOP`, y (2) ejecución real de una petición `HTTP GET` desde el ESP32 al recibir el comando MQTT `SYNC` para descargar e interpretar el manifiesto JSON de la estación.

## Archivos y versiones utilizadas

- `Configuraciones_Lab/mosquitto_lan.conf` (`0.0.0.0:1884`)
- `Simulaciones/Lab_Sync_HTTP/servidor_mock_api.py` (ejecutado en `0.0.0.0:8080`)
- `Firmware_ESP32/AndokeNodo/AndokeNodo.ino` (v0.3 con `HTTPClient` y `ArduinoJson`)
- `Firmware_ESP32/AndokeNodo/audio_driver.h` (retorno automático simulado en 8 s, gancho listo para pin `BUSY`/UART de DFPlayer Mini)
- `Firmware_ESP32/AndokeNodo/trigger_driver.h`, `pins.h`, `protocolo.h`, `config.h` local

## Estado inicial y nodos activos

- 1 placa física ESP32 Dev Module (`192.168.10.27`) con pulsador físico en `GPIO 4`–`GND`.
- 1 broker Mosquitto LAN y 1 servidor HTTP mock sirviendo `GET /api/lab/manifest/bafle01`.
- 1 monitor MQTT en PC suscrito a `andoke/lab/bafle01/#`.

## Comandos ejecutados y tópicos usados

- **Tópico de comando:** `andoke/lab/bafle01/cmd`
- **Endpoint HTTP temporal de laboratorio:** `GET http://192.168.10.10:8080/api/lab/manifest/bafle01`
- **Tópicos monitoreados:** `andoke/lab/bafle01/#`

Secuencia ejecutada:

```text
1. Encender Mosquitto LAN, servidor_mock_api.py (0.0.0.0) y monitor MQTT.
2. Presionar pulsador físico para activar REPRODUCIENDO y esperar sin enviar STOP.
3. Verificar retorno automático a DETENIDO.
4. Enviar comando SYNC a andoke/lab/bafle01/cmd y observar consulta HTTP y reporte en sync_progress.
```

## Salidas observadas

Extracto literal del Monitor Serie del ESP32 (`115200 baud`):

```text
18:09:54.653 -> [MQTT] Conectando a 192.168.10.10:1884
18:09:57.451 -> [MQTT] Conectado al broker
18:09:57.451 -> [ESTADO] DETENIDO
18:09:57.451 -> [TELEMETRIA] {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-33,"heap_libre":220952,"uptime_s":147}
18:10:09.650 -> [TELEMETRIA] {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-19,"heap_libre":224460,"uptime_s":159}
```

Salida literal del Monitor MQTT en VS Code (`mosquitto_sub.exe -t "andoke/lab/bafle01/#" -v`):

```text
andoke/lab/bafle01/online ONLINE
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-34,"heap_libre":224460,"uptime_s":204}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-37,"heap_libre":224460,"uptime_s":219}
andoke/lab/bafle01/state REPRODUCIENDO
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"disparo_play","modo":"AUTO","estado":"REPRODUCIENDO"}
andoke/lab/bafle01/sensor {"nodo":"bafle01","origen":"pulsador_sim_nfc","resultado":"ignorado_cooldown","modo":"AUTO","estado":"REPRODUCIENDO"}
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"REPRODUCIENDO","modo":"AUTO","ip":"192.168.10.27","rssi":-20,"heap_libre":224460,"uptime_s":234}
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-21,"heap_libre":224460,"uptime_s":249}
andoke/lab/bafle01/cmd SYNC
andoke/lab/bafle01/state SINCRONIZANDO
andoke/lab/bafle01/sync_progress {"evento":"inicio","zona":"bafle01"}
andoke/lab/bafle01/sync_progress {"evento":"manifiesto_validado","zona":"bafle01","archivos_detectados":2,"bytes_totales":35712,"escritura_sd":"pendiente_hardware_hw01"}
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle01/telemetry {"nodo":"bafle01","estado":"DETENIDO","modo":"AUTO","ip":"192.168.10.27","rssi":-43,"heap_libre":224244,"uptime_s":264}
```

## Criterio de éxito y resultado

- **Criterio de éxito:** Tras el disparo físico, el nodo debe regresar por sí solo a `DETENIDO`; al recibir `SYNC`, debe pasar a `SINCRONIZANDO`, leer el manifiesto JSON vía HTTP reportando `2` archivos y `35712` bytes totales, volver a `DETENIDO` y mantener la memoria RAM estable.
- **Resultado:** **Aprobado**

## Limitaciones conocidas y siguiente verificación

- **Limitaciones:** La descarga por bloques hacia tarjeta microSD real, el cálculo MD5 sobre archivos en SD y la reproducción por DFPlayer Mini siguen pendientes hasta cerrar el relevamiento de módulos físicos y el pinout definitivo (`HW-01`). Rutas HTTP y tópicos MQTT son temporales de laboratorio hasta recibir el contrato definitivo `TEL-04` de Teleco.
- **Siguiente verificación:** Levantamiento físico de módulos en Andoke (fotos/modelos exactos de DFPlayer Mini, microSD, alimentación y confirmación de lector NFC) para cerrar `HW-01`, e integración de contrato `TEL-04` y pruebas multi-nodo (`HW-03`) cuando se disponga de 2 o más ESP32.