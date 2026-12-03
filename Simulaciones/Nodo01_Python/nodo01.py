
import sys

import paho.mqtt.client as mqtt

# ==========================================
# COLOMBIA VIVA - ANDOKE
# Nodo virtual - Equipo Hardware
# ==========================================

NODO_ID = sys.argv[1] if len(sys.argv) > 1 else "bafle01"

BROKER = "127.0.0.1"
PUERTO = 1884

TOPICO_COMANDOS = f"andoke/lab/{NODO_ID}/cmd"
TOPICO_ESTADO = f"andoke/lab/{NODO_ID}/state"

estado = "DETENIDO"


def publicar_estado(client):
    client.publish(TOPICO_ESTADO, estado, qos=1)
    print(f"[ESTADO] {estado}")


def on_connect(client, userdata, flags, reason_code, properties):
    if reason_code == 0:
        print("[MQTT] Conectado al broker")
        client.subscribe(TOPICO_COMANDOS, qos=1)
        publicar_estado(client)
    else:
        print(f"[ERROR] Conexion: {reason_code}")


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

    else:
        print("[ERROR] Comando no reconocido")
        return

    publicar_estado(client)


cliente = mqtt.Client(
    callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
    client_id=f"andoke_lab_{NODO_ID}"
)

cliente.on_connect = on_connect
cliente.on_message = on_message

print("================================")
print("COLOMBIA VIVA - ANDOKE")
print(f"Nodo virtual: {NODO_ID}")
print("================================")

print("[MQTT] Intentando conectar...")

try:
    cliente.connect(BROKER, PUERTO, 60)
    cliente.loop_forever()
except KeyboardInterrupt:
    print("\n[NODO] Simulacion detenida")
    cliente.disconnect()
except OSError as error:
    print(f"[ERROR] No se pudo conectar: {error}")
