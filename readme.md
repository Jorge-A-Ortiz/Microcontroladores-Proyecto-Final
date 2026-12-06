# Barrera automática para carritos

Proyecto final de Microcontroladores de Jorge A. Ortiz. El firmware se desarrollará en C para la **FRDM-MCXA156** con MCUXpresso. El montaje en protoboard usa un objeto frente al sensor para representar el carro y el giro del motor entre **0° y 90°** para representar el cierre y la apertura.

## Funcionamiento previsto

1. Al encender, el operador confirma la referencia de 0° con `#`. En espera, el LCD muestra «Sin autos».
2. El HC-SR04 detecta el objeto según el umbral ajustado con el potenciómetro. El LCD solicita una contraseña y el LED RGB se pone azul.
3. El teclado acepta contraseñas de 4 a 6 caracteres con al menos cuatro dígitos numéricos. Las letras `A–D` son opcionales, `*` borra el último carácter y `#` confirma. Un código válido muestra el saludo del perfil, activa el verde y ordena el giro a 90°, incluso si el objeto ya se retiró.
4. El quinto intento incorrecto bloquea el teclado durante 30 segundos y activa el LED rojo. Confirmar una entrada vacía no consume un intento.
5. Una vez que el motor llega a 90°, la zona confirmada libre inicia una cuenta de 3 segundos. Si el objeto reaparece, el plazo sigue corriendo. El motor vuelve a 0° y se solicita otra contraseña si se confirma presencia. SW2 pausa y reanuda el movimiento y las cuentas.

## Conexiones del protoboard

El motor, el HC-SR04, el potenciómetro y el LCD conservan los pines y conectores usados en la **Práctica 2L**. El LCD HD44780 de 16×2 se conecta mediante su adaptador I2C. El expansor del adaptador maneja las líneas paralelas de la pantalla.

| Módulo | Señal | Pin FRDM-MCXA156 | Conector | Función |
| --- | --- | --- | --- | --- |
| Motor y ULN2003 | IN1 | `P3_16` | J1-7 | Salida GPIO |
| Motor y ULN2003 | IN2 | `P3_15` | J1-9 | Salida GPIO |
| Motor y ULN2003 | IN3 | `P3_14` | J1-11 | Salida GPIO |
| Motor y ULN2003 | IN4 | `P3_18` | J5-1 | Salida GPIO |
| HC-SR04 | TRIG | `P3_17` | J1-5 | Salida GPIO |
| HC-SR04 | ECHO | `P1_6` | J1-3 | Conexión directa. `CT_INP6` hacia `CTIMER1 CAP0` mediante INPUTMUX |
| HC-SR04 | VCC / GND | — | 3.3 V / GND de la placa | Alimentación del sensor usado en este montaje |
| Potenciómetro de 10 kΩ | Cursor | `P1_10` | J4-2 (A0) | `ADC1_A8`. Extremos del potenciómetro a 3.3 V y GND |
| LCD I2C | SDA | `P3_28` | J5-6 | Conexión directa al adaptador del LCD. `LPI2C3`, dirección de 7 bits `0x27` |
| LCD I2C | SCL | `P3_27` | J5-5 | Conexión directa al adaptador del LCD por `LPI2C3` |
| LCD I2C | VCC / GND | — | VCC según el módulo / J5-8 | Alimentación del módulo / tierra común |

El motor recibe 5 V a través del ULN2003. La placa, el controlador, el ultrasónico y el LCD comparten tierra. En este montaje, el ultrasónico se alimenta a 3.3 V y ECHO llega directamente a J1-3. El LCD usa su propio adaptador I2C, conectado directamente a J5-6 y J5-5. Para esa conexión, los niveles de SDA y SCL deben ser compatibles con el bus de 3.3 V de la placa.

### Señales adicionales

