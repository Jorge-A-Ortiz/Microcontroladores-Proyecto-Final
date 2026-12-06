# Hito 8 — Validación final en protoboard

**Estado** Validación consolidada con la evidencia reunida durante el desarrollo. Compilación limpia verificada con el preset debug.

**Versión de referencia** `e161fd4e` (cierre del Hito 7).

Los resultados reúnen pruebas realizadas en distintas versiones del firmware. Los enlaces llevan a las trazas, fotos y confirmaciones del operador. Cuando una parte del caso quedó respaldada por simulación, la tabla lo indica.

| ID | Prueba de la propuesta | Resultado esperado | Resultado y evidencia |
| --- | --- | --- | --- |
| P01 | Arranque y referencia con la zona libre. | El eje queda quieto hasta confirmar 0° con `#`. El LCD muestra «Sin autos». | **PASS en placa.** El operador confirmó la referencia manual a 0° y el recorrido del eje. La UART registró la referencia y la LCD mostró «Sin autos» al pasar a espera. [Referencia y giro](hito-5.md) · [Traza de arranque](#traza-de-arranque) |
| P02 | Detección y umbral ajustable. | El ajuste aparece en UART, la presencia pide código con LED azul y las muestras inválidas o intermedias conservan el estado. | **PASS en placa.** Se registraron umbrales de 5,0, 17,5 y 30,0 cm. Una lectura de 180 mm con umbral de 152 mm conservó la zona libre dentro de la histéresis. Los timeouts conservaron la última decisión y la detección activó el azul y la solicitud de código. [Mediciones e histéresis](hito-3.md) · [Foto del LED azul](evidencia/hito-7/carro-detectado-led-azul.jpg) |
| P03 | Acceso válido después de retirar el objeto mientras se escribe. | Se conserva la entrada, aparece el saludo, se activa el verde y el eje gira a 90°. | **PASS en placa.** El operador confirmó que la entrada se conservó al retirar el objeto y que el código válido abrió el ciclo. La foto muestra el saludo, el LED verde y los indicadores del controlador del motor encendidos. [Prueba de apertura](hito-6.md) · [Foto del acceso aprobado](evidencia/hito-7/acceso-aprobado-led-verde.jpg) |
| P04 | Confirmar en vacío y llegar a cinco intentos incorrectos. | El vacío no suma. El quinto error activa el bloqueo de 30 s y el rojo. Al vencer se reinician los intentos. | **PASS con evidencia de placa y simulación.** Confirmar en vacío no sumó intentos en simulación. En placa se observó el LED rojo tras el bloqueo y la UART pasó de cinco a cero intentos en 30 000 ms, de 472211 a 502211 ms. [Traza del bloqueo y desbloqueo](hito-4.md#confirmación-del-desbloqueo-en-placa) · [Foto del LED rojo](evidencia/hito-7/bloqueo-led-rojo.jpg) |
| P05 | Retirar el objeto con el eje abierto y devolverlo durante el conteo. | El conteo sigue y el eje vuelve a 0°. Después se solicita otro código si hay presencia confirmada. | **PASS con evidencia de placa y simulación.** En placa se confirmó que el conteo empieza después de llegar a 90°. La simulación verificó los 3000 ms completos, que la reaparición del objeto no reinicia el conteo y que al completar el retorno a 0° se solicita un código nuevo si hay presencia confirmada. [Pruebas del ciclo de cierre](hito-6.md) |
| P06 | Pausar y reanudar durante movimiento y cuenta. | Cada pulsación alterna la pausa. Al reanudar se conserva el paso o el tiempo restante. | **PASS en placa.** La LCD mostró «Sistema pausado» y «SW2 reanuda». El operador confirmó que la segunda pulsación continúa el giro y la cuenta desde donde se detuvieron. [Confirmación y foto](hito-6.md#evidencia) |
| P07 | Consultar consola e indicadores en dos distancias y durante el cierre. | Se reflejan los mensajes del LCD. El brillo y el ciclo útil solicitado suben durante la cuenta. El código del DAC cambia con la distancia. | **PASS con evidencia de placa y simulación.** En placa se confirmó la variación del brillo y se registraron mensajes LCD con la telemetría apagada. El DAC dio 229 a 28 mm y 606 a 74 mm, saturó en 4095 y conservó 205 tras perder el eco. La progresión del ciclo útil de 25 % a 100 % se verificó en la prueba local. [Resultados RGB, PWM, DAC y UART](hito-7.md) |

## Traza de arranque

```text
MOTOR_REFERENCE t_ms=5992
STATE t_ms=5997 state=ESPERA presence=DESCONOCIDA
LCD t_ms=6036 L1="Sin autos       " L2="Esperando...    "
```
