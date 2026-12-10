# PRB-03: Sincronización remota por manifiesto HTTP, validación MD5, borrado de obsoletos y estado de presencia

- **ID y nombre de la prueba:** PRB-03 — Sincronización remota por manifiesto HTTP, validación MD5, borrado de obsoletos y estado de presencia
- **Fecha y hora local:** 2026-12-10 16:13 (UTC-5)
- **Clasificación de evidencia:** Probado por el usuario
- **Entorno de ejecución:** Laboratorio virtual en Windows (servidor HTTP mock en `127.0.0.1:8080`, nodo Python `nodo_sync.py` y broker Mosquitto local en `127.0.0.1:1884`, sin hardware físico)
- **Rama Git:** `camilo`
- **Autor / Observador:** Camilo (Equipo Hardware)

## Objetivo y alcance

Validar de extremo a extremo el flujo lógico de sincronización remota (OTA de contenidos) usando un servidor HTTP de laboratorio con manifiesto JSON y hashes MD5: (1) descarga inicial por bloques con verificación de integridad, (2) omisión de archivos sin cambios en sincronizaciones posteriores, (3) eliminación automática de archivos obsoletos y (4) publicación de estado de presencia (`ONLINE`/`OFFLINE`) y progreso en MQTT.

## Archivos y versiones utilizadas

- `Configuraciones_Lab/mosquitto.conf` (listener `127.0.0.1:1884`, acceso anónimo)
- `Simulaciones/Lab_Sync_HTTP/servidor_mock_api.py` (HTTP en `127.0.0.1:8080`, archivos ficticios de prueba y cálculo MD5)
- `Simulaciones/Lab_Sync_HTTP/nodo_sync.py` (descarga en bloques de 4096 bytes, validación de tamaño y MD5, presencia `ONLINE`/`OFFLINE` y LWT configurado)
- Python 3.14.0 (entorno local `.venv` con `paho-mqtt` API v2)
- Eclipse Mosquitto 2.1.x

## Estado inicial y nodos activos

- Puertos `1884` y `8080` libres al inicio.
- 1 servidor HTTP mock sirviendo `GET /api/lab/manifest/bafle01` y `GET /api/lab/audios/bafle01/<archivo>` con 2 archivos ficticios (`0001_prueba_bienvenida.mp3` de 15872 bytes y `0002_prueba_ambiente.mp3` de 19840 bytes).
- 1 broker Mosquitto local activo.
- 1 monitor MQTT suscrito a `andoke/lab/bafle01/#`.
- 1 instancia de `nodo_sync.py` (`bafle01`) con carpeta `sd_virtual/bafle01` inicialmente vacía.

## Comandos ejecutados y tópicos usados

- **Tópico de comando:** `andoke/lab/bafle01/cmd`
- **Tópicos monitoreados:** `andoke/lab/bafle01/#` (`online`, `state`, `sync_progress`, `cmd`)
- **Endpoints HTTP temporales de laboratorio:** `GET /api/lab/manifest/bafle01` y `GET /api/lab/audios/bafle01/<archivo>`

Secuencia ejecutada:

```text
1. Encender servidor_mock_api.py, nodo_sync.py bafle01, Mosquitto y monitor.
2. Enviar SYNC a andoke/lab/bafle01/cmd (primera sincronización: SD virtual vacía).
3. Crear archivo obsoleto ficticio 9999_obsoleto.mp3 dentro de sd_virtual/bafle01.
4. Enviar SYNC a andoke/lab/bafle01/cmd (segunda sincronización: reconciliación).
5. Detener nodo_sync.py y cerrar procesos del laboratorio.
```

## Salidas observadas

Salida literal registrada en el suscriptor monitor (`mosquitto_sub.exe -t "andoke/lab/bafle01/#" -v`):

```text
andoke/lab/bafle01/online ONLINE
andoke/lab/bafle01/cmd SYNC
andoke/lab/bafle01/state SINCRONIZANDO
andoke/lab/bafle01/sync_progress {"evento": "inicio", "zona": "bafle01"}
andoke/lab/bafle01/sync_progress {"evento": "descargado", "archivo": "0001_prueba_bienvenida.mp3", "bytes": 15872}
andoke/lab/bafle01/sync_progress {"evento": "descargado", "archivo": "0002_prueba_ambiente.mp3", "bytes": 19840}
andoke/lab/bafle01/sync_progress {"evento": "completado", "descargados": 2, "sin_cambios": 0, "eliminados": 0, "errores": 0}
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle01/cmd SYNC
andoke/lab/bafle01/state SINCRONIZANDO
andoke/lab/bafle01/sync_progress {"evento": "inicio", "zona": "bafle01"}
andoke/lab/bafle01/sync_progress {"evento": "eliminado", "archivo": "9999_obsoleto.mp3"}
andoke/lab/bafle01/sync_progress {"evento": "completado", "descargados": 0, "sin_cambios": 2, "eliminados": 1, "errores": 0}
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle01/online OFFLINE
```

## Criterio de éxito y resultado

- **Criterio de éxito:** En el primer `SYNC` deben descargarse los 2 archivos del manifiesto sin errores y regresar el estado a `DETENIDO`; en el segundo `SYNC` debe eliminarse `9999_obsoleto.mp3`, conservarse los 2 archivos vigentes sin volver a descargarlos (`sin_cambios: 2`) y reportar `OFFLINE` al detener el nodo.
- **Resultado:** **Aprobado**

## Limitaciones conocidas y siguiente verificación

- **Limitaciones:** Simulación local en `127.0.0.1` usando carpeta del PC en lugar de tarjeta microSD real por SPI, archivos de prueba ficticios y rutas/tópicos temporales de laboratorio (no contrato productivo `TEL-04`). El evento `OFFLINE` observado corresponde a cierre ordenado (`Ctrl+C`); el disparo de LWT por caída abrupta del proceso o corte de red queda inspeccionado en código y pendiente de validación en caída forzada y en ESP32 físico.
- **Siguiente verificación:** Parte B — conectar la placa ESP32 física a la red local, compilar el primer firmware base con `config.h` separado y validar comunicación MQTT y lectura de sensores físicos.