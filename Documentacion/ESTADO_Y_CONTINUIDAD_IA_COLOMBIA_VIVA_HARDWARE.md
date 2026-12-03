# Colombia Viva – Equipo Hardware
## Estado del desarrollo y guía de continuidad para asistentes de IA

**Fecha de actualización:** 19 de noviembre de 2026  
**Equipo al que corresponde este documento:** Hardware (ESP32, red Mesh y audio)

## 1. Propósito de este documento

Este documento transmite el contexto técnico, el estado verificado, las decisiones pendientes y la forma de trabajo del Equipo Hardware de Colombia Viva. Un asistente que lo use debe continuar desde los archivos existentes y las pruebas ya completadas. Debe distinguir los resultados observados de los objetivos todavía no validados.

El usuario trabaja en Windows, organiza el proyecto con Visual Studio Code y está aprendiendo las tecnologías del proyecto. Necesita instrucciones concretas, pasos pequeños, rutas completas, comandos copiables y explicación de cómo reconocer el resultado. Avanzar una tarea verificable a la vez. Después de dar un paso para que el usuario lo ejecute, esperar su resultado antes de dar por confirmada la prueba o pasar a otra acción dependiente.

## 2. Límite de trabajo y reglas de continuidad

El usuario indicó que todo el trabajo de este proyecto debe realizarse exclusivamente dentro de:

```text
C:\Users\scfb1\OneDrive\Documentos\Andoke\Colombia Viva\Hardware
```

Mantener dentro de esa carpeta todas las lecturas de proyecto, inspecciones, modificaciones, documentos, artefactos y pruebas futuras. No escribir, copiar, mover ni crear artefactos en otras ubicaciones. No cambiar servicios, firewall, variables de entorno, registros ni configuración general de Windows. No iniciar procesos en segundo plano que el usuario no pueda identificar o detener.

No asumir que un servicio o proceso sigue ejecutándose porque funcionó en una sesión anterior. Inspeccionar el estado actual antes de depender de él. No detener un proceso existente sin identificarlo y sin preservar el trabajo activo del usuario. Si una prueba temporal inicia un proceso, documentar con claridad cómo termina y cerrar únicamente el proceso iniciado por esa prueba, salvo que el usuario solicite dejarlo ejecutándose.

No hacer pasar una simulación por prueba física. Registrar las comprobaciones con una de estas etiquetas:

- **Probado por el usuario:** el usuario informó que vio el resultado en su propia terminal o simulador.
- **Probado en el laboratorio virtual:** una prueba del simulador Python, Mosquitto local o Wokwi observó el resultado. No demuestra el comportamiento del equipo físico.
- **Inspeccionado en código:** el contenido del archivo confirma la lógica, pero no se ejecutó una prueba.
- **Pendiente:** todavía no se ha implementado o comprobado.
- **Dependencia externa al equipo:** requiere un acuerdo, insumo o acción de Teleco, App/Unity, coordinación o acceso físico a Andoke.

## 3. Alcance del proyecto

Colombia Viva busca administrar estaciones de audio desde un computador central en el Mariposario y Centro de Ciencias Andoke. El sistema completo propone una aplicación Unity, un broker MQTT privado, una API local de audios y nodos ESP32 conectados a módulos de reproducción. Cada nodo debe recibir órdenes, informar su estado, mantener audios locales y, según la arquitectura que se acuerde, recuperarse de cortes de conexión.

La responsabilidad de este espacio de trabajo es el **Equipo Hardware**. Sus metas oficiales son HW-01 a HW-05. El laboratorio actual comienza con la comunicación lógica entre simuladores Python y Mosquitto. Todavía no es el firmware v2.0 terminado ni una instalación de producción.

Arquitectura propuesta de alto nivel:

```text
Unity en el computador central
    ├── MQTT: comandos, confirmaciones, estados y telemetría
    └── API HTTP local: manifiestos y transferencia de archivos
                ↓
          ESP32 por estación
          ├── DFPlayer Mini por UART para reproducir audio
          ├── microSD para almacenar las pistas
          └── sensores, si se confirma su alcance y modelo
```

El diagrama anterior expresa la intención de integración. No certifica que los módulos actuales permitan compartir o actualizar su tarjeta microSD. El audio debe ejecutarse desde almacenamiento local del nodo. MQTT transporta mensajes de control pequeños, no la transmisión continua del audio.

