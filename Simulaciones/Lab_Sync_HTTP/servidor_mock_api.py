import hashlib
import json
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

# ==========================================
# COLOMBIA VIVA - LABORATORIO HARDWARE
# Servidor HTTP simulado (manifiesto y audios ficticios)
# Rutas temporales de laboratorio, NO contrato TEL-04
# ==========================================

HOST = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
PUERTO = 8080

BASE_DIR = Path(__file__).resolve().parent
CARPETA_AUDIOS = BASE_DIR / "servidor_audios"


def asegurar_archivos_de_prueba():
    """Crea archivos ficticios de prueba si la carpeta bafle01 no existe."""
    zona_dir = CARPETA_AUDIOS / "bafle01"
    if zona_dir.exists():
        return

    zona_dir.mkdir(parents=True, exist_ok=True)
    # Contenido ficticio de ~16 KB para poder observar descarga por bloques (chunks)
    (zona_dir / "0001_prueba_bienvenida.mp3").write_bytes(
        b"ANDOKE_LAB_AUDIO_FICTICIO_0001_" * 512
    )
    (zona_dir / "0002_prueba_ambiente.mp3").write_bytes(
        b"ANDOKE_LAB_AUDIO_FICTICIO_0002_" * 640
    )


def calcular_md5(ruta_archivo: Path) -> str:
    md5 = hashlib.md5()
    with ruta_archivo.open("rb") as f:
        for bloque in iter(lambda: f.read(4096), b""):
            md5.update(bloque)
    return md5.hexdigest()


class MockApiHandler(BaseHTTPRequestHandler):
    def enviar_json(self, codigo: int, datos: dict):
        cuerpo = json.dumps(datos, indent=2, ensure_ascii=False).encode("utf-8")
        self.send_response(codigo)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(cuerpo)))
        self.end_headers()
        self.wfile.write(cuerpo)

    def do_GET(self):
        partes = [p for p in self.path.strip("/").split("/") if p]

        # GET /api/lab/manifest/<zona>
        if len(partes) == 4 and partes[:3] == ["api", "lab", "manifest"]:
            zona = Path(partes[3]).name
            zona_dir = CARPETA_AUDIOS / zona
            if not zona_dir.is_dir():
                self.enviar_json(404, {"error": f"Zona '{zona}' no encontrada"})
                return

            archivos = []
            for archivo in sorted(zona_dir.iterdir()):
                if archivo.is_file():
                    archivos.append(
                        {
                            "nombre": archivo.name,
                            "tamano_bytes": archivo.stat().st_size,
                            "md5": calcular_md5(archivo),
                            "url": f"/api/lab/audios/{zona}/{archivo.name}",
                        }
                    )

            self.enviar_json(
                200,
                {
                    "zona": zona,
                    "origen": "mock_lab_hardware",
                    "archivos": archivos,
                },
            )
            return

        # GET /api/lab/audios/<zona>/<archivo>
        if len(partes) == 5 and partes[:3] == ["api", "lab", "audios"]:
            zona = Path(partes[3]).name
            nombre = Path(partes[4]).name
            ruta = CARPETA_AUDIOS / zona / nombre
            if not ruta.is_file():
                self.enviar_json(404, {"error": "Archivo no encontrado"})
                return

            datos = ruta.read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "application/octet-stream")
            self.send_header("Content-Length", str(len(datos)))
            self.end_headers()
            self.wfile.write(datos)
            return

        self.enviar_json(404, {"error": "Ruta no valida en servidor mock"})


if __name__ == "__main__":
    asegurar_archivos_de_prueba()
    servidor = ThreadingHTTPServer((HOST, PUERTO), MockApiHandler)
    print("========================================")
    print("COLOMBIA VIVA - SERVIDOR MOCK HTTP (LAB)")
    print(f"Escuchando en http://{HOST}:{PUERTO}")
    print(f"Carpeta de archivos: {CARPETA_AUDIOS}")
    print("Presiona Ctrl+C para detener")
    print("========================================")
    try:
        servidor.serve_forever()
    except KeyboardInterrupt:
        print("\n[API MOCK] Servidor detenido")
    finally:
        servidor.server_close()