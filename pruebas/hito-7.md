# Hito 7 — RGB, PWM, DAC y diagnóstico por UART

**Estado** Funciones verificadas en placa. La prueba de una orden de más de 32 caracteres se ejecutó localmente con el analizador UART.

| ID | Resultado observado | Evidencia |
| --- | --- | --- |
| H7-01 | El LED integrado se encendió en azul al detectar el carro, en verde al aprobar el acceso y en rojo durante el bloqueo. | [Detección](evidencia/hito-7/carro-detectado-led-azul.jpg), [acceso aprobado](evidencia/hito-7/acceso-aprobado-led-verde.jpg) y [bloqueo](evidencia/hito-7/bloqueo-led-rojo.jpg). |
| H7-02 | El operador confirmó la variación del brillo verde en placa. La prueba local comprobó la progresión configurada de 25 % a 100 % y que el ciclo útil se conserva durante la pausa. | [Prueba del brillo verde](../readme.md#verificación-del-brillo-verde). |
| H7-03 | Las lecturas de 28 y 74 mm dieron 229 y 606, respectivamente. El DAC saturó en 4095 por encima de 500 mm. La última lectura válida de 25 mm dio 205 y el siguiente aviso de pérdida de eco conservó 205. | [Trazas del DAC](../readme.md#resultados-del-dac-en-placa). |
| H7-04 | La telemetría se detuvo con `STREAM OFF` y se reanudó con `STREAM ON`. Con el flujo apagado siguieron apareciendo los avisos y mensajes de LCD, y `STATUS` respondió. La orden inválida `EEEE` produjo `ERR`. | [Trazas de la UART](../readme.md#resultados-de-la-consola-en-placa). |

Estos resultados aportan evidencia para P07 en la [validación final](hito-8.md).