| Función | Pines o recurso | Uso previsto |
| --- | --- | --- |
| Filas R1–R4 del teclado | `P2_7`, `P2_20`, `P3_11`, `P3_10` | GPIO según el firmware de la práctica. Confirmar el conector de R2 contra el cableado antes de conectarlo |
| Columnas C1–C4 del teclado | `P3_9`, `P3_8`, `P3_7`, `P3_6` | GPIO con pull-up |
| Pausa y reanudación | SW2, `P1_7` | Pulsador integrado activo en bajo |
| LED RGB | Rojo `P3_12`, verde `P3_13`, azul `P3_0` | LED integrado D12. Verde por `PWM1_B2` (ALT7) para el verde y GPIO para rojo y azul |
| Sensor de temperatura | SDA `P0_16`, SCL `P0_17` | P3T1755 integrado en `LPI2C0`, dirección de 7 bits `0x48` |
| Consola serial | TX `P0_3`, RX `P0_2` | `LPUART0` por MCU-Link VCOM, 115200 baudios, 8N1 y sin control de flujo |
| Salida de diagnóstico | `P2_2`, J2-9 | `DAC0_OUT` para representar la última distancia válida |

`CTIMER0` se reserva para la base de tiempo de 1 ms y `CTIMER1` para el ultrasónico. El verde usa FlexPWM1 a 1 kHz. La captura de ECHO conserva su temporizador.

## Compilación y carga

1. Abrir la carpeta del repositorio en VS Code con MCUXpresso y registrar el SDK de la FRDM-MCXA156 y la cadena de herramientas ARM GCC. Las rutas locales se resuelven mediante `mcux_include.json`.
2. Configurar y compilar con el preset `debug` del proyecto. Con las rutas del SDK y del compilador configuradas, los comandos son `cmake --preset debug` y `cmake --build --preset debug`.
3. Conectar la placa por el puerto USB de MCU-Link y cargar desde la configuración de depuración de MCUXpresso.

**Estado del Hito 0.** El repositorio parte del ejemplo de parpadeo del SDK. Este hito documenta el proyecto y su cableado. La integración de la barrera comenzará en los siguientes hitos.

## Hitos de implementación

| Hito | Alcance |
| --- | --- |
| 0 | README del proyecto y mapa del cableado existente |
| 1 | Base de tiempo, UART y antirrebote de SW2 |
| 2 | Teclado 4×4 y pantalla LCD |
| 3 | Captura ultrasónica, ADC, histéresis y compensación por temperatura. La lectura I2C se integrará en un commit separado del mismo hito |
| 4 | Perfiles, contraseñas y bloqueo de 30 s |
| 5 | Control del motor y calibración de 0° a 90° |
| 6 | Máquina de estados, cierre de 3 s y pausa maestra |
| 7 | RGB, PWM, DAC y diagnóstico por UART |
| 8 | Validación de P01–P07 en el protoboard y registro de evidencias |

Los mensajes de commit comienzan con `Hito N:`, por ejemplo `Hito 0: Documentar proyecto y cableado base`.

## Verificación del Hito 1

- `CTIMER0` usa FRO12M de 12 MHz sin división en el selector de reloj. El prescaler se configura en 11, lo que deja el contador a 1 MHz. `MATCH0 = 999` produce una interrupción cada 1000 cuentas, equivalente a 1 ms. La interrupción incrementa el contador de milisegundos.
- `LPUART0` transmite por MCU-Link VCOM a 115200 baudios, 8N1. El firmware imprime `BOOT` al arrancar y `TICK t_ms=...` cada 1000 ms. El bucle principal escribe cada byte cuando la UART puede aceptarlo.
- SW2 usa `P1_7`, con pull-up y detección de ambos flancos por interrupción. El bucle principal exige 30 ms de estabilidad para reconocer una presión y también para reconocer la liberación. Una presión confirmada emite `SW2_PRESS t_ms=... count=...`.

Para validar en placa, abrir el monitor serial y reiniciar. Comprobar los mensajes `BOOT` y `TICK`, pulsar SW2 cinco veces y mantenerlo presionado dos segundos. Las cinco pulsaciones separadas producen cinco eventos. La pulsación larga produce uno adicional mientras continúan saliendo los mensajes `TICK`.

### Captura de la prueba en placa

En el monitor serial COM3 se observaron cinco pulsaciones separadas y una sexta pulsación mantenida. La pulsación mantenida generó un solo evento, `SW2_PRESS t_ms=6156 count=6`. Los mensajes `TICK` continuaron hasta los 10 s sin eventos SW2 adicionales.

```text
BOOT Hito=1 tick_ms=1 baud=115200
TICK t_ms=1000
SW2_PRESS t_ms=1649 count=1
TICK t_ms=2000
SW2_PRESS t_ms=2622 count=2
TICK t_ms=3000
SW2_PRESS t_ms=3515 count=3
TICK t_ms=4000
SW2_PRESS t_ms=4426 count=4
SW2_PRESS t_ms=4990 count=5
TICK t_ms=5000
TICK t_ms=6000
SW2_PRESS t_ms=6156 count=6
TICK t_ms=7000
TICK t_ms=8000
TICK t_ms=9000
TICK t_ms=10000
```

