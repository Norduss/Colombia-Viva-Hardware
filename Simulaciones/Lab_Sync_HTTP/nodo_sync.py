import hashlib
import json
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

import paho.mqtt.client as mqtt

# ==========================================
# COLOMBIA VIVA - LABORATORIO HARDWARE
# Nodo virtual con sincronizacion HTTP, reintento al arranque y LWT
# Convenciones temporales de laboratorio, NO contrato TEL-04
# ==========================================

NODO_ID = sys.argv[1] if len(sys.argv) > 1 else "bafle01"

BROKER = "127.0.0.1"
PUERTO_MQTT = 1884
API_BASE = "http://127.0.0.1:8080"
CHUNK_SIZE = 4096

TOPICO_COMANDOS = f"andoke/lab/{NODO_ID}/cmd"
TOPICO_ESTADO = f"andoke/lab/{NODO_ID}/state"
TOPICO_ONLINE = f"andoke/lab/{NODO_ID}/online"
TOPICO_SYNC = f"andoke/lab/{NODO_ID}/sync_progress"

BASE_DIR = Path(__file__).resolve().parent
CARPETA_SD = BASE_DIR / "sd_virtual" / NODO_ID

estado = "DETENIDO"


def calcular_md5(ruta_archivo: Path) -> str:
    md5 = hashlib.md5()
    with ruta_archivo.open("rb") as f:
        for bloque in iter(lambda: f.read(CHUNK_SIZE), b""):
            md5.update(bloque)
    return md5.hexdigest()


def publicar_estado(client):
    client.publish(TOPICO_ESTADO, estado, qos=1)
    print(f"[ESTADO] {estado}")


def publicar_sync(client, datos: dict):
    payload = json.dumps(datos, ensure_ascii=False)
    client.publish(TOPICO_SYNC, payload, qos=1)
    print(f"[SYNC] {payload}")


def descargar_por_bloques(url_completa: str, destino: Path, tamano_esperado: int, md5_esperado: str) -> bool:
    temporal = destino.with_suffix(destino.suffix + ".tmp")
    md5 = hashlib.md5()
    bytes_recibidos = 0

    try:
        with urllib.request.urlopen(url_completa, timeout=10) as respuesta, temporal.open("wb") as salida:
            while True:
                bloque = respuesta.read(CHUNK_SIZE)
                if not bloque:
                    break
                salida.write(bloque)
                md5.update(bloque)
                bytes_recibidos += len(bloque)

        md5_calculado = md5.hexdigest()
        if bytes_recibidos != tamano_esperado or md5_calculado != md5_esperado:
            print(
                f"[SYNC][ERROR] Integridad invalida en {destino.name}: "
                f"bytes={bytes_recibidos}/{tamano_esperado}, md5={md5_calculado}/{md5_esperado}"
            )
            temporal.unlink(missing_ok=True)
            return False

        temporal.replace(destino)
        return True
    except Exception as error:
        print(f"[SYNC][ERROR] Fallo descargando {destino.name}: {error}")
        temporal.unlink(missing_ok=True)
        return False


