# Estado y Continuidad — Colombia Viva (Andoke) — Equipo Hardware

- **Última actualización:** 2026-12-10 (UTC-5)
- **Rama activa de trabajo:** `camilo`
- **Responsable del registro:** Camilo (Equipo Hardware)
- **Propósito de este documento:** Servir como fuente de verdad técnica y guía de continuidad para los integrantes del equipo Hardware y para cualquier asistente de IA que continúe el desarrollo. Cualquier cambio futuro debe respetar la arquitectura modular y las reglas de evidencia aquí descritas.

---

## 1. Resumen del proyecto y roles

El proyecto **Colombia Viva** (Mariposario Andoke) desplegará estaciones autónomas basadas en **ESP32** dentro de una **intranet local** (sin dependencia de internet), operadas de forma coordinada por tres equipos:

- **Hardware (este repositorio):** Nodos ESP32, cableado y pinout (`HW-01`), firmware modular (`HW-02`), red resiliente / Mesh (`HW-03`), despliegue físico (`HW-04`) y guía de mantenimiento (`HW-05`).
- **Teleco:** Infraestructura de intranet, broker MQTT, API HTTP de contenidos y contrato definitivo de tópicos/endpoints (`TEL-04`, pendiente de entrega formal).
- **App / Unity:** Interfaz de control para guías (reproducción remota, cambio de modo `MANUAL`/`AUTO`, monitoreo de estado y sincronización de audios).

---

## 2. Estado real de los entregables (`HW-01` a `HW-05`)

> **Criterio estricto del equipo:** Ningún entregable se marca como cerrado hasta que sus componentes físicos reales y contratos externos estén validados. Lo construido hasta hoy constituye el **núcleo base funcional** listo para recibir los módulos finales sin reescribir la lógica.

| Entregable | Estado actual | Qué ya está construido y probado | Qué falta para cerrarlo y qué lo bloquea |
| :--- | :--- | :--- | :--- |
| **HW-01 — Diagrama eléctrico y Pinout estandarizado** | **Pendiente (bloqueado por relevamiento físico)** | Archivo `Firmware_ESP32/AndokeNodo/pins.h` desacoplado del resto del código. Definida la precaución de evitar conflictos entre bus SPI (microSD) y posibles lectores NFC SPI (evaluar NFC por I2C como PN532). | **Requiere visita a Andoke o fotos/referencias exactas** de los módulos existentes: modelo/chip de DFPlayer Mini, módulo lector microSD, fuente de alimentación/amplificador y confirmación definitiva del sensor (se planteó lector NFC con pulseras para visitantes). También falta definir y probar físicamente la estrategia de acceso/escritura en la microSD sin colisión con el DFPlayer. |
| **HW-02 — Firmware v2.0 (Control, Telemetría, Sensor y Sync)** | **En progreso avanzado (núcleo base probado en ESP32 físico)** | Arquitectura modular `AndokeNodo v0.3` validada en ESP32 físico: Wi-Fi 2.4 GHz, reconexión no bloqueante, MQTT con LWT (`ONLINE`/`OFFLINE`), telemetría JSON real (IP, RSSI, `heap_libre`, `uptime_s`), comandos (`PLAY`, `PAUSE`, `STOP`, `STATUS`, `MODE_MANUAL`, `MODE_AUTO`, `SYNC`), pulsador físico en `GPIO 4` simulando NFC (*debounce* 50 ms, *cooldown* 5 s, prioridades), retorno automático a `DETENIDO` y cliente HTTP real que descarga y parsea el manifiesto JSON. | 1) Reemplazar el cuerpo simulado de `audio_driver.h` por el driver UART real del DFPlayer Mini y detección de fin de pista (pin `BUSY` o evento UART). 2) Agregar `storage_driver.h` para escritura por bloques (chunks), cálculo MD5 y borrado de obsoletos en microSD real (flujo ya validado lógicamente en Python en `PRB-03`). 3) Reemplazar `trigger_driver.h` por el lector NFC real si se confirma. 4) Adaptar `protocolo.h` y `config.h` al contrato oficial `TEL-04` de Teleco. |
| **HW-03 — Red Mesh / Failover y Latencia** | **Pendiente (requiere 2+ placas ESP32)** | La lógica de aplicación del firmware está separada de la conexión de red para facilitar el cambio de pila si se adopta `ESP-WIFI-MESH` o `ESP-MESH-LITE`. | Disponer de al menos **2 placas ESP32 físicas** (puede probarse en laboratorio antes de ir a Andoke) para validar conectividad multi-salto/failover y medir latencia MQTT y estabilidad de descargas HTTP. |
| **HW-04 — Despliegue y Calibración en Sitio** | **Pendiente (en sitio)** | `config.h` aislado de Git para desplegar rápido cambiando solo red, broker, API y `NODO_ID`. | Instalación física en Andoke, pruebas de cobertura/distancias reales, carcasas de protección ambiental y calibración de volumen y sensores. |
| **HW-05 — Manual de Mantenimiento y Recuperación** | **Pendiente (cierre)** | Base documental ordenada en `Pruebas/` y estructura estandarizada del repositorio. | Redactar procedimientos finales de diagnóstico (LEDs, recuperación tras cortes eléctricos, cambio de SD/módulos) una vez validado el hardware final en sitio. |