## 4. Estructura actual de `Hardware`

La estructura observada hasta el 19 de noviembre de 2026 es:

```text
Hardware/
├── .venv/
├── Configuraciones_Lab/
│   └── mosquitto.conf
├── Documentacion/
│   └── ESTADO_Y_CONTINUIDAD_IA_COLOMBIA_VIVA_HARDWARE.md
├── Firmware_ESP32/
├── Pruebas/
└── Simulaciones/
    ├── Nodo01_Python/
    │   └── nodo01.py
    └── Nodo01_Wokwi/
        ├── diagram.json
        └── sketch.ino
```

Las carpetas `Firmware_ESP32` y `Pruebas` estaban vacías al momento de la inspección. El entorno `.venv` existe. Se excluye del listado anterior su contenido interno porque no forma parte del código fuente del proyecto. No borrar ni regenerar el entorno sin una razón concreta.

## 5. Archivos existentes y qué hacen

### 5.1 `Simulaciones/Nodo01_Python/nodo01.py`

Es un nodo de audio virtual escrito en Python con Paho MQTT. Un argumento de línea de comandos define la identidad del nodo. Si se omite, la identidad predeterminada es `bafle01`.

El script configura:

```text
Broker:          127.0.0.1
Puerto:          1884
Cliente MQTT:    andoke_lab_<NODO_ID>
Comandos:        andoke/lab/<NODO_ID>/cmd
Estados:         andoke/lab/<NODO_ID>/state
Estado inicial:  DETENIDO
QoS de este lab: suscripción y publicación a QoS 1
```

Comportamiento implementado:

- `PLAY` asigna el estado `REPRODUCIENDO`.
- `PAUSE` asigna `PAUSADO` cuando el estado actual es `REPRODUCIENDO`. Si ya estaba en otro estado, mantiene el estado existente y vuelve a publicarlo.
- `STOP` asigna `DETENIDO`.
- `STATUS` deja el estado sin cambios y lo vuelve a publicar.
- Los comandos se limpian de espacios y se convierten a mayúsculas.
- Un comando desconocido genera un mensaje de error en la consola y no publica un nuevo estado.
- Al conectarse, el nodo se suscribe a su tópico de comandos y publica su estado inicial.
- Ctrl+C detiene la simulación y solicita desconectar el cliente MQTT.

El script simula estados. No controla un ESP32, no reproduce audio, no accede a microSD, no se conecta a una API y no implementa sensores, Mesh, failover ni protocolo JSON.

### 5.2 `Configuraciones_Lab/mosquitto.conf`

Configuración del broker de laboratorio:

```text
listener 1884 127.0.0.1
protocol mqtt
listener_allow_anonymous true
```

Está limitada a conexiones del mismo computador y permite clientes anónimos. Se usa para las pruebas locales. No es la configuración de producción indicada por Teleco. La infraestructura final necesitará un contrato, credenciales, permisos MQTT y la configuración de seguridad que el equipo acuerde.

### 5.3 `Simulaciones/Nodo01_Wokwi/sketch.ino`

Representa el estado de un ESP32 simulado usando comandos escritos en el monitor serie. Implementa `PLAY`, `STOP` y `STATUS`. `PLAY` y `STOP` cambian una variable booleana, y `STATUS` muestra `REPRODUCIENDO` o `DETENIDO`.

No usa MQTT, no controla un DFPlayer, no reproduce una pista y no implementa `PAUSE`, API, microSD, sensores ni Mesh. La existencia del archivo no significa que Wokwi esté conectado al Mosquitto del computador.

### 5.4 `Simulaciones/Nodo01_Wokwi/diagram.json`

Diagrama mínimo con un ESP32 DevKit y conexiones del monitor serie. No incluye módulos físicos de audio, SD o sensores.

## 6. Entorno de trabajo informado

El contexto de proyecto registrado por el usuario indica lo siguiente:

- Windows y Visual Studio Code son el entorno de trabajo.
- Python 3.14.0 fue instalado y comprobado en el laboratorio.
- Existe un entorno virtual en `Hardware\.venv`.
- Paho MQTT fue instalado en ese entorno y se comprobó que se podía importar.
- Eclipse Mosquitto 2.1.2 está instalado en `C:\Program Files\mosquitto`.
- El usuario comprobó en una prueba anterior la publicación y suscripción entre terminales.

