
import serial
import json

PUERTO = "/dev/ttyACM1"

with serial.Serial(PUERTO, 115200, timeout=2) as stm32:
    print("Recibiendo mediciones US-100...")

    try:
        while True:
            linea = stm32.readline().decode("utf-8", errors="replace").strip()

            if not linea:
                continue

            try:
                datos = json.loads(linea)
                distancia = datos["us100_cm"]
                tiempo = datos["tiempo_ms"]

                if distancia is None:
                    print(f"Tiempo: {tiempo} ms | Sin medición válida")
                else:
                    print(f"Tiempo: {tiempo} ms | Distancia: {distancia:.1f} cm")

            except (json.JSONDecodeError, KeyError, TypeError, ValueError):
                print("Dato no válido:", linea)

    except KeyboardInterrupt:
        print("\nLectura finalizada")

