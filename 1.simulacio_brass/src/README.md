# Directorio de Fuentes (src)

Este directorio contiene todos los **paquetes ROS 2** que componen el proyecto del brazo robótico. Aquí es donde reside el código que puedes modificar.

## Paquetes Incluidos

*   **`brass_erc`**:
    *   Contiene la **descripción del robot** (URDF, mallas 3D) y archivos de lanzamiento básicos.
    *   Es la base física sobre la que trabajan los demás paquetes.
*   **`brass_moveit_config`**:
    *   Paquete generado por el asistente de MoveIt.
    *   Configura la **planificación de movimiento**, detección de colisiones y cinemática.
*   **`moveit_servo`**:
    *   Configuración para el **control en tiempo real** (teleoperación) usando joysticks o inputs continuos.
    *   Permite mover el robot manualmente sin planificar trayectorias completas.
*   **`ros2_control_ethersweep`**:
    *   **Driver de hardware**.
    *   Se encarga de la comunicación de bajo nivel (EtherCAT/UDP) con los motores físicos real o simulados.
