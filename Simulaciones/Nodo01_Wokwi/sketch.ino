
const char* NODO_ID = "bafle01";

bool reproduciendo = false;

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(100);

  Serial.println("======================");
  Serial.println("COLOMBIA VIVA - ANDOKE");
  Serial.println("======================");
  Serial.print("Nodo iniciado: ");
  Serial.println(NODO_ID);

  Serial.println("Comandos disponibles:");
  Serial.println("PLAY, STOP, STATUS");
}

void loop() {
  if (Serial.available()) {
    String comando = Serial.readStringUntil('\n');
    comando.trim();
    comando.toUpperCase();

    if (comando == "PLAY") {
      reproduciendo = true;
      Serial.println("Audio reproduciendose");

    } else if (comando == "STOP") {
      reproduciendo = false;
      Serial.println("Audio detenido");

    } else if (comando == "STATUS") {
      Serial.println(
        reproduciendo ? "REPRODUCIENDO" : "DETENIDO"
      );
    }
  }
}