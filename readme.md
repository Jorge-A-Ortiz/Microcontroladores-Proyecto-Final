# Barrera automática para carritos

Proyecto final de Microcontroladores de Jorge A. Ortiz. El firmware se desarrollará en C para la **FRDM-MCXA156** con MCUXpresso. El montaje en protoboard usa un objeto frente al sensor para representar el carro y el giro del motor entre **0° y 90°** para representar el cierre y la apertura.

## Funcionamiento previsto

1. Al encender, el operador confirma la referencia de 0° con `#`. En espera, el LCD muestra «Sin autos».
2. El HC-SR04 detecta el objeto según el umbral ajustado con el potenciómetro. El LCD solicita una contraseña y el LED RGB se pone azul.
3. El teclado acepta contraseñas de 4 a 6 caracteres con al menos cuatro dígitos numéricos. Las letras `A–D` son opcionales, `*` borra el último carácter y `#` confirma. Un código válido muestra el saludo del perfil, activa el verde y ordena el giro a 90°, incluso si el objeto ya se retiró.
4. El quinto intento incorrecto bloquea el teclado durante 30 segundos y activa el LED rojo. Confirmar una entrada vacía no consume un intento.
5. El primer despeje confirmado inicia una cuenta de 3 segundos. Si el objeto reaparece, el plazo sigue corriendo. El motor vuelve a 0° y se solicita otra contraseña si se confirma presencia. SW2 pausa y reanuda el movimiento y las cuentas.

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
| LED RGB | Rojo `P3_12`, verde `P3_13`, azul `P3_0` | LED integrado D12. Se prevé `PWM1_B2` (ALT7) para el verde y GPIO para rojo y azul |
| Sensor de temperatura | SDA `P0_16`, SCL `P0_17` | P3T1755 integrado en `LPI2C0`, dirección de 7 bits `0x48` |
| Consola serial | TX `P0_3`, RX `P0_2` | `LPUART0` por MCU-Link VCOM, 115200 baudios, 8N1 y sin control de flujo |
| Salida de diagnóstico | `P2_2`, J2-9 | `DAC0_OUT` para representar la última distancia válida |

`CTIMER0` se reserva para la base de tiempo de 1 ms y `CTIMER1` para el ultrasónico. El PWM del verde se integrará en un periférico independiente para conservar la configuración de captura de ECHO de la práctica.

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

## Verificación del Hito 2 — Teclado matricial

El teclado activa una fila en bajo por cada tick de 1 ms y lee las columnas con pull-up. Las filas inactivas quedan en alta impedancia. El firmware comprueba la matriz completa cada 4 ms y exige al menos 30 ms de estabilidad para reconocer una tecla o volver a aceptar otra después de soltarla. Si detecta varias teclas, espera una liberación estable de toda la matriz.

1. Abrir el monitor serial a 115200 baudios, 8N1, y reiniciar. Se espera `BOOT Hito=2`.
2. Pulsar y soltar las 16 teclas. Cada una debe generar un único `KEYPAD_PRESS t_ms=... key=...`, según la distribución `123A`, `456B`, `789C`, `*0#D`.
3. Mantener una tecla presionada dos segundos, soltarla y volver a pulsarla. Debe aparecer un evento por pulsación. Mantener dos teclas y soltar solo una. El teclado debe volver a aceptar pulsaciones después de soltar ambas.
4. Pulsar SW2 mientras se prueba el teclado. Se deben seguir recibiendo los mensajes `TICK` y `SW2_PRESS`.

Las teclas se muestran en UART para comprobar el cableado en este hito. La captura de credenciales usará una salida enmascarada cuando se integre esa función.

## Verificación del Hito 2 — Pantalla LCD

El HD44780 de 16×2 usa el adaptador de la Práctica 2L en `LPI2C3`, a 100 kHz y dirección de 7 bits `0x27`. La secuencia de inicio y las escrituras avanzan mediante transferencias I2C por interrupción. Si el LCD no responde, la consola emite `LCD_ERROR` y el teclado, SW2 y los mensajes periódicos siguen activos.

1. Conectar el LCD a J5 y reiniciar con el monitor serial abierto. La primera línea debe mostrar `Barrera auto` y la segunda `LCD listo`. La consola debe registrar `LCD_READY` después de enviar ambas líneas.
2. Pulsar varias teclas y SW2. Comprobar que se siguen recibiendo `KEYPAD_PRESS`, `SW2_PRESS` y `TICK` mientras la pantalla mantiene el mensaje.
3. Como prueba de fallo, apagar el circuito, desconectar el LCD y volver a encender. Se espera un único `LCD_ERROR` y que los demás eventos sigan disponibles.