def sincronizar_sd(client):
    global estado
    CARPETA_SD.mkdir(parents=True, exist_ok=True)

    estado = "SINCRONIZANDO"
    publicar_estado(client)
    publicar_sync(client, {"evento": "inicio", "zona": NODO_ID})

    url_manifiesto = f"{API_BASE}/api/lab/manifest/{NODO_ID}"
    try:
        with urllib.request.urlopen(url_manifiesto, timeout=5) as resp:
            manifiesto = json.loads(resp.read().decode("utf-8"))
    except (urllib.error.URLError, json.JSONDecodeError, OSError) as error:
        publicar_sync(client, {"evento": "error", "detalle": f"No se pudo leer manifiesto: {error}"})
        estado = "DETENIDO"
        publicar_estado(client)
        return

    esperados = {item["nombre"]: item for item in manifiesto.get("archivos", [])}
    eliminados = 0
    descargados = 0
    sin_cambios = 0
    errores = 0

    # 1. Eliminar archivos obsoletos presentes en la SD virtual
    for archivo_local in list(CARPETA_SD.iterdir()):
        if archivo_local.is_file() and archivo_local.name not in esperados:
            archivo_local.unlink()
            eliminados += 1
            publicar_sync(client, {"evento": "eliminado", "archivo": archivo_local.name})

    # 2. Comparar hashes y descargar nuevos o modificados por bloques
    for nombre, info in esperados.items():
        destino = CARPETA_SD / nombre
        if (
            destino.is_file()
            and destino.stat().st_size == info["tamano_bytes"]
            and calcular_md5(destino) == info["md5"]
        ):
            sin_cambios += 1
            continue

        url_archivo = f"{API_BASE}{info['url']}"
        ok = descargar_por_bloques(url_archivo, destino, info["tamano_bytes"], info["md5"])
        if ok:
            descargados += 1
            publicar_sync(client, {"evento": "descargado", "archivo": nombre, "bytes": info["tamano_bytes"]})
        else:
            errores += 1
            publicar_sync(client, {"evento": "error_archivo", "archivo": nombre})

    publicar_sync(
        client,
        {
            "evento": "completado",
            "descargados": descargados,
            "sin_cambios": sin_cambios,
            "eliminados": eliminados,
            "errores": errores,
        },
    )
    estado = "DETENIDO"
    publicar_estado(client)


def on_connect(client, userdata, flags, reason_code, properties):
    if reason_code == 0:
        print("[MQTT] Conectado al broker")
        client.publish(TOPICO_ONLINE, "ONLINE", qos=1, retain=True)
        client.subscribe(TOPICO_COMANDOS, qos=1)
        publicar_estado(client)
    else:
        print(f"[ERROR] Conexion rechazada: {reason_code}")


def on_disconnect(client, userdata, disconnect_flags, reason_code, properties):
    print(f"[MQTT] Desconectado del broker (codigo: {reason_code})")


def on_message(client, userdata, msg):
    global estado
    comando = msg.payload.decode("utf-8").strip().upper()
    print(f"\n[COMANDO RECIBIDO] {comando}")

    if comando == "PLAY":
        estado = "REPRODUCIENDO"
    elif comando == "PAUSE":
        if estado == "REPRODUCIENDO":
            estado = "PAUSADO"
    elif comando == "STOP":
        estado = "DETENIDO"
    elif comando == "STATUS":
        pass
    elif comando in ("SYNC", "SYNC_SD"):
        sincronizar_sd(client)
        return
    else:
        print("[ERROR] Comando no reconocido")
        return

    publicar_estado(client)


cliente = mqtt.Client(
    callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
    client_id=f"andoke_sync_{NODO_ID}",
)
cliente.will_set(TOPICO_ONLINE, payload="OFFLINE", qos=1, retain=True)
cliente.on_connect = on_connect
cliente.on_disconnect = on_disconnect
cliente.on_message = on_message

print("========================================")
print("COLOMBIA VIVA - NODO SYNC (LAB)")
print(f"Nodo virtual: {NODO_ID}")
print(f"SD virtual:   {CARPETA_SD}")
print("========================================")

# Bucle de reintento al arranque si el broker aun esta apagado
conectado = False
try:
    while not conectado:
        try:
            print("[MQTT] Intentando conectar...")
            cliente.connect(BROKER, PUERTO_MQTT, 60)
            conectado = True
        except OSError as error:
            print(f"[MQTT] Broker no disponible ({error}). Reintentando en 3 s...")
            time.sleep(3)

    cliente.loop_forever()
except KeyboardInterrupt:
    print("\n[NODO] Simulacion detenida")
    if conectado:
        cliente.publish(TOPICO_ONLINE, "OFFLINE", qos=1, retain=True)
        cliente.disconnect()