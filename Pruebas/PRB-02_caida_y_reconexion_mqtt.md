# PRB-02: Comportamiento de línea base ante caída del broker y arranque sin servidor MQTT

- **ID y nombre de la prueba:** PRB-02 — Comportamiento de línea base ante caída del broker y arranque sin servidor MQTT
- **Fecha y hora local:** 2026-12-09 15:45 (UTC-5)
- **Clasificación de evidencia:** Probado por el usuario
- **Entorno de ejecución:** Laboratorio virtual en Windows (simulador Python + broker Mosquitto local en `127.0.0.1:1884`, sin hardware físico)
- **Rama Git:** `camilo`
- **Autor / Observador:** Camilo (Equipo Hardware)

## Objetivo y alcance

Observar el comportamiento actual de `nodo01.py` sin modificaciones frente a dos fallas de conectividad: (1) caída y recuperación del broker Mosquitto en caliente mientras el nodo está activo, y (2) arranque del nodo cuando el broker se encuentra apagado.

## Archivos y versiones utilizadas

- `Configuraciones_Lab/mosquitto.conf` (listener `127.0.0.1:1884`, acceso anónimo)
- `Simulaciones/Nodo01_Python/nodo01.py` (versión base, QoS 1)
- Python 3.14.0 (entorno local `.venv` con `paho-mqtt` API v2)
- Eclipse Mosquitto 2.1.x

## Estado inicial y nodos activos

- Puerto `1884` libre al inicio (verificado con `netstat`).
- 1 broker Mosquitto local activo.
- 1 cliente suscriptor monitor en `andoke/lab/bafle01/state`.
- 1 instancia de `nodo01.py` (`bafle01`), llevada previamente a estado `REPRODUCIENDO` mediante el comando `PLAY`.

## Comandos ejecutados y tópicos usados

- **Tópico de comando:** `andoke/lab/bafle01/cmd`
- **Tópico de estado:** `andoke/lab/bafle01/state`

Secuencia ejecutada:

```text
1. Encender broker Mosquitto, monitor y bafle01.
2. Enviar PLAY a andoke/lab/bafle01/cmd -> estado pasa a REPRODUCIENDO.
3. Detener el broker Mosquitto con Ctrl+C y esperar ~5 segundos.
4. Volver a iniciar el broker Mosquitto y esperar reconexión.
5. Detener todos los procesos (bafle01, monitor y broker).
6. Ejecutar nodo01.py bafle01 con el broker apagado.
```

## Salidas observadas

- **Durante la caída del broker:**
  - Ni `bafle01` ni el suscriptor `monitor` mostraron mensajes de desconexión ni se cerraron.
- **Al volver a encender el broker (~10 segundos después):**
  - Terminal de `bafle01`:

```text
[MQTT] Conectado al broker
[ESTADO] REPRODUCIENDO
```

  - Terminal de `monitor`: volvió a recibir el estado `REPRODUCIENDO` de `bafle01`.
- **Al intentar iniciar `bafle01` con el broker apagado:**

```text
================================
COLOMBIA VIVA - ANDOKE
Nodo virtual: bafle01
================================
[MQTT] Intentando conectar...
[ERROR] No se pudo conectar: [WinError 10061] No se puede establecer una conexión ya que el equipo de destino denegó expresamente dicha conexión
```

  - El script finalizó inmediatamente sin reintentar la conexión.

## Criterio de éxito y resultado

- **Criterio de éxito:** Documentar el comportamiento real del código base para distinguir lo que ya resuelve `paho-mqtt` de las mejoras pendientes de resiliencia.
- **Resultado:** **Aprobado (línea base caracterizada)**
  - **Ya cubierto:** Reconexión automática tras corte en caliente (`loop_forever()`), preservación del estado en memoria (`REPRODUCIENDO`) y re-suscripción automática dentro de `on_connect`.
  - **Pendiente por implementar:** Registro explícito de desconexión (`on_disconnect`), bucle de reintento al arrancar sin broker disponible y configuración de LWT (`Last Will and Testament`) para detección de nodos caídos.

## Limitaciones conocidas y siguiente verificación

- **Limitaciones:** Simulación local en loopback (`127.0.0.1`), sin pérdida real de enlace Wi-Fi, sin hardware físico ESP32 y sin validación de red Mesh ni failover entre nodos.
- **Siguiente verificación:** Paso A.4 — montar un servidor HTTP local de laboratorio con manifiesto JSON y archivos de prueba para validar el flujo de sincronización remota (OTA de contenidos) que luego se portará al ESP32.