# PRB-01: Aislamiento de comandos y estados con cuatro nodos virtuales MQTT

- **ID y nombre de la prueba:** PRB-01 — Aislamiento de comandos y estados con cuatro nodos virtuales MQTT
- **Fecha y hora local:** 2026-12-09 15:06 (UTC-5)
- **Clasificación de evidencia:** Probado por el usuario
- **Entorno de ejecución:** Laboratorio virtual en Windows (simulador Python + broker Mosquitto local en `127.0.0.1:1884`, sin hardware físico)
- **Rama Git:** `camilo`
- **Autor / Observador:** Camilo (Equipo Hardware)

## Objetivo y alcance

Verificar que cuatro estaciones virtuales (`bafle01`, `bafle02`, `bafle03` y `bafle04`) pueden conectarse de forma simultánea al broker local y responder de manera independiente a comandos MQTT sin alterar el estado lógico de las demás estaciones.

## Archivos y versiones utilizadas

- `Configuraciones_Lab/mosquitto.conf` (listener `127.0.0.1:1884`, acceso anónimo)
- `Simulaciones/Nodo01_Python/nodo01.py` (argumento `NODO_ID`, QoS 1)
- Python 3.14.0 (entorno local `.venv` con `paho-mqtt` API v2)
- Eclipse Mosquitto 2.1.x

## Estado inicial y nodos activos

- Puerto `1884` libre al inicio (verificado con `netstat`).
- 1 broker Mosquitto local activo.
- 1 cliente suscriptor monitor en `andoke/lab/+/state`.
- 4 instancias de `nodo01.py` activas (`bafle01`, `bafle02`, `bafle03`, `bafle04`), todas inicializadas en estado `DETENIDO`.

## Comandos ejecutados y tópicos usados

- **Tópicos de comando:** `andoke/lab/<NODO_ID>/cmd`
- **Tópico de monitoreo de estados:** `andoke/lab/+/state`

Secuencia enviada desde `mosquitto_pub.exe`:

```text
andoke/lab/bafle01/cmd -> PLAY
andoke/lab/bafle03/cmd -> PLAY
andoke/lab/bafle03/cmd -> PAUSE
andoke/lab/bafle01/cmd -> STATUS
andoke/lab/bafle02/cmd -> STATUS
andoke/lab/bafle03/cmd -> STATUS
andoke/lab/bafle04/cmd -> STATUS
andoke/lab/bafle01/cmd -> STOP
andoke/lab/bafle03/cmd -> STOP
```

## Salidas observadas

Salida literal registrada en el suscriptor monitor (`mosquitto_sub.exe -t "andoke/lab/+/state" -v`):

```text
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle02/state DETENIDO
andoke/lab/bafle03/state DETENIDO
andoke/lab/bafle04/state DETENIDO
andoke/lab/bafle01/state REPRODUCIENDO
andoke/lab/bafle03/state REPRODUCIENDO
andoke/lab/bafle03/state PAUSADO
andoke/lab/bafle01/state REPRODUCIENDO
andoke/lab/bafle02/state DETENIDO
andoke/lab/bafle03/state PAUSADO
andoke/lab/bafle04/state DETENIDO
andoke/lab/bafle01/state DETENIDO
andoke/lab/bafle03/state DETENIDO
```

## Criterio de éxito y resultado

- **Criterio de éxito:** Al consultar `STATUS` en los cuatro nodos, `bafle01` debe reportar `REPRODUCIENDO`, `bafle03` debe reportar `PAUSADO`, y `bafle02` junto con `bafle04` deben mantenerse intactos en `DETENIDO`; tras `STOP`, todos deben quedar en `DETENIDO`.
- **Resultado:** **Aprobado**

## Limitaciones conocidas y siguiente verificación

- **Limitaciones:** Simulación lógica en un solo computador usando loopback (`127.0.0.1`), clientes anónimos y tópicos temporales de laboratorio. No valida hardware físico ESP32, reproducción real con DFPlayer Mini, escritura en microSD, contrato productivo TEL-04 ni topología Mesh.
- **Siguiente verificación:** Paso A.3 — simular la caída del broker Mosquitto con un nodo activo para observar el comportamiento actual de `nodo01.py` ante pérdida de enlace.

