# Paquete: ros2_control_ethersweep

Este es el paquete que actúa de puente entre ROS 2 y el **hardware real** (motores) o la simulación física. Se encarga de la comunicación de bajo nivel.

## Contenido

### `hardware/`
Código C++ que implementa la interfaz de hardware (`SystemInterface` de `ros2_control`).
- Lee posiciones actuales de los motores (via EtherCAT/UDP).
- Envía comandos de velocidad o posición a los motores.

### `description/`
Archivos que definen la configuración del `ros2_control` en el URDF, especificando qué articulaciones tienen interfaces de comando y estado.

### `bringup/` o `launch/`
Contiene los archivos de lanzamiento principales para el robot real (ej: `brass_ethersweep_servo.launch.py`).

**Nota Importante:** Este paquete es crucial para el funcionamiento del robot real. Si estás en simulación, a menudo se usa un plugin `mock_components` o Gazebo en lugar de este driver de hardware real.
