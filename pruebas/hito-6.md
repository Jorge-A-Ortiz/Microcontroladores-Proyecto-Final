# Hito 6 — Ciclo de la barrera y pausa maestra

**Estado** Apertura, inicio de la cuenta a 90° y pausa y reanudación comprobados en placa. La reaparición del objeto durante la cuenta, la solicitud de otro código y la pausa durante el bloqueo se comprobaron en simulación.

| ID | Procedimiento | Resultado |
| --- | --- | --- |
| H6-01 | Iniciar un código válido con el objeto presente, retirarlo, terminar de escribir y confirmar. | La entrada se conserva, el acceso se aprueba y el eje gira hacia 90°. Prueba del flujo de apertura confirmada en placa por el operador. |
| H6-02 | Con el eje a 90°, retirar el objeto y devolverlo antes de que termine la cuenta. | La reaparición deja correr la cuenta. El motor recibe la orden de volver a 0° y se pide otro código tras confirmar una presencia nueva. Comprobado en simulación. |
| H6-03 | Aprobar un código con la zona despejada o despejarla durante la apertura. | Con la zona confirmada libre, la cuenta comienza al llegar a 90°. El operador confirmó ese orden en placa. La simulación verificó que la orden de cierre se emite tras 3000 ms completos desde el inicio de la cuenta. |
| H6-04 | Pulsar SW2 durante el giro y repetir durante la cuenta de cierre. Pulsar de nuevo para reanudar. | El operador confirmó en placa que el movimiento y la cuenta continúan desde donde se detuvieron. La pausa durante el bloqueo de 30 s se comprobó en simulación. |

## Evidencia

Foto del operador del 6 de diciembre de 2026. La LCD muestra «Sistema pausado» y «SW2 reanuda». La reanudación del movimiento y de la cuenta se registró por confirmación del operador.

![LCD con los mensajes Sistema pausado y SW2 reanuda](evidencia/hito-6/sistema-pausado.jpeg)

Para medir el intervalo en placa, comparar las marcas de `CLOSE_COUNTDOWN` y `MOTOR_REVERSE` y descontar el tiempo entre las pulsaciones que activan y desactivan la pausa. No se aportó una traza de consola para esta medición.

Este hito aporta evidencia para P03, P05 y P06 de la [validación final](hito-8.md).
