
import serial
import json
PUERTO = "/dev/ttyACM1"
BAUDIOS = 115200
with serial.Serial(PUERTO, BAUDIOS, timeout=2) as stm32:
    print("Recibiendo datos de STM32...")
    try:
        while True:
            linea = stm32.readline().decode("utf-8", errors="replace").strip()
            if not linea:
                continue
            try:
                datos = json.loads(linea)
                adc = datos["adc"]
                voltaje = datos["mv"] / 1000.0
                tiempo = datos["tiempo_ms"]
                print(f"Tiempo: {tiempo} ms | ADC: {adc} | Voltaje: {voltaje:.3f} V")
            except (json.JSONDecodeError, KeyError, TypeError):
                print("Mensaje no válido:", linea)
    except KeyboardInterrupt:
        print("\nLectura finalizada.")

