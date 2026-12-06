# Hito 2 — Teclado matricial, LCD y entrada enmascarada

**Resultado** Hito 2 aprobado. La compilación y la simulación pasaron. Las fotos y la traza de COM3 respaldan el funcionamiento del teclado y el LCD en placa. El estudiante comprobó que SW2 y el teclado siguieron funcionando como se esperaba en el montaje.

## Simulación del firmware

Se ejecutó en el PC el bucle principal y los módulos originales de teclado, LCD y entrada, con GPIO, temporizador, I2C y UART simulados. El LCD virtual se reconstruyó a partir de las escrituras en la dirección I2C `0x27`. La referencia local era `a1928a72`, por eso el mensaje de arranque indica `Hito=3`.

| ID | Prueba | Resultado simulado |
| --- | --- | --- |
| H2-01 | Recorrer las 16 teclas, mantener una tecla durante 2 s y probar un pulso de 12 ms y dos teclas simultáneas. | Las 16 teclas se reconocieron. La pulsación sostenida generó una entrada. Se descartaron el pulso breve y la combinación ambigua. |
| H2-02 | Iniciar el LCD y escribir `0 A 1`. | Se mostraron «Ingrese codigo», «Min. 4 digitos» y luego «Codigo ***». |
| H2-03 | Completar seis caracteres, intentar un séptimo y pulsar `*`. | El LCD mostró «Maximo 6». Después de borrar quedaron cinco asteriscos. |
| H2-04 | Pulsar `#` en vacío y luego con texto. | En vacío se ignoró. Con texto apareció «Codigo recibido». La UART simulada mostró solo la longitud. |
| H2-05 | Pulsar SW2 con el teclado activo. Repetir el arranque con falta de ACK o transferencia I2C sin terminar. | `TICK` y `SW2_PRESS` siguieron activos. Cada falla del LCD produjo un solo `LCD_ERROR`. |

### Extracto de la UART simulada

```text
BOOT Hito=3 tick_ms=1 baud=115200
LCD_READY t_ms=103
TICK t_ms=1000
CODE_CONFIRMED t_ms=1684 length=5
TICK t_ms=2000
SW2_PRESS t_ms=2280 count=1
TICK t_ms=3000
CODE_CONFIRMED t_ms=3932 length=1
TICK t_ms=4000
TICK t_ms=5000
```

## Fotografías del LCD físico

Las fotos fueron aportadas el 5 de diciembre de 2026. Muestran la pantalla en cada estado. El conteo de pulsaciones y el antirrebote corresponden a los resultados de la simulación.

| Inicio | Entrada enmascarada |
| --- | --- |
| ![Ingrese codigo y Min. 4 digitos](evidencia/hito-2/lcd-01-inicio.jpeg) | ![Codigo con tres asteriscos](evidencia/hito-2/lcd-02-enmascarado.jpeg) |

| Confirmación | Límite |
| --- | --- |
| ![Codigo recibido](evidencia/hito-2/lcd-03-confirmacion.jpeg) | ![Maximo 6](evidencia/hito-2/lcd-04-limite.jpeg) |

## Traza de COM3 en la placa

Extracto aportado por el estudiante. Se conserva el orden recibido.

```text
CODE_CONFIRMED t_ms=236672 length=2
---- Opened the serial port COM3 ----
BOOT Hito=3 tick_ms=1 baud=115200
POT t_ms=20 raw=4095
POT t_ms=40 raw=4095
POT t_ms=60 raw=4095
POT t_ms=80 raw=4095
LCD_READY t_ms=92
```

- `CODE_CONFIRMED` confirma que la placa recibió una entrada de dos caracteres. La línea aparece antes del marcador de apertura del puerto y del arranque mostrado.
- `LCD_READY` se recibió a los 92 ms del arranque mostrado y confirma que el firmware terminó de inicializar y actualizar el LCD.
- Una captura física anterior registró 182 mensajes `TICK` y lecturas de los sensores.
- La [prueba H1-03](hito-1.md) aporta la traza física de SW2, con un evento por pulsación y continuidad de `TICK`. Para el Hito 2, el estudiante confirmó que el botón y el teclado funcionaron como se esperaba al probarlos en el montaje. La traza de SW2 enlazada corresponde al Hito 1.