## Verificación del Hito 2 — Teclado, LCD y entrada enmascarada

El teclado activa una fila en bajo por cada tick de 1 ms y lee las columnas con pull-up. Las filas inactivas quedan en alta impedancia. El firmware comprueba la matriz completa cada 4 ms y exige al menos 30 ms de estabilidad para reconocer una tecla o volver a aceptar otra después de soltarla. Si detecta varias teclas, espera una liberación estable de toda la matriz.

El HD44780 de 16×2 usa el adaptador de la Práctica 2L en `LPI2C3`, a 100 kHz y dirección de 7 bits `0x27`. Las escrituras I2C por interrupción permiten que la consola, SW2 y el teclado sigan funcionando durante la actualización de la pantalla.

1. Conectar el LCD a J5, abrir el monitor serial a 115200 baudios, 8N1, y reiniciar. La pantalla muestra `Ingrese codigo` y `Min. 4 digitos`. La consola registra `BOOT Hito=2` y `LCD_READY`.
2. Probar los dígitos y las letras A–D. Cada uno agrega un asterisco al LCD. Mantener una tecla presionada debe agregar solo uno. Probar dos teclas juntas y confirmar que se aceptan de nuevo después de soltar ambas.
3. Escribir seis caracteres e intentar agregar un séptimo. El sexto carácter se muestra como el sexto asterisco. Al intentar un séptimo, aparece `Maximo 6` durante 3 s y se conservan los seis anteriores. `*` y `#` siguen disponibles durante el aviso. Pulsar `*` muestra cinco asteriscos. Si se borra el último, vuelve la indicación `Min. 4 digitos`.
4. Con la entrada vacía, pulsar `#` y comprobar que no aparece una confirmación. Escribir una entrada y pulsar `#`. El LCD muestra `Codigo recibido` y la consola registra `CODE_CONFIRMED` con la longitud de la entrada. El siguiente carácter comienza otra entrada. La comparación con los perfiles y el conteo de intentos se incorporarán en el Hito 4.
5. Durante la prueba, comprobar que siguen apareciendo `TICK` y los eventos `SW2_PRESS`. Si el LCD se desconecta con el circuito apagado y se vuelve a encender, debe aparecer un único `LCD_ERROR` y la consola debe seguir operativa.

La UART registra el número de caracteres confirmados. El contenido digitado permanece en el búfer de entrada hasta pulsar `#`, cuando se procesa y se limpia.

## Verificación del Hito 3 — Medición del eco

El HC-SR04 recibe un pulso TRIG de 12 µs cada 80 ms. El contador de `CTIMER1` corre a 1 MHz desde FRO12M, con prescaler 11. `CAP0` se arma al terminar TRIG. Captura la subida de ECHO y luego cambia a flanco de bajada en el mismo canal. El límite de espera es 30 ms desde el disparo. La distancia se calcula en milímetros con la temperatura indicada en cada lectura de eco.

1. Conectar el sensor con el cableado del mapa y abrir el monitor serial a 115200 baudios, 8N1. Al iniciar se espera `BOOT Hito=3`.
2. Colocar un objeto plano frente al sensor. Deben aparecer líneas `ECHO t_ms=... width_us=... distance_mm=...`. Al acercar el objeto, disminuyen el ancho del eco y la distancia.
3. Orientar el sensor hacia una zona sin un reflector cercano. Si no vuelve un eco en el plazo, debe aparecer `ECHO_TIMEOUT`. Volver a colocar el objeto y comprobar que regresan las lecturas válidas.
4. Durante las mediciones, comprobar que el LCD sigue aceptando entradas enmascaradas, que SW2 genera un evento por pulsación y que la consola sigue mostrando `TICK`.

## Verificación del Hito 3 — Lectura del potenciómetro

El cursor conectado a J4-2 (`P1_10`) se lee por `ADC1_A8` en modo de 12 bits, con referencia `Alt1`. El firmware dispara una conversión cada 20 ms y consulta el resultado desde el bucle principal. La consola muestra el valor crudo de 0 a 4095.

