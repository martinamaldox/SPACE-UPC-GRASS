# Paquete: moveit_servo

Este paquete permite controlar el brazo robótico en **tiempo real** mediante dispositivos de entrada como joysticks, gamepads (PS4/Xbox) o teclado, en lugar de planificar trayectorias completas de punto A a punto B.

## Funcionalidad
- **Teleoperación**: Mover el efector final (la punta del robot) en coordenadas cartesianas (X, Y, Z, rotación) directamente.
- **Prevención de colisiones**: Aunque el control es manual, MoveIt Servo intenta evitar que el robot se choque consigo mismo o con el entorno conocido.
- **Suavizado**: Aplica filtros para que los movimientos bruscos del joystick se traduzcan en movimientos fluidos del robot.

## Archivos Clave
- `config/`: Archivos `.yaml` que definen cómo se mapean los botones del mando a movimientos del robot.
- `launch/`: Scripts para arrancar el nodo de servoing junto con el driver del joystick (`joy_node`).
