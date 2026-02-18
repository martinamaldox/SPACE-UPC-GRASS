# Paquete: brass_erc

Este es el paquete principal de **descripción del robot**. Define cómo es el robot físicamente y cómo visualizarlo.

## Contenido

### `urdf/`
Contiene los modelos del robot en formato **URDF** (Unified Robot Description Format) o **Xacro** (XML Macros).
- Define los eslabones (links) y las articulaciones (joints).
- Especifica límites físicos, inercias y colisiones.

### `meshes/`
Contiene los archivos de **mallas 3D** (generalmente `.stl` o `.dae`) que representan la forma visual de cada pieza del robot.
- Estos archivos son los que hacen que el robot se vea "bonito" en el simulador.

### `launch/`
Contiene los archivos de **lanzamiento** (`.launch.py`) para visualizar el modelo del robot en RViz o Gazebo sin necesidad de activar controladores complejos.

### `config/` (si existe)
Puede contener configuraciones básicas de visualización para RViz.
