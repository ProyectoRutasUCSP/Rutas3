
import serial
import json
puerto = "/dev/ttyACM1"
with serial.Serial(puerto, 115200, timeout=1) as stm32:
    print("Conectado a STM32")
    try:
        while True:
            linea = stm32.readline().decode("utf-8", errors="replace").strip()
            if not linea:
                continue
            try:
                datos = json.loads(linea)
                distancia = datos["distancia_cm"]
                adc = datos["adc"]
                tiempo = datos["tiempo_ms"]
                print(f"Tiempo: {tiempo} ms | Distancia: {distancia} cm | ADC: {adc}")
            except (ValueError, KeyError, TypeError):
                print("Trama no válida:", linea)
    except KeyboardInterrupt:
        print("Comunicación finalizada")