---

## 3. Estructura actual del repositorio

```text
Colombia-Viva-Hardware/
├── .gitignore
├── ESTADO_Y_CONTINUIDAD_IA_COLOMBIA_VIVA_HARDWARE.md   # Este documento maestro
├── Configuraciones_Lab/
│   ├── mosquitto.conf                                  # Broker local loopback (127.0.0.1:1884) — NO modificar
│   └── mosquitto_lan.conf                              # Broker local LAN (0.0.0.0:1884) para ESP32 físico
├── Simulaciones/
│   ├── Nodo01_Python/
│   │   └── nodo01.py                                   # Línea base original Python — PRESERVAR INTACTO
│   └── Lab_Sync_HTTP/
│       ├── servidor_mock_api.py                        # Servidor HTTP mock (127.0.0.1 o 0.0.0.0:8080) + MD5
│       └── nodo_sync.py                                # Simulador Python completo (reintento, LWT, sync/borrado MD5)
├── Firmware_ESP32/
│   └── AndokeNodo/
│       ├── AndokeNodo.ino                              # Núcleo modular v0.3 (Wi-Fi, MQTT, LWT, HTTP, prioridades)
│       ├── config.example.h                            # Plantilla pública de credenciales/red (SÍ va en Git)
│       ├── config.h                                    # Credenciales locales reales (IGNORADO en .gitignore)
│       ├── protocolo.h                                 # Tópicos MQTT centralizados (temporal lab -> futuro TEL-04)
│       ├── pins.h                                      # Mapa de pines GPIO (borrador -> futuro HW-01)
│       ├── audio_driver.h                              # Interfaz de audio (mock con fin automático 8 s -> futuro DFPlayer)
│       └── trigger_driver.h                            # Interfaz de sensor (pulsador GPIO 4 sim NFC -> futuro lector NFC)
└── Pruebas/
    ├── PRB-01_cuatro_nodos_mqtt.md                     # Aislamiento de 4 nodos Python
    ├── PRB-02_caida_y_reconexion_mqtt.md               # Línea base ante caída y arranque sin broker
    ├── PRB-03_sincronizacion_http_y_lwt.md             # Sync HTTP, MD5, borrado obsoletos y presencia en Python
    ├── PRB-04_esp32_wifi_mqtt_lwt.md                   # Enlace Wi-Fi, MQTT, telemetría y LWT en ESP32 físico
    ├── PRB-05_esp32_pulsador_prioridades.md            # Pulsador físico (sim NFC), debounce, cooldown y modo manual
    └── PRB-06_esp32_fin_pista_y_http_manifiesto.md     # Fin automático de pista y consulta HTTP real en ESP32 físico
```

---

## 4. Arquitectura modular del firmware (`Firmware_ESP32/AndokeNodo/`)

El firmware está diseñado con separación de responsabilidades (equivalente a un proyecto web con `.env`, constantes de rutas y drivers desacoplados) para **no reescribir el núcleo** al pasar de laboratorio a producción en Andoke:

1. **`config.h` (ignorado en Git) y `config.example.h` (en Git):** Contienen `NODO_ID`, `WIFI_SSID`, `WIFI_PASSWORD`, `MQTT_HOST`, `MQTT_PORT`, `MQTT_USER`, `MQTT_PASSWORD`, `API_BASE_URL` y `HEARTBEAT_INTERVAL_MS`. Para cambiar de red o desplegar en Andoke, solo se edita `config.h` y se flashea.
2. **`protocolo.h`:** Define los tópicos MQTT (`TOPIC_CMD`, `TOPIC_STATE`, `TOPIC_ONLINE`, `TOPIC_TELEMETRY`, `TOPIC_SENSOR`, `TOPIC_SYNC`). Actualmente usa el prefijo temporal de laboratorio `andoke/lab/<NODO_ID>/...`. Al recibir `TEL-04`, se actualiza únicamente este archivo (y los nombres de campos JSON si Teleco los cambia).
3. **`pins.h`:** Centraliza los GPIO. Hoy define `PIN_LED_ESTADO` (`GPIO 2`) y `PIN_BOTON_PRUEBA` (`GPIO 4`). Al cerrar `HW-01`, se reemplazan aquí los pines oficiales (UART DFPlayer + `BUSY`, SPI microSD, I2C/SPI lector NFC).
4. **`audio_driver.h`:** Expone `begin()`, `play()`, `pause()`, `stop()`, `setSincronizando()`, `actualizar()`, `estado()` y `estadoTexto()`. Hoy simula por Monitor Serie con fin automático en 8 s. Al integrar hardware real, se implementa el protocolo UART del DFPlayer Mini y la lectura del pin `BUSY` dentro de esta clase sin tocar `AndokeNodo.ino`.
5. **`trigger_driver.h`:** Expone `begin(pin)`, `actualizar()` y `tipo()`. Hoy usa un pulsador con `INPUT_PULLUP` en `GPIO 4`–`GND` simulando una pulsera NFC, con *debounce* de 50 ms y *cooldown* de 5000 ms. Al confirmar el lector físico (p. ej. NFC), se sustituye la lectura interna manteniendo intacta la lógica de prioridades en `AndokeNodo.ino`.
6. **`AndokeNodo.ino` (v0.3):** Núcleo estable con reconexión no bloqueante a Wi-Fi y MQTT, publicación retenida de LWT (`ONLINE`/`OFFLINE`), telemetría cada 15 s, despacho de comandos fuera del callback para `SYNC` (usando bandera `syncPendiente` para no bloquear `PubSubClient`) y validación de prioridades (`SINCRONIZANDO` > `MODE_MANUAL` > `REPRODUCIENDO` > disparo de sensor).

### Dependencias de compilación (Arduino IDE)

