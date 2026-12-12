# Colombia Viva · Hardware Andoke

**Estado al 12 de diciembre de 2026.** La rama `main` incluye **AndokeNodo v0.3**, el laboratorio virtual y los registros de banco de Camilo desde el commit [`0fc63d6`](https://github.com/Norduss/Colombia-Viva-Hardware/commit/0fc63d6c7c8bade44bac4856709a02d9717ccf08). La ESP32 de banco ya se comunica por Wi-Fi y MQTT y consulta por HTTP el catálogo de audios. La integración con los periféricos reales y la validación en Andoke siguen pendientes.

## Qué cubre el proyecto

Colombia Viva busca administrar las estaciones de audio del Mariposario Andoke desde su intranet. El diseño contempla un servidor local, una aplicación de control en Unity y estaciones ESP32 que conservan los audios en microSD para reproducirlos localmente. El plan inicial contempla cuatro estaciones. El inventario y el cableado instalado se deben confirmar en sitio.

- **Hardware** mantiene el firmware ESP32, el cableado, la integración de audio y almacenamiento, las pruebas en sitio y la documentación de mantenimiento.
- **Teleco** define la red local y sus subdominios, el broker MQTT privado, la API de audios y el contrato que usarán los equipos.
- **App / Unity** consume MQTT para órdenes, estados y presencia, y la API para gestionar contenidos. Este repositorio cubre Hardware.

En el laboratorio, MQTT transporta las órdenes y los estados. HTTP entrega el manifiesto y, en el simulador Python, los archivos. El firmware ESP32 usa el manifiesto para listar los audios. La descarga, la validación y la escritura en la tarjeta son el trabajo pendiente de esa ruta.

## Estado por entregable

| Entregable | Estado | Qué falta |
| --- | --- | --- |
| **HW-01 · Diagrama y pinout** | Pendiente de revisar el montaje. El archivo [`pins.h`](Firmware_ESP32/AndokeNodo/pins.h) describe los GPIO del banco. | Conseguir el firmware instalado, revisar el cableado real, verificar si hay soldadura o jumpers, registrar alimentación, DFPlayer y microSD, y documentar el pinout de los bafles. |
| **HW-02 · Firmware v2.0** | En desarrollo. El núcleo v0.3 tiene pruebas de comunicación y disparo en una ESP32 física de banco. | Compilar el commit integrado desde una copia limpia, conectar el DFPlayer y la microSD reales, validar comandos de pista y volumen, y adaptar los mensajes y rutas al contrato TEL-04. |
| **HW-03 · Red mesh y failover** | Pendiente en sitio. El firmware reintenta con la red y el broker configurados. | Auditar la topología actual de la intranet. Con al menos dos ESP32, comprobar si existe una ruta alternativa cuando cae el enlace principal y medir recuperación de MQTT y HTTP. |
| **HW-04 · Nodos calibrados en sitio** | Pendiente. Hay una plantilla para configurar cada nodo. | Hacer el piloto con un bafle, instalar y configurar el resto, comprobar cobertura y calibrar audio y demás periféricos definidos para el despliegue. |
| **HW-05 · Protocolo de mantenimiento** | Pendiente de cierre. Ya hay registros de pruebas y guía de continuidad. | Con el montaje final validado, documentar diagnóstico, recuperación tras cortes, reemplazo de componentes y prueba continua de 48 a 72 horas. |

### Dependencias de Teleco

| Fase | Entregable | Información que necesita Hardware |
| --- | --- | --- |
| 1 · Base y arquitectura | **TEL-01 · Red y subdominios locales** | Acceso a la intranet para el piloto, topología, direccionamiento y resolución de los servicios desde la ESP32. |
| 2 · Infraestructura y contrato | **TEL-02 · Broker MQTT privado** | Dirección, puerto, autenticación y permisos por nodo. |
| 2 · Infraestructura y contrato | **TEL-03 · API REST y gestor de audios** | URL base, acceso al manifiesto, rutas de descarga, autenticación y datos de integridad. |
| 2 · Infraestructura y contrato | **TEL-04 · Contrato API y MQTT** | Identidad por estación, tópicos, comandos, estados, formato de mensajes y esquema del manifiesto acordados entre los equipos. |

Los tópicos `andoke/lab/<NODO_ID>/...` y las rutas `/api/lab/...` son las convenciones del laboratorio. Antes de configurar el piloto, hace falta contrastarlas con el contrato de Teleco y con el firmware que corre hoy en los bafles.

## Evidencia de pruebas

| Prueba | Entorno | Resultado registrado |
| --- | --- | --- |
| [PRB-01](Pruebas/PRB-01_cuatro_nodos_mqtt.md) | Cuatro nodos Python y Mosquitto local | Los comandos y estados de cada estación quedaron aislados por tópico MQTT. |
| [PRB-02](Pruebas/PRB-02_caida_y_reconexion_mqtt.md) | Nodo Python original y Mosquitto local | El nodo se reconectó cuando el broker volvió durante la ejecución. Si arrancaba con el broker apagado, registraba un error y terminaba. |
| [PRB-03](Pruebas/PRB-03_sincronizacion_http_y_lwt.md) | Nodo Python, API simulada y carpeta como SD | Descarga de dos archivos ficticios por bloques con validación de tamaño y MD5. Una segunda sincronización conservó los vigentes y retiró un obsoleto. Se observó presencia MQTT en un cierre ordenado. |
| [PRB-04](Pruebas/PRB-04_esp32_wifi_mqtt_lwt.md) | ESP32 física de banco y Mosquitto en LAN | Wi-Fi 2,4 GHz, MQTT, órdenes `PLAY`, `MODE_MANUAL` y `STOP`, telemetría real y presencia `OFFLINE` / `ONLINE` ante desconexión, recuperación o reinicio. |
| [PRB-05](Pruebas/PRB-05_esp32_pulsador_prioridades.md) | ESP32 física de banco con pulsador | Se observó el disparo automático y el bloqueo por intervalo mínimo de 5 s, reproducción o modo manual. El antirrebote está configurado en 50 ms. |
| [PRB-06](Pruebas/PRB-06_esp32_fin_pista_y_http_manifiesto.md) | ESP32 física de banco y API simulada en LAN | El estado regresó a `DETENIDO` al vencer el temporizador de audio. La placa consultó por HTTP un manifiesto con dos archivos y reportó pendiente la escritura en SD. |

En la revisión del 12 de diciembre se repitieron en una copia temporal el aislamiento de cuatro nodos, la descarga con MD5, la conservación de archivos vigentes y el borrado de un obsoleto. También se comprobó el `OFFLINE` por LWT al terminar abruptamente el nodo virtual, el retorno a `ONLINE` al reiniciar y el reintento de `nodo_sync.py` hasta que el broker arrancó. Los resultados de placa corresponden a los registros de banco de Camilo.

## Qué falta probar

### En banco

- Compilar [`AndokeNodo.ino`](Firmware_ESP32/AndokeNodo/AndokeNodo.ino) desde una copia limpia para **ESP32 Dev Module**. Se usa el paquete de placas de Espressif, `PubSubClient` y `ArduinoJson` 7.x. Copiar [`config.example.h`](Firmware_ESP32/AndokeNodo/config.example.h) a `config.h` y mantener esa configuración local.
- Con el cableado confirmado, verificar reproducción real, pausa, parada, volumen, selección de pista y detección de fin de pista con el DFPlayer. El controlador actual simula la reproducción, la pausa y la parada, y usa un temporizador para el fin de pista.
- Validar el flujo de descarga y escritura en microSD, incluida la recuperación ante descarga interrumpida, manifiesto inválido o hash incorrecto. Antes de portar la rutina Python, revisar el orden de reemplazo y borrado. Actualmente elimina los obsoletos antes de completar todas las descargas y toma un manifiesto sin `archivos` como una lista vacía.

### En Andoke

1. Conseguir el firmware de los bafles y registrar el montaje y la topología encontrados antes de decidir qué se reutiliza.
2. Preparar un piloto con **un bafle**. Confirmar que la ESP32 entra a la intranet, conecta al broker, publica presencia y telemetría, responde a un comando acordado y consulta el manifiesto de su estación en la API de Teleco.
3. Probar la ruta alternativa entre nodos cuando cae el enlace principal. Registrar tiempos de recuperación y comprobar que MQTT y HTTP vuelven a funcionar. En banco se observó la recuperación de presencia con el mismo broker.
4. Una vez integrado el audio real, extender a las demás estaciones, calibrar en sitio y registrar recuperación ante cortes y funcionamiento continuo para el protocolo de mantenimiento.

**NFC queda en pausa.** El pulsador se conserva para banco. El cambio de los sensores actuales a lectores NFC con manillas sigue pendiente de definición. La primera prueba de comunicación puede hacerse por MQTT con el disparo físico deshabilitado en el piloto. El firmware actual inicia en modo automático y lee el pulsador de banco.

## Reproducir la prueba virtual

Con Python, `paho-mqtt` 2.x y Mosquitto instalados, ejecutar desde la raíz en terminales separadas. Los ejecutables de Mosquitto deben estar en el `PATH` o invocarse por su ruta completa. Usar una copia de trabajo desechable para repetir la descarga inicial con `Simulaciones/Lab_Sync_HTTP/sd_virtual/bafle01` vacía. El repositorio trae archivos ficticios precargados y el simulador puede reemplazar o eliminar archivos en esa carpeta.

```powershell
# Terminal 1 · Broker MQTT local
mosquitto -c Configuraciones_Lab/mosquitto.conf

# Terminal 2 · API y archivos de prueba
python Simulaciones/Lab_Sync_HTTP/servidor_mock_api.py

# Terminal 3 · Nodo virtual
python Simulaciones/Lab_Sync_HTTP/nodo_sync.py bafle01

# Terminal 4 · Monitor MQTT
mosquitto_sub -h 127.0.0.1 -p 1884 -t "andoke/lab/bafle01/#" -v

# Terminal 5 · Solicitar sincronización
mosquitto_pub -h 127.0.0.1 -p 1884 -t andoke/lab/bafle01/cmd -m SYNC
```

El monitor debe mostrar `ONLINE`, el paso por `SINCRONIZANDO`, el resultado en `sync_progress` y el retorno a `DETENIDO`. Con la carpeta de SD virtual inicialmente vacía, la primera ejecución descarga dos archivos. En la siguiente, el nodo debe reportarlos como vigentes.

## Dónde está cada cosa

- [`Firmware_ESP32/AndokeNodo/`](Firmware_ESP32/AndokeNodo/) · Sketch, plantilla de configuración, tópicos, pines y controladores de banco.
- [`Simulaciones/`](Simulaciones/) · Nodo original en Python, simulación Wokwi y laboratorio HTTP.
- [`Configuraciones_Lab/`](Configuraciones_Lab/) · Broker local para simulación y configuración LAN para banco.
- [`Pruebas/`](Pruebas/) · Procedimiento y salidas de PRB-01 a PRB-06.
- [Guía de continuidad](Documentacion/ESTADO_Y_CONTINUIDAD_IA_COLOMBIA_VIVA_HARDWARE.md) · Registro técnico de la rama de trabajo anterior a su integración en `main`.
