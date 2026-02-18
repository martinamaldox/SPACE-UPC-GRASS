# Documentación de `moveit_servo/src`

Esta carpeta contiene el código fuente para **MoveIt Servo**, que permite el control en tiempo real de brazos robóticos (servoing). A continuación se describe la función de los archivos y directorios principales.

## Nodos Principales y Lógica del Servo

### `servo_node.cpp`
Este es el archivo que implementa el nodo principal de ROS para MoveIt Servo.
- **Función**: Inicializa el sistema de servo y el monitor de escena (`PlanningSceneMonitor`).
- **Servicios**: Provee servicios cruciales para controlar el comportamiento del servo:
  - `~/start_servo`: Inicia el movimiento/control.
  - `~/stop_servo`: Detiene el servo.
  - `~/pause_servo` y `~/unpause_servo`: Pausa y reanuda el control sin detenerlo completamente.
- **Uso**: Este es el nodo que normalmente se ejecuta cuando lanzas MoveIt Servo para controlar un robot real o simulado.

### `servo_calcs.cpp`
Contiene el "cerebro" matemático del servo.
- **Función**: Realiza los cálculos de cinemática inversa y control.
- **Detalles**:
  - Recibe comandos de velocidad (Twist) o posición de articulaciones.
  - Verifica colisiones.
  - Aplica límites de velocidad y posición.
  - Suaviza el movimiento para evitar brusquedades.
  - Genera las trayectorias de articulaciones que se envían al controlador del robot.

### `pose_tracking.cpp`
Implementa una funcionalidad para que el robot siga una pose (posición y orientación) objetivo.
- **Función**: Utiliza controladores PID para calcular los comandos de velocidad necesarios para mover el efector final hacia un `target_pose`.
- **Uso**: Es útil si quieres decir "ve a este punto (X,Y,Z)" y que el robot calcule la velocidad en tiempo real para llegar ahí, en lugar de moverlo manualmente con un joystick.

## Demos y Ejemplos

### `teleop_demo/joystick_servo_example.cpp`
Ejemplo de teleoperación con un joystick.
- **Función**: Lee las entradas de un mando (como un control de Xbox) y las convierte en comandos para el `servo_node`.
- **Cómo funciona**:
  - Se suscribe al tópico `/joy`.
  - Mapea los botones y joysticks a velocidades lineales y angulares.
  - Publica mensajes `TwistStamped` para mover el robot en el espacio cartesiano o `JointJog` para mover articulaciones individuales.
  - También incluye un cliente para llamar al servicio `start_servo`.

### `cpp_interface_demo/pose_tracking_demo.cpp`
Ejemplo de uso de la clase `PoseTracking` desde C++.
- **Función**: Demuestra cómo usar la API de C++ para mover el robot.
- **Comportamiento**:
  - Crea un objeto `PoseTracking`.
  - Publica una pose objetivo (`target_pose`) que se va actualizando dinámicamente.
  - El robot intenta seguir esa pose utilizando el bucle de control interno.

## Archivos Auxiliares

- **`utilities.cpp`**: Funciones de ayuda generales.
- **`enforce_limits.cpp`**: Lógica para asegurar que el robot no exceda sus límites físicos de posición, velocidad o aceleración definidos en el URDF/SRDF.
- **`parameter_descriptor_builder.cpp`**: Ayuda a construir y validar los parámetros de ROS 2 que configuran el comportamiento del servo (como ganancias PID, tópicos, frames, etc.).
