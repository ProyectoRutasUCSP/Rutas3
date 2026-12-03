#!/usr/bin/env bash
set -Eeuo pipefail
BASE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEST="${1:-$HOME/stm32_microros_humble}"
if [[ -e "$DEST" ]]; then
  echo "ERROR: destino ya existe, no se sobrescribe: $DEST" >&2
  exit 1
fi
mkdir -p "$DEST"
cp -a "$BASE/templates/." "$DEST/"
cat > "$DEST/compilar.sh" <<'BUILD'
#!/usr/bin/env bash
set -Eeuo pipefail
cd "$(dirname "$0")"
if [[ "$(uname -m)" != aarch64 && "$(uname -m)" != x86_64 ]]; then
  echo "Advertencia: arquitectura no verificada"
fi
if ! command -v pio >/dev/null 2>&1; then
  echo 'Falta PlatformIO: python3 -m venv ~/.venvs/platformio && ~/.venvs/platformio/bin/pip install platformio'
  exit 1
fi
mkdir -p logs
set -o pipefail
pio run 2>&1 | tee "logs/compilacion_$(date +%Y%m%d_%H%M%S).log"
echo "Compilado. NO se grabó la placa. Verifica variante, reloj, USB CDC y seguridad antes de subir."
BUILD
cat > "$DEST/agente_zedbox.sh" <<'AGENT'
#!/usr/bin/env bash
set -Eeuo pipefail
PORT="${1:-/dev/ttyACM0}"
if [[ ! -e "$PORT" ]]; then echo "No existe el puerto $PORT. Revisa: ls -l /dev/serial/by-id/ /dev/ttyACM*" >&2; exit 1; fi
if command -v ros2 >/dev/null 2>&1 && ros2 pkg executables micro_ros_agent 2>/dev/null | grep -q micro_ros_agent; then
 exec ros2 run micro_ros_agent micro_ros_agent serial --dev "$PORT" -b 115200 -v4
elif command -v docker >/dev/null 2>&1; then
 exec docker run --rm -it --network host --privileged -v /dev:/dev -v /dev/shm:/dev/shm microros/micro-ros-agent:humble serial --dev "$PORT" -b 115200 -v4
else
 echo 'Falta micro_ros_agent o Docker. Consulta README.md' >&2; exit 1
fi
AGENT
chmod +x "$DEST/compilar.sh" "$DEST/agente_zedbox.sh"
cat > "$DEST/README.md" <<'README'
# STM32F407ZGT6 + micro-ROS Humble (prototipo experimental)

**Este proyecto no está compilado ni verificado en la DevEBox F4ZX 3.6.** El soporte oficial de micro_ros_platformio enumera `olimex_e407`, pero **no `black_f407zg`**; puede fallar el proceso de construcción de librerías o el transporte USB. Se conserva `black_f407zg` para no asignar una placa distinta de la real. No ejecutar `pio run -t upload` hasta validar hardware y firmware.

## Árbol

- `platformio.ini`: STM32 + Arduino + micro-ROS Humble + Pololu VL53L0X.
- `include/hardware_config.h`: mapa de pines.
- `src/sensors.cpp`: US100, TCA9548A, cuatro VL53L0X, cuatro Sharp GP2Y0E03.
- `src/motors.cpp`: interfaz lógica de dos JYQD; **salidas físicas deshabilitadas**.
- `src/main.cpp`: 12 publishers `sensor_msgs/msg/Range`, 4 subscriptions y executor.
- `agente_zedbox.sh`: micro-ROS Agent (instalado o mediante Docker).
- `compilar.sh`: compila con PlatformIO y guarda registro, **NO graba**.

## Mapa

US100: TRIG/ECHO #1 PC0/PC1, #2 PC2/PC3, #3 PC4/PC5, #4 PB0/PB1.
I2C1: PB8 SCL y PB9 SDA hacia TCA9548A `0x70`; A0/A1/A2=GND, RST en alto.
VL53L0X: canales 0..3, SDA SD0..SD3, SCL SC0..SC3; XSHUT y GPIO1 sin conectar *solo si el módulo habilita por defecto el chip*.
Sharp GP2Y0E03: canales 4..7; VDD, VIN(IO), GPIO1 a 3.3V; VOUT(A) libre; SDA/SCL al canal correspondiente.
JYQD1: VR PA6, EL PD4, Z/F PD6; JYQD2: VR PA7, EL PD5, Z/F PD7. Señal de pulsos SIN conectar, salida 5V SIN conectar.
STM32 USB FS PA11/PA12: **verificar con el esquema real de la DevEBox**.

