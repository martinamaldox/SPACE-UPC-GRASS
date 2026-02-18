# Espacio de Trabajo de Simulación (1.simulacio_brass)

Este directorio contiene el entorno de trabajo para la simulación del brazo robótico. A continuación se describe el propósito de cada carpeta generada por ROS 2:

## Carpetas Principales

### `src` (Source)
Contiene el **código fuente** de todos los paquetes del proyecto. Aquí es donde se realizan las modificaciones y donde residen los archivos que definen el robot, sus controladores y configuraciones.

### `build`
Carpeta de **archivos intermedios de compilación**.
- Aquí CMake y colcon guardan archivos temporales mientras procesan el código.
- No se debe modificar manualmente.
- Si tienes problemas de compilación extraños, a veces ayuda borrar esta carpeta y compilar de nuevo.

### `install`
Carpeta de **instalación local**.
- Contiene los ejecutables, librerías y scripts listos para ser usados por ROS 2.
- Cuando haces `source install/setup.bash`, le dices a tu terminal que busque los comandos en esta carpeta.

### `log`
Carpeta de **registros (logs)**.
- Guarda información sobre cada vez que ejecutas `colcon build` o lanzas nodos.
- Útil para depurar errores de compilación o ver qué pasó en ejecuciones anteriores.