Estos datos describen el historial comunicado por el usuario. No garantizan por sí solos que las instalaciones, el broker o las terminales continúen activos en una sesión futura. El puerto 1884 debe comprobarse cada vez que se retome el laboratorio.

## 7. Trabajo completado y evidencia

### 7.1 Prueba Wokwi

**Estado: probada por el usuario, según el contexto de continuidad.** El usuario indicó que la simulación básica por monitor serie funcionaba para `PLAY`, `STOP` y `STATUS`. Representa cambio lógico de estado, no reproducción real ni conectividad MQTT.

### 7.2 Broker Mosquitto

**Estado: probado por el usuario previamente y reutilizado en las pruebas recientes.** El usuario inició Mosquitto con la configuración local. En una sesión posterior ejecutó el comando desde `Andoke` en vez de `Hardware`, por lo que la ruta relativa no existía desde ese directorio. La instrucción correcta es cambiar a `Hardware` o proporcionar una ruta completa al archivo de configuración.

### 7.3 Un nodo Python

**Estado: probado por el usuario en VS Code.** Tras iniciar el broker, el nodo `bafle01` se conectó. El usuario envió `PLAY`, después `STATUS`, `PAUSE` y `STOP`. Confirmó que el suscriptor MQTT recibió `REPRODUCIENDO`, `PAUSADO` y `DETENIDO`, según la transición solicitada. Esto validó comandos y estados del simulador local.

### 7.4 Dos nodos virtuales independientes

**Estado: probado en el laboratorio virtual.** Se modificó `nodo01.py` para aceptar un ID como argumento y generar un `client_id` y tópicos distintos para cada estación. La prueba conectó `bafle02` junto al broker ya activo. `PLAY` en `bafle02` produjo `REPRODUCIENDO`; `STATUS` en `bafle01` devolvió `DETENIDO`; `STOP` dejó `bafle02` en `DETENIDO`.

La prueba automatizada detectó un broker preexistente en el puerto 1884 y lo dejó intacto. Cerró el proceso de `bafle02` que ella misma inició. Al final observó el puerto 1884 todavía abierto. Eso solo describe el momento de esa prueba, no el estado actual del PC.

### 7.5 Archivos modificados

El cambio de código realizado en el trabajo reciente fue únicamente en:

```text
Simulaciones/Nodo01_Python/nodo01.py
```

Se añadió `import sys`, un argumento de ID con valor predeterminado `bafle01`, un `client_id` distinto por nodo y una impresión del ID seleccionado. El archivo presente en el proyecto es la referencia más fiable para su código actual.

Hasta el momento de esta actualización, no había un informe de pruebas guardado en la carpeta `Pruebas`. Las evidencias descritas arriba son resultados observados en simulador o comunicados en la conversación, no capturas, reportes firmados ni pruebas de aceptación de los entregables oficiales.

### 7.6 Secuencia histórica y errores resueltos

La conversación de trabajo siguió esta secuencia. No se registraron fechas exactas para los primeros pasos:

1. El usuario terminó la prueba básica de ESP32 por el monitor serie de Wokwi.
2. Instaló y configuró Mosquitto para pruebas locales en el puerto 1884 y verificó publicación/suscripción entre terminales.
3. Se creó el nodo `nodo01.py` con Paho MQTT. La primera conexión devolvió `WinError 10061`, que indica que el intento no llegó a un broker escuchando en ese puerto.
4. Se confirmó que el puerto estaba cerrado, se inició Mosquitto desde `Hardware` y se completó la conexión MQTT dentro de la prueba local. Un intento lanzado desde un entorno aislado recibió `WinError 10013` al abrir el socket. Una ejecución autorizada en el entorno local permitió continuar sin cambiar la seguridad de Windows.
5. El usuario volvió a iniciar el broker desde Visual Studio Code, arrancó `bafle01`, envió `PLAY`, escuchó el tópico de estados en una terminal separada y comprobó `STATUS`, `PAUSE` y `STOP`.
6. Se cambió el script para que `NODO_ID` pueda recibirse como argumento y para que cada ID tenga `client_id` y tópicos MQTT propios.
7. Una prueba posterior conectó `bafle02` al broker ya activo. Verificó `PLAY` en `bafle02`, `STATUS` sin cambio en `bafle01` y `STOP` en `bafle02`.
8. En otro momento el usuario intentó iniciar Mosquitto con `.\Configuraciones_Lab\mosquitto.conf` desde `C:\Users\scfb1\OneDrive\Documentos\Andoke`. La ruta relativa se resolvió desde la carpeta equivocada. La solución fue cambiar el directorio actual a la carpeta `Hardware` y ejecutar allí el comando del broker.

La última observación automatizada encontró el puerto 1884 abierto, evitó sustituir el broker y dejó ese broker preexistente activo. El estado presente de Windows no fue comprobado al crear este documento; comprobarlo en la siguiente sesión antes de dar instrucciones que dependan de procesos activos.

## 8. Entregables oficiales del Equipo Hardware

### HW-01: Diagrama electrónico y pinout estandarizado

El entregable debe representar un montaje replicable para las estaciones e incluir ESP32, DFPlayer Mini, módulo o lector microSD, tarjeta, salida de audio AUX, parlante activo, alimentación y sensores si estos quedan en alcance.

**Estado: pendiente.** Faltan inventario y modelos exactos, fotografías de los montajes, conexiones actuales, GPIO, características de alimentación, modelos de sensores y verificación física. El problema prioritario es confirmar cómo el ESP32 escribirá audios en la tarjeta que usa el DFPlayer. No asumir que un lector SPI y un DFPlayer pueden compartir la tarjeta simultáneamente sin comprobarlo.

### HW-02: Firmware v2.0 para ESP32

El entregable descrito incluye firmware compilable y documentado con MQTT, órdenes y respuestas, descarga y eliminación de archivos por HTTP, escritura en SD por bloques, integridad, sensores con debounce, telemetría y conectividad resiliente.

**Estado: fundamentos lógicos parciales en simulación.** Existe un simulador Python de estados y un sketch Wokwi por monitor serie. Todavía no hay firmware v2.0 integrado, compilado o validado en un ESP32 físico. Este entregable depende de cerrar HW-01 y recibir el contrato MQTT/API TEL-04.

### HW-03: Pruebas de red Mesh / failover

El criterio pide demostrar reconexión al perder el enlace directo, y medir latencia MQTT y transferencia HTTP a través de saltos.

**Estado: pendiente.** No se ha elegido o validado la arquitectura. La comunicación de dos simuladores Python con un broker local no prueba Mesh, cobertura inalámbrica, rutas entre ESP32 ni failover.

### HW-04: Nodos desplegados y calibrados en sitio

El criterio incluye instalación en las ubicaciones del mariposario, calibración de ganancia, sensores y protección ambiental.

**Estado: pendiente y dependiente de acceso físico, mapa y hardware.** El usuario indicó que no puede acudir fácilmente a Andoke para probar con frecuencia. El laboratorio virtual adelanta el comportamiento lógico, pero la instalación y calibración deben realizarse con las unidades reales.

### HW-05: Protocolo de mantenimiento y recuperación

Debe explicar señales LED, diagnóstico, recuperación del firmware, mantenimiento de la tarjeta SD y sustitución de una unidad fallida.

**Estado: pendiente.** Documentar el procedimiento tras definir el hardware, los indicadores y los pasos de recuperación que se hayan comprobado.

**Conclusión de estado:** ninguno de los entregables HW-01 a HW-05 está completo. El avance concreto consiste en un laboratorio local, una simulación Wokwi básica y una prueba MQTT satisfactoria de estados con dos nodos Python.

## 9. Dependencias con los otros equipos

### Teleco

El hardware necesita el entregable **TEL-04**, el contrato acordado de tópicos MQTT, payloads JSON, autenticación, endpoints de API, manifiestos, rutas de descarga e integridad. Mientras no se entregue, `andoke/lab/<ID>/cmd` y `andoke/lab/<ID>/state` son convenciones temporales del laboratorio. No adoptarlas como contrato de producción.

Teleco también debe definir la infraestructura final. Los documentos proponen broker privado, API REST y gestor de archivos en una intranet local. Los nombres de dominio y detalles de red son propuestas hasta su despliegue y comprobación.

### App / Unity

Unity enviará órdenes y consultará telemetría mediante los tópicos y payloads acordados. La integración depende del contrato de Teleco y de compatibilidad con el firmware final. No se ha probado integración Unity–ESP32 en este espacio de trabajo.

### Coordinación del proyecto

Los antecedentes describen cuatro estaciones en algunos lugares, mientras que los nuevos planes hablan de cuatro a cinco nodos y de una unidad adicional de laboratorio. También hay diferencias sobre cuándo entran sensores. Confirmar número final, sensores y prioridades con la coordinación antes de convertir esas cantidades o funciones en requisitos de firmware definitivos.

## 10. Decisiones técnicas todavía abiertas

1. **Tarjeta SD y DFPlayer:** cómo leer y escribir los archivos de manera segura con el hardware real, incluida la posible contención de buses o acceso simultáneo.
2. **Mesh:** elegir y probar una arquitectura compatible con la topología real. Se han nombrado ESP-WIFI-MESH, ESP-MESH-LITE y STA + SoftAP con enrutamiento como alternativas a estudiar, no decisiones tomadas.
3. **Identidad y cantidad de estaciones:** cerrar el número de unidades y el esquema definitivo de IDs.
4. **Sensores:** decidir tipo, pines, prioridad con órdenes manuales, debounce, cooldown y modo de operación.
5. **Audio:** formatos, frecuencia y tasa de bits admitidos, límites de nombre, organización de carpetas y pista asignada por estación.
6. **Integridad y sincronización:** Teleco y Hardware deben acordar manifiesto, tamaño, checksum/hash, versión, borrado seguro, actualización interrumpida y recuperación.
7. **Contrato MQTT:** tópicos y ejemplos difieren entre documentos. TEL-04 debe resolver payloads, QoS, confirmaciones, estados, LWT/heartbeat, autenticación y permisos.
8. **Funcionamiento ante cortes:** el objetivo es que el contenido ya almacenado pueda reproducirse aunque falten Internet o el servidor central. La operación exacta durante cortes de Wi-Fi, broker o ruta Mesh requiere diseño y prueba.

Una decisión que requiera una prueba física o un acuerdo con otro equipo debe quedar marcada como pendiente. No fabricar especificaciones de componentes ni presentar ejemplos de los documentos como opciones aprobadas.

## 11. Secuencia de trabajo recomendada

Avanzar por bloques pequeños. Cada bloque debe dejar claro el archivo, el objetivo, el comando, la salida esperada, el resultado observado y la limitación de la prueba.

1. Revisar el estado actual del broker y de las terminales existentes, sin detener procesos a ciegas.
2. Completar la prueba lógica con cuatro nodos Python independientes, asegurando que una orden para un ID no cambie los otros tres.
3. Guardar el procedimiento y resultado de esa prueba dentro de `Pruebas` con fecha, comandos, condiciones y limitaciones.
4. Simular una falla de conexión y observar qué hace el nodo actual. Separar el comportamiento ya existente de la reconexión que todavía habría que implementar.
5. Preparar una simulación controlada de servidor y manifiesto para el flujo de descarga. No usar archivos de audio privados ni cambiar firmware físico en este paso.
6. Antes de diseñar escritura SD definitiva, conseguir modelos y fotos de módulos, pinout actual y confirmación sobre cómo accede el DFPlayer a la memoria.
7. Recibir TEL-04 y adaptar el simulador al contrato acordado. Mantener cualquier modo de laboratorio claramente separado de la configuración productiva.
8. Diseñar y desarrollar el firmware físico por módulos solo cuando se confirmen pinout, almacenamiento, sensores y contrato. Compilar y validar cada cambio con el equipo disponible, anotando qué requiere hardware real.
9. Planear HW-03 y HW-04 con mapa, distancias, alimentación, ambiente, acceso a unidades y medidas de aceptación.
10. Escribir HW-05 después de que los indicadores y procedimientos de recuperación existan y se hayan probado.

El usuario pidió un acompañamiento paso a paso. La secuencia es una hoja de ruta, no una solicitud para ejecutar todos los pasos en una sola respuesta. Dar únicamente el paso inmediato que corresponda al estado actual y esperar el resultado cuando la acción dependa de una interacción del usuario.

## 12. Comandos del laboratorio conocidos

Abrir una terminal PowerShell en VS Code y cambiar primero a la carpeta del proyecto:

```powershell
Set-Location -LiteralPath "C:\Users\scfb1\OneDrive\Documentos\Andoke\Colombia Viva\Hardware"
```

Iniciar Mosquitto en una terminal y dejar esa terminal abierta:

```powershell
& "C:\Program Files\mosquitto\mosquitto.exe" -c ".\Configuraciones_Lab\mosquitto.conf" -v
```

Iniciar `bafle01` en otra terminal:

```powershell
Set-Location -LiteralPath "C:\Users\scfb1\OneDrive\Documentos\Andoke\Colombia Viva\Hardware"
.\.venv\Scripts\python.exe .\Simulaciones\Nodo01_Python\nodo01.py
```

Iniciar otro ID en su propia terminal:

```powershell
.\.venv\Scripts\python.exe .\Simulaciones\Nodo01_Python\nodo01.py bafle02
```

Publicar un comando a `bafle01`:

```powershell
& "C:\Program Files\mosquitto\mosquitto_pub.exe" -h 127.0.0.1 -p 1884 -t "andoke/lab/bafle01/cmd" -m "PLAY"
```

Suscribirse a los estados de `bafle01`:

```powershell
& "C:\Program Files\mosquitto\mosquitto_sub.exe" -h 127.0.0.1 -p 1884 -t "andoke/lab/bafle01/state" -v
```

Desde el directorio `Andoke` el comando de Mosquitto que usa una ruta relativa a `Hardware` no encuentra `Configuraciones_Lab`. Se debe usar `Set-Location` como arriba o proporcionar la ruta completa de la configuración.

Si el script devuelve `[WinError 10061]`, comprobar primero que Mosquitto esté abierto y escuchando en 1884. Ese error ya ocurrió cuando no había broker en el puerto. Si aparece `[WinError 10013]` en un proceso ejecutado por un entorno aislado, puede ser un bloqueo de permisos de socket del propio entorno; comunicarlo y usar una vía autorizada, sin cambiar firewall ni seguridad de Windows.

## 13. Estructura propuesta para evidencias

Guardar evidencias futuras exclusivamente bajo `Hardware\Pruebas`. Cada registro debería incluir:

- ID y nombre de la prueba.
- Fecha y hora local de la prueba.
- Objetivo y alcance.
- Si fue Wokwi, simulador Python, broker local o hardware físico.
- Archivos y versiones utilizadas.
- Estado inicial y número de nodos activos.
- Comandos ejecutados y tópicos usados.
- Salidas observadas y criterio de éxito.
- Resultado: aprobado, fallido o inconcluso.
- Limitaciones conocidas y siguiente verificación.
- Autor o persona que observó la ejecución.

No declarar una prueba completa basándose solamente en el código esperado. Registrar la salida real observada y distinguir evidencia de usuario de ejecución hecha por un asistente.

## 14. Instrucciones operativas para el siguiente asistente

1. Usar esta carpeta como raíz del trabajo. No crear artefactos fuera de ella.
2. Revisar los archivos existentes antes de editarlos. Preservar `nodo01.py`, la configuración y el sketch que ya existen.
3. Identificar primero qué está probado, por quién y en qué tipo de entorno.
4. No llamar “audio reproduciéndose” a un cambio de variable Python. Es un estado lógico simulado.
5. No llamar “Mesh” a dos clientes conectados directamente al mismo broker local.
6. No tratar los tópicos de laboratorio como contrato TEL-04.
7. No inventar pinout, modelo de módulo, formatos finales, credenciales, rutas API o cantidad definitiva de estaciones.
8. Explicar el objetivo y el resultado esperado en español claro. Dar comandos exactos y un paso verificable a la vez.
9. Mantener una bitácora de decisiones y resultados en `Documentacion` o `Pruebas`, según corresponda.
10. Actualizar este documento cuando cambie de forma verificada el estado, la arquitectura, las dependencias o el próximo paso. Evitar marcar tareas completas solo porque se creó un archivo.

## 15. Resumen breve para recuperar el contexto

El trabajo práctico actual es un laboratorio de control MQTT local. `nodo01.py` representa una estación virtual y admite IDs distintos. El usuario probó `bafle01` manualmente con `PLAY`, `STATUS`, `PAUSE` y `STOP`. También se comprobó en una prueba del laboratorio que `bafle02` podía reproducir su estado lógico sin modificar el estado detenido de `bafle01`. El broker del laboratorio usa puerto 1884 en loopback y clientes anónimos. Wokwi solo tiene una prueba de comandos por serie.

No se ha entregado todavía ningún entregable oficial HW-01 a HW-05. Las mayores dependencias son definir el pinout y el acceso a la microSD, recibir el contrato TEL-04, elegir y validar Mesh, cerrar alcance de sensores y estaciones, y acceder posteriormente al hardware y al sitio. Continuar de una tarea en una, documentando las pruebas y sus límites.