- Paquete de placas: **esp32 by Espressif Systems** (placa probada: **ESP32 Dev Module**).
- Librerías externas: **`PubSubClient`** (Nick O'Leary) y **`ArduinoJson`** (Benoit Blanchon, v7.x).
- Librerías integradas usadas: `WiFi.h`, `HTTPClient.h`.

---

## 5. Registro consolidado de evidencias (`Pruebas/`)

Todas las pruebas listadas cuentan con registro literal de salidas y clasificación **Probado por el usuario**:

| ID | Alcance | Resultado | Hallazgos / Valor clave |
| :--- | :--- | :--- | :--- |
| **PRB-01** | 4 nodos Python (`bafle01`–`bafle04`) en Mosquitto local | **Aprobado** | Confirmado aislamiento de comandos y estados por tópico. |
| **PRB-02** | Caída del broker y arranque sin servidor en `nodo01.py` | **Aprobado (línea base)** | `loop_forever()` reconecta en caliente (~10 s), pero el arranque sin broker falla con `WinError 10061` y no había LWT. Motivó las mejoras en `nodo_sync.py` y `AndokeNodo`. |
| **PRB-03** | Servidor HTTP mock + `nodo_sync.py` (MD5, obsoletos, LWT) | **Aprobado** | Validada la reconciliación por manifiesto JSON: descarga inicial (`2` archivos), omisión de vigentes (`sin_cambios: 2`) y borrado de obsoletos (`9999_obsoleto.mp3`). |
| **PRB-04** | ESP32 físico + Wi-Fi 2.4 GHz + Mosquitto LAN + LWT | **Aprobado** | Conexión estable (`192.168.10.27`), `heap_libre` ~225–232 KB, respuesta a `PLAY`/`MODE_MANUAL`/`STOP` y disparo real de LWT (`OFFLINE`/`ONLINE`). |
| **PRB-05** | ESP32 físico + pulsador (`GPIO 4`–`GND`) | **Aprobado** | Validadas las 4 reglas: `disparo_play`, `ignorado_cooldown`, `ignorado_en_reproduccion` e `ignorado_modo_manual`. |
| **PRB-06** | ESP32 físico + fin automático + HTTP `GET` manifiesto | **Aprobado** | Retorno automático a `DETENIDO` sin `STOP`; lectura HTTP real de manifiesto (`2` archivos, `35712` bytes) y `heap_libre` estable (~224 KB). |

---

## 6. Reglas de continuidad para integrantes e IAs

Si otro compañero o una nueva sesión de IA continúa este trabajo, debe seguir estas pautas:

1. **Conservar intactos los archivos de línea base:** No modificar `Simulaciones/Nodo01_Python/nodo01.py` ni `Configuraciones_Lab/mosquitto.conf`.
2. **Mantener la arquitectura modular del ESP32:** No volver a mezclar credenciales, pines ni drivers físicos dentro de `AndokeNodo.ino`. Toda nueva capacidad física (microSD, DFPlayer, NFC) debe entrar como driver separado (`*_driver.h`).
3. **Proteger credenciales y datos locales:** Nunca subir `Firmware_ESP32/AndokeNodo/config.h` ni contraseñas reales al repositorio. Si se agrega una configuración nueva, actualizar primero `config.example.h`.
4. **No asumir el contrato `TEL-04` ni el pinout `HW-01`:** Seguir marcando como "convención temporal de laboratorio" los tópicos `andoke/lab/...` y rutas `/api/lab/...` hasta recibir documentación confirmada de Teleco. No cerrar `HW-01` sin ver fotos/modelos reales de los módulos en Andoke.
5. **Rigor de evidencias:** Toda prueba nueva debe guardarse en `Pruebas/PRB-XX_nombre.md` diferenciando explícitamente lo probado en hardware físico, lo simulado en PC y lo que aún queda pendiente.
6. **Seguridad eléctrica:** Indicar explícitamente desconectar el USB/alimentación de la ESP32 antes de modificar cableado en pines GPIO.
7. **Nota práctica de entorno Windows/VS Code:** Evitar pegar bloques multilínea grandes con heredocs en terminales PowerShell de VS Code (puede disparar excepciones de `PSReadLine`); crear o editar archivos largos directamente en el editor de VS Code.

---

## 7. Próximos pasos concretos (Hoja de ruta)

Orden recomendado según lo que se desbloquee primero:

1. **Relevamiento físico para cerrar `HW-01` (visita a Andoke o recolección de fotos/specs):**
   - Fotografiar y anotar referencia exacta de: módulo **DFPlayer Mini** (modelo de chip), lector **microSD**, sistema de **alimentación/amplificador/bafle** y **sensor definitivo** (confirmar si será lector NFC con pulseras y si usará I2C como PN532 o SPI como RC522).
   - Validar en banco físico el esquema de conexión entre ESP32, microSD y DFPlayer (resolviendo cómo el ESP32 escribe audios por SPI sin conflicto eléctrico/lógico con la reproducción del DFPlayer).
   - Generar el diagrama eléctrico definitivo y actualizar `pins.h`.
2. **Completar drivers físicos de `HW-02`:**
   - Implementar el driver real de DFPlayer Mini + detección de fin de pista en `audio_driver.h`.
   - Crear `storage_driver.h` para descargar archivos por bloques (chunks) desde HTTP hacia microSD real con archivo temporal `.tmp`, validación MD5 y eliminación de archivos fuera del manifiesto (replicando la lógica de `PRB-03`).
   - Integrar el driver del lector NFC real en `trigger_driver.h` si se confirma ese sensor.
3. **Alinear protocolo con Teleco (`TEL-04`):**
   - Actualizar `protocolo.h`, payload JSON y autenticación MQTT/HTTP en `config.h` cuando Teleco entregue el contrato oficial y la arquitectura del servidor de intranet.
4. **Validar resiliencia multi-nodo (`HW-03`):**
   - Con al menos 2 placas ESP32 físicas, probar comportamiento ante caídas de red, evaluar si se requiere malla (`ESP-WIFI-MESH` / `ESP-MESH-LITE`) o esquema AP/repetidores según cobertura real de Andoke, y registrar pruebas de latencia (`PRB-07+`).