1. Abrir el monitor serial a 115200 baudios, 8N1. Deben aparecer líneas `POT t_ms=... raw=...` junto con las lecturas de eco.
2. Girar el potenciómetro hacia ambos extremos y hacia el centro. El valor debe acercarse a 0 y 4095 en los extremos y quedar entre ambos en el centro. Las marcas de tiempo consecutivas deben diferir aproximadamente en 20 ms.
3. Comprobar que los mensajes `ECHO`, `TICK` y `SW2_PRESS` siguen activos. Si falla la calibración al arrancar, debe aparecer `POT_CAL_ERROR` y las demás funciones deben seguir operando.

## Verificación del Hito 3 — Promedio y umbral

Cada conversión nueva del ADC entra en una ventana móvil de ocho muestras. Al arrancar se muestran solo los valores crudos hasta completar la ventana. A partir de ahí, cada lectura actualiza el promedio y el umbral candidato de 5 a 30 cm. El cálculo aplica `5 + 25 × promedio / 4095`. Internamente se redondea al milímetro más cercano y el monitor serial muestra centímetros con un decimal.

1. Reiniciar y abrir el monitor serial. Las primeras siete líneas `POT` solo muestran `raw`. En la octava aparecen además `avg` y `threshold_cm`.
2. Girar el potenciómetro hasta ambos extremos y al centro. Tras dejar cada posición estable durante al menos 160 ms, el umbral debe acercarse a 5.0 cm, 30.0 cm y 17.5 cm, respectivamente.
3. Cambiar el potenciómetro de un extremo al otro y observar que el promedio y el umbral convergen durante varias muestras. Los mensajes `ECHO`, `TICK` y `SW2_PRESS` deben seguir apareciendo.

## Verificación del Hito 3 — Detección integrada

Las líneas de eco incluyen `state` y `threshold_mm`. Antes de completar el promedio de ocho muestras, el umbral indica cero y el estado es `DESCONOCIDA`. Tras dos ecos válidos consecutivos a una distancia igual o menor que el umbral se informa `PRESENCIA`. Dos ecos consecutivos a más de 30 mm por encima del umbral confirman `ZONA_LIBRE`. Dentro de la banda o ante un timeout se conserva el estado confirmado y se reinicia la confirmación pendiente.

Para verificarlo, ajusta el umbral con el potenciómetro y acerca un objeto plano. Luego muévelo dentro de la banda y finalmente retíralo hasta una distancia mayor que el umbral más 30 mm. Comprueba las transiciones en el monitor serial.

## Verificación del Hito 3 — Temperatura por I2C

El P3T1755 integrado se lee una vez por segundo en LPI2C0 a 100 kHz, dirección `0x48`. La consola muestra `TEMP t_ms=... temp_mc=...` en milésimas de grado Celsius, por ejemplo `23500` equivale a 23.5 °C. Si falla la lectura o vence el plazo de 20 ms, aparece `TEMP_ERROR` y se intenta leer de nuevo en el siguiente periodo. Las lecturas válidas de ECHO muestran `temp_mc` con la temperatura aplicada a la distancia. Antes de la primera lectura válida de temperatura o ante un fallo I2C se aplican 20 °C. En caso de fallo, UART muestra `TEMP_ERROR ... fallback_mc=20000`. La histéresis usa la distancia compensada.

## Verificación del Hito 4 — Perfiles y saludo

Al confirmar con `#`, el firmware compara la entrada completa con los cinco perfiles de la propuesta. Un código registrado muestra `Acceso aprobado` y el saludo en el LCD. Un código incompleto o desconocido muestra `Codigo invalido`. Confirmar en vacío no crea un intento en la consola. Cualquier tecla nueva quita los avisos de acceso. El aviso de código inválido también desaparece por sí solo a los 3 s. El cierre termina la autorización. Durante la cuenta de cierre, el LCD muestra el tiempo restante junto con el saludo si no se ha descartado con una tecla. La UART registra `ACCESS_GRANTED` o `ACCESS_DENIED` y la marca de tiempo de la confirmación.

En placa, confirmar los cinco códigos de demostración y comprobar sus saludos. Incluir uno con cero inicial y otro con letras. Probar también `#` en vacío y una entrada incompleta. Los pasos del Hito 2 que esperaban `CODE_CONFIRMED` corresponden al firmware previo a la validación por perfiles.

## Verificación del Hito 4 — Intentos y bloqueo

