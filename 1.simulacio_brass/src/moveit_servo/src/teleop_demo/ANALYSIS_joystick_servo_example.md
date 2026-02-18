# Análisis detallado de `joystick_servo_example.cpp`

Este archivo implementa un nodo de ROS 2 que traduce las entradas de un Joystick (como un control de Xbox o PS4) a comandos que **MoveIt Servo** puede entender para mover el robot.

A continuación explicamos el código sección por sección.

## 1. Cabeceras e Includes (Líneas 41-55)
Se incluyen las librerías necesarias:
- `sensor_msgs/msg/joy.hpp`: Para recibir mensajes del Joystick.
- `geometry_msgs/msg/twist_stamped.hpp`: Para enviar comandos de velocidad (lineal y angular).
- `control_msgs/msg/joint_jog.hpp`: Para mover articulaciones individuales.
- `std_srvs/srv/trigger.hpp`: Para llamar al servicio que inicia el Servo.

## 2. Configuración y Constantes (Líneas 58-64)
Aquí se definen los "nombres" de los tópicos (temas) de ROS y los frames (marcos de referencia).
- `JOY_TOPIC`: El tópico donde escucharemos al joystick (por defecto `/joy`).
- `TWIST_TOPIC`: Donde publicaremos los comandos de velocidad para el brazo.
- `EEF_FRAME_ID` y `BASE_FRAME_ID`: Nombres de los frames para cambiar el sistema de referencia del movimiento (moverse respecto a la base o respecto a la pinza).

## 3. Mapeo de Botones (Líneas 67-96)
Se usan `enum` para ponerle nombre a los índices de los botones y ejes del mando.
- **`Axis`**: Son los joysticks analógicos y los gatillos (valores continuos flotantes).
- **`Button`**: Son los botones de clic (A, B, X, Y, etc.).
- `AXIS_DEFAULTS`: Define valores por defecto, importante porque los gatillos a veces empiezan en 1.0 en vez de 0.0.

## 4. Función Clave: `convertJoyToCmd` (Líneas 107-145)
Esta es la función más importante de lógica pura. Convierte lo que haces con el mando en un comando para el robot.

### Prioridad a Articulaciones (Líneas 113-127)
- **Si** tocas los botones (A, B, X, Y) o la cruceta (D-PAD):
  - El código asume que quieres mover articulaciones específicas paso a paso (`JointJog`).
  - **Ejemplo**: La cruceta mueve `joint_1` y `joint_2`. Los botones mueven `joint_3` y `joint_4`.
  - Retorna `false` para indicar que **NO** es un comando Twist, sino Joint.

### Movimiento Cartesiano (Twist) (Líneas 129-144)
- **Si no** tocaste los botones anteriores, se asume que usas los sticks para mover el brazo en el espacio (X, Y, Z, Rotación).
- **Mapeo**:
  - `linear.z` (arriba/abajo): Stick Derecho Y.
  - `linear.y` (izquierda/derecha): Stick Derecho X.
  - `linear.x` (adelante/atrás): Gatillos (Trigger) derecho e izquierdo combinados (uno suma, otro resta).
  - `angular.y` (cabeceo): Stick Izquierdo Y.
  - `angular.x` (alabeo): Stick Izquierdo X.
  - `angular.z` (giñada): Bumpers (botones superiores L1/R1).

## 5. Función `updateCmdFrame` (Líneas 151-157)
Permite cambiar el sistema de referencia en caliente.
- Si presionas `CHANGE_VIEW` (Back/Select), cambia a moverse respecto a la **Base**.
- Si presionas `MENU` (Start), cambia a moverse respecto al **Efector Final** (la pinza).

## 6. Clase Principal: `JoyToServoPub` (Línea 161 en adelante)
Es el Nodo de ROS 2.

### Constructor (Líneas 164-182)
1. **Suscripción**: Se suscribe a `JOY_TOPIC` para recibir los datos del mando.
2. **Publicadores**: Crea publicadores para enviar las órdenes (`twist_pub_` y `joint_pub_`).
3. **Cliente de Servicio**: Llama automáticamente a `/servo_node/start_servo` para encender el motor de movimiento apenas arranca el nodo.

### Callback: `joyCB` (Líneas 190-214)
Esta función se ejecuta **cada vez** que mueves el mando.
1. Crea mensajes vacíos de `TwistStamped` y `JointJog`.
2. Revisa si quieres cambiar de frame (`updateCmdFrame`).
3. Llama a `convertJoyToCmd` para llenar los datos.
4. **Decisión**:
   - Si `convertJoyToCmd` devolvió `true`: Publica un mensaje `Twist` (movimiento espacial).
   - Si devolvió `false`: Publica un mensaje `JointJog` (movimiento articular).

## Resumen del Flujo
1. Tú mueves el joystick.
2. `joyCB` recibe la señal.
3. El código decide si quieres mover el brazo entero (sticks) o una articulación sola (botones).
4. Publica el mensaje correspondiente al tópico que `servo_node` está escuchando.
5. El robot se mueve.