## Alimentación y seguridad

Todos los sensores se plantean a 3.3 V con GND común; comprobar tensión requerida de CADA módulo real, la corriente de la fuente y resistencias pull-up de cada segmento I2C. No unir dos alimentaciones 3.3V independientes. No energizar controladores de motores hasta verificar el circuito de VR/EL/ZF y el apagado de emergencia. `MOTOR_OUTPUTS_ENABLED=0` deliberadamente; los tópicos de motor no mueven nada. El código no implementa control BLDC real ni frenado de seguridad. El firmware bloquea salidas incluso cambiando la macro hasta completar la lógica validada de EL/ZF.

## ZED Box (Ubuntu 22.04 aarch64)

```bash
sudo apt update
sudo apt install -y git cmake build-essential python3 python3-venv python3-pip
python3 -m venv ~/.venvs/platformio
~/.venvs/platformio/bin/pip install -U platformio
export PATH="$HOME/.venvs/platformio/bin:$PATH"
./compilar.sh
```

La primera compilación requiere internet y tarda por descarga de herramientas micro-ROS. En un ARM64 puede aparecer una limitación de herramienta precompilada: consultar `logs` antes de buscar soluciones. No está garantizada la generación del binario hasta resolver los problemas de compatibilidad.

## Micro-ROS Agent

En ROS 2 Humble: `source /opt/ros/humble/setup.bash`. Si ya tienes `micro_ros_agent`, ejecutar `./agente_zedbox.sh /dev/ttyACM0`. Si no, el script usa Docker cuando esté instalado. En otra terminal, iniciar ROS 2 y verificar:

```bash
ros2 node list
ros2 topic list -t
ros2 topic echo /sensors/vl53l0x/1 --qos-reliability best_effort
ros2 topic hz /sensors/sharp/1 --qos-reliability best_effort
ros2 topic pub --once /motor1/speed std_msgs/msg/Float32 '{data: 0.0}'
ros2 topic pub --once /motor1/enable std_msgs/msg/Bool '{data: false}'
```

**Esos tópicos solo existirán cuando el firmware esté compilado, flasheado, conectado y el agente funcione.** El host no "solicita" una lectura individual al suscribirse: recibe la última publicación de cada sensor cuando el firmware la efectúa (cada ~300 ms idealmente, sin garantizar cadencia bajo bloqueos). Para lectura bajo demanda se necesitaría un servicio.

### Advertencias sobre mediciones

- US100: uso de TRIG/ECHO suponiendo soporte a 3.3V por el módulo real; `pulseIn` puede bloquear hasta 25 ms.
- VL53L0X: librería Pololu y lectura en mm; canales seleccionados individualmente.
- Sharp: uso I2C registro 0x5E/0x5F y desplazamiento 0x35; se reportan solo 4–50 cm. Verificar variante y datos de hoja técnica.
- Si no hay lectura válida se emite `+Infinity` como valor provisional. El `header.stamp` es 0 hasta implementar sincronización de tiempo.
- Campos `field_of_view` y rango de US100/VL53 son provisionales; sustituir por las especificaciones de cada variante real.
- No hay recuperación completa de pérdida de Agent ni reinicialización de entidades en esta versión. Antes de operación continua, añadir reconexión robusta.

### Fuentes

https://github.com/micro-ROS/micro_ros_platformio
https://docs.platformio.org/en/latest/boards/ststm32/black_f407zg.html
https://github.com/pololu/vl53l0x-arduino
https://github.com/micro-ROS/micro_ros_setup
README
printf '\nProyecto generado: %s\n' "$DEST"
printf 'Siguiente paso: revisar README.md y ejecutar compilar.sh (no flashea).\n'