Una entrada no vacía rechazada suma un intento, incluso si está incompleta. Una contraseña correcta pone el contador en cero. Retirar el objeto no borra los intentos. El quinto fallo inicia un bloqueo de 30 s. El LCD muestra `Muchos intentos` y los segundos restantes. Durante el bloqueo el teclado se sigue escaneando y las pulsaciones se descartan, mientras la consola y los sensores continúan activos.

Al vencer el bloqueo se reinicia el contador. Con presencia confirmada se vuelve a solicitar el código. Si no hay presencia confirmada, el LCD dice `Sin autos` y espera la detección. En UART, `ACCESS_DENIED`, `ACCESS_LOCKED` y `ACCESS_UNLOCKED` incluyen el conteo de intentos.

Para verificarlo en placa, confirma una entrada vacía, acumula cinco fallos y comprueba que la consola registra el inicio y el fin del bloqueo con una diferencia de 30 s. Durante la espera, pulsa teclas y verifica que no se acepten. Repite con el objeto al final del bloqueo y con la zona libre.

## Verificación del Hito 5 — Giro de prueba del motor

El 28BYJ-48 se controla a través de las entradas IN1 a IN4 del ULN2003 del mapa de conexiones. El firmware usa una secuencia de ocho fases con un semipaso cada 5 ms. Las bobinas quedan desenergizadas al arrancar y después de terminar el recorrido.

Para probar ambos sentidos, alimentar el motor con 5 V y tierra común. Pulsar SW2 una vez y esperar `MOTOR_DONE`. La consola muestra `MOTOR_FORWARD` y el eje gira 64 semipasos. Pulsar SW2 de nuevo para recorrer los mismos pasos en sentido inverso, con el aviso `MOTOR_REVERSE`. Las pulsaciones durante el recorrido se registran por UART sin iniciar otro movimiento. Este recorrido corto sirve para verificar el cableado y la secuencia antes de calibrar las posiciones de 0° y 90°.

## Verificación del Hito 5 — Referencia y recorrido de 90°

Al encender, el LCD muestra `Alinear cerrado` y `Pulse #`. Alinear visualmente el indicador del eje con la marca de cerrado y confirmar con `#` para registrar 0°. En UART aparece `MOTOR_REFERENCE`. Hasta ese momento, SW2 puede registrar pulsaciones pero el eje permanece quieto.

Tras confirmar, pulsar SW2 para avanzar 1024 semipasos y esperar `MOTOR_AT_90`. Pulsar SW2 otra vez para retornar los mismos semipasos y esperar `MOTOR_AT_ZERO`. La posición informada se estima por el número de pasos. Los 1024 semipasos son el punto de partida nominal de un cuarto de vuelta a partir de 4096 por revolución. Comparar el eje con las marcas físicas y ajustar `MotorQuarterTurnSteps` si el giro medido difiere de 90°.

## Verificación del Hito 6 — Detección, autorización y apertura

Con el eje alineado a 0°, confirmar con `#`. El LCD muestra `Sin autos` hasta confirmar presencia y luego solicita la contraseña. Una vez abierta la entrada, retirar el objeto conserva lo escrito. Al confirmar un código válido, el LCD muestra el saludo y el motor gira por sí solo a 90°. UART muestra `ACCESS_GRANTED`, `MOTOR_FORWARD` y `MOTOR_AT_90`. Un código rechazado conserva la posición cerrada.

El umbral se fija al autorizar la entrada de código. Para repetir el ensayo de apertura en esta etapa, preparar otra vez el indicador en la marca de cerrado y arrancar desde la referencia. El cierre automático y la pausa se incorporarán en los siguientes commits.


## Verificación del Hito 6 — Cierre y nueva autorización

Con la barrera abierta y el objeto presente, comprobar que el motor permanece a 90°. Retirar el objeto dejando una superficie de fondo que devuelva un eco fuera del umbral y la histéresis. Al confirmarse la zona libre, la consola registra `CLOSE_COUNTDOWN` y el LCD muestra la cuenta de 3 s. Si la zona ya está confirmada libre durante la apertura, comprobar que la cuenta empieza al alcanzar los 90°, cuando la consola registra `MOTOR_AT_90`.

Si el objeto vuelve durante la cuenta o se pierde un eco, el plazo sigue corriendo. Al vencer, el motor inicia el regreso solo después de alcanzar los 90°. La consola registra `MOTOR_REVERSE` y luego `MOTOR_AT_ZERO`. Durante el cierre se ignoran las teclas. Al llegar a 0°, se vuelve a evaluar la zona con el umbral actual. Si se confirma un objeto, el LCD solicita una contraseña nueva. Si la zona queda libre, muestra `Sin autos`.

## Verificación del Hito 6 — Pausa maestra con SW2

Pulsar SW2 mientras el motor gira. El eje se detiene en el paso alcanzado y el LCD muestra «Sistema pausado» y «SW2 reanuda». La segunda pulsación recupera la pantalla del ciclo y el motor termina el recorrido en la misma dirección. La UART marca las pulsaciones con «paused=1» y «paused=0» y sigue registrando las mediciones.

Repetir durante el conteo de 3 s y permanecer en pausa más de 3 s. El motor continúa abierto y, al reanudar, espera el tiempo que faltaba. Si el primer despeje se confirma durante la pausa y la zona sigue libre, el conteo empieza al reanudar. La pausa también conserva la entrada parcial y el tiempo restante de bloqueo. Las teclas pulsadas durante la pausa se descartan y el teclado vuelve a aceptar teclas después de confirmar que está liberado.

## Verificación del Hito 7 — LED RGB integrado

Al arrancar y mientras la zona está libre, el LED D12 permanece apagado. Confirmar una detección y comprobar que se enciende el azul mientras el LCD solicita el código. Al ingresar un código válido, el LED pasa a verde durante la apertura, la espera y el cierre. En otro ciclo, introducir cinco códigos incorrectos y comprobar que el LED permanece rojo durante el bloqueo. Pulsar SW2 en una de estas fases y comprobar que el color se conserva durante la pausa.

### Evidencia en placa

Antes de autorizar el acceso, el LED integrado está en azul y la LCD muestra «Carro detectado» y «Min. 4 digitos».

![Detección del carro y LED azul](pruebas/evidencia/hito-7/carro-detectado-led-azul.jpg)

Al aceptar el código, el LED integrado está en verde, la LCD muestra «Acceso aprobado» y se ven encendidos los indicadores del controlador del motor. El operador observó el giro durante la prueba y señaló el cambio de posición visible entre ambas tomas.

![Acceso aprobado, LED verde e indicadores del controlador del motor encendidos](pruebas/evidencia/hito-7/acceso-aprobado-led-verde.jpg)

Durante el bloqueo, la LCD muestra «Muchos intentos» y el LED integrado permanece rojo. En la foto quedan 11 segundos de espera.

![Bloqueo del teclado con el LED rojo encendido y 11 segundos restantes](pruebas/evidencia/hito-7/bloqueo-led-rojo.jpg)

### Verificación del brillo verde

El LED verde permanece a brillo fijo durante la apertura, la espera y el cierre. Al empezar la cuenta de 3 s, el brillo baja al 25 % y aumenta progresivamente hasta alcanzar el 100 % al final de la cuenta. Durante la pausa conserva el brillo del momento. Para probarlo, dejar despejar la zona con el eje a 90°, observar el cambio de brillo y pulsar SW2 durante la cuenta para comprobar que el brillo se conserva y que sigue aumentando al reanudar.

### Verificación de la salida DAC

DAC0 arranca en cero e informa la última distancia válida en la salida analógica P2_2 (J2-9). El firmware convierte de forma lineal de 0 a 500 mm al rango de 0 a 4095. A 500 mm o más, escribe 4095. Al perder el eco, conserva el último código.

En el monitor serial, mover el objeto entre dos distancias menores de 50 cm y comprobar que el campo «dac» en las líneas «ECHO» cambia en el mismo sentido que la distancia. Repetir con un eco válido más allá de 50 cm para comprobar la saturación. Al provocar una pérdida de eco, «ECHO_TIMEOUT» muestra el mismo valor «dac» de la última lectura válida. La consola informa el código escrito al DAC. Esta prueba se realiza desde el monitor serial.

#### Resultados del DAC en placa

Las lecturas de 28 y 74 mm produjeron los códigos 229 y 606, respectivamente. Las lecturas de 602 y 748 mm alcanzaron el máximo de 4095. Estos extractos corresponden a pruebas independientes.

```text
ECHO t_ms=160002 width_us=159 distance_mm=28 state=PRESENCIA threshold_mm=50 temp_mc=34000 dac=229
ECHO t_ms=62003 width_us=418 distance_mm=74 state=ZONA_LIBRE threshold_mm=50 temp_mc=34000 dac=606
ECHO t_ms=83205 width_us=3419 distance_mm=602 state=ZONA_LIBRE threshold_mm=50 temp_mc=34000 dac=4095
ECHO t_ms=20486 width_us=4250 distance_mm=748 state=ZONA_LIBRE threshold_mm=51 temp_mc=34000 dac=4095
```

En el mismo ciclo, la última lectura válida antes de perder el eco fue de 25 mm. El código 205 se mantuvo en el siguiente aviso de pérdida de eco.

```text
ECHO t_ms=76562 width_us=140 distance_mm=25 state=ZONA_LIBRE threshold_mm=50 temp_mc=34063 dac=205
ECHO_TIMEOUT t_ms=78190 state=ZONA_LIBRE threshold_mm=50 dac=205
```

En un arranque sin lecturas válidas, el aviso mostró el código inicial de cero.

```text
ECHO_TIMEOUT t_ms=2190 state=DESCONOCIDA threshold_mm=50 dac=0
```

### Consola de diagnóstico del Hito 7

La conexión usa 115200 baudios, 8 bits de datos, sin paridad y un bit de parada. Los comandos se escriben en mayúsculas y se envían con CR, LF o CRLF. La recepción por interrupción usa un búfer de 128 bytes. Cada comando admite hasta 32 caracteres.

| Comando | Respuesta |
| --- | --- |
| STATUS | Devuelve el estado, pausa, presencia, eco, umbrales, intentos, tiempo restante, posición estimada, ciclo útil verde y código del DAC. |
| STREAM ON | Activa los muestreos DATA de 1 Hz. El flujo arranca activo. |
| STREAM OFF | Suspende DATA. Siguen disponibles los comandos, los mensajes LCD y los avisos y eventos del sistema. |

En STATUS y DATA, «d_mm=-1» indica que no hay un eco válido, y «pos_steps=-1» indica que falta confirmar la referencia. La posición se expresa en semipasos desde 0°. «remaining_ms» indica el tiempo activo pendiente del bloqueo o del cierre. «duty» expresa el porcentaje aplicado por el PWM del LED verde. Un fallo persistente de eco genera un aviso al principio de la pérdida. El campo «dac» conserva el código previo.

Para la prueba en placa, enviar STATUS, luego STREAM OFF y confirmar que desaparecen las líneas DATA mientras los cambios visibles del LCD aún se registran. Enviar una orden inválida o una línea de más de 32 caracteres y verificar que se obtiene ERR. Enviar STATUS de nuevo y luego STREAM ON para confirmar que la consola responde y la telemetría vuelve. Las trazas ECHO y POT de las secciones anteriores corresponden a versiones previas del diagnóstico. La telemetría actual reúne la distancia, el DAC y la lectura del potenciómetro en DATA.

#### Resultados de la consola en placa

La telemetría emitió una línea DATA por segundo. Después de STREAM OFF dejaron de emitirse las líneas DATA, mientras seguían apareciendo los eventos de estado, los avisos de eco y los mensajes de la LCD. Estos extractos muestran el resultado con el flujo apagado.

```text
> STREAM OFF
OK STREAM OFF
ECHO_TIMEOUT t_ms=11630 state=ZONA_LIBRE dac=4095
STATE t_ms=22172 state=CODIGO presence=PRESENCIA
LCD t_ms=22194 L1="Carro detectado " L2="Min. 4 digitos  "
> STATUS
STATUS t_ms=88062 state=CODIGO paused=0 presence=ZONA_LIBRE echo=OK d_mm=597 thr_mm=51 candidate_mm=51 attempts=0 remaining_ms=0 pos_steps=0 duty=0 dac=4095 raw=10 temp_mc=33750
```

El comando inválido devolvió ERR. La consola aceptó la siguiente orden y reanudó la telemetría.

```text
> EEEE
ERR
> STREAM ON
OK STREAM ON
DATA t_ms=144116 state=CODIGO paused=0 presence=ZONA_LIBRE echo=OK d_mm=695 thr_mm=51 candidate_mm=51 attempts=0 remaining_ms=0 pos_steps=0 duty=0 dac=4095 raw=10 temp_mc=33813
```
