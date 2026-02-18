# Paquete: brass_moveit_config

Este paquete contiene la configuración necesaria para usar **MoveIt 2** con el brazo robótico. MoveIt es el estándar en ROS para planificación de movimiento, manipulación y control.

## Contenido

### `config/`
Aquí está lo importante:
- **`brass.srdf`**: Semantic Robot Description Format. Define grupos de articulaciones (ej: "arm", "gripper"), posturas predefinidas (poses) y colisiones desactivadas entre eslabones adyacentes.
- **`moveit_controllers.yaml`**: Configura los controladores que MoveIt usará para ejecutar trayectorias.
- **`kinematics.yaml`**: Define el solver cinemático (KDL, IKFast, etc.) para calcular la cinemática inversa.
- **`joint_limits.yaml`**: Límites de velocidad y aceleración para la planificación.

### `launch/`
Scripts para iniciar MoveIt:
- `demo.launch.py`: Lanza una demo en RViz donde puedes mover el robot "drag & drop".
- `move_group.launch.py`: Lanza el nodo principal de planificación (`move_group`).
