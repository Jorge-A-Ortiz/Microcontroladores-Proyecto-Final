# Hito 5 — Motor y referencia de posición

**Estado** Giro en ambos sentidos, referencia de 0° y recorrido de 90° comprobados en placa por el operador.

| ID | Procedimiento | Resultado esperado |
| --- | --- | --- |
| H5-01 | Encender con el indicador del eje alineado en 0° y esperar antes de pulsar `#`. | El eje permanece quieto. Al confirmar se registra la referencia de 0°. |
| H5-02 | Ordenar un giro de prueba hacia la marca de 90° y luego el retorno. | El giro alcanza la marca de 90° y la secuencia inversa devuelve el eje a la marca de 0°. |
| H5-03 | Repetir el recorrido tres veces. Reiniciar y repetir la referencia manual. | El indicador vuelve a las marcas en cada ciclo. Tras reiniciar, la posición se vuelve a confirmar con `#` antes del movimiento. |

Evidencia prevista: registro de pasos y referencias de 0° y 90°, más una foto o video del indicador del eje en el protoboard. Los pasos calibrados se anotarán después de ejecutar la prueba. Este hito aporta evidencia para P01 en la [validación final](hito-8.md).

## Evidencia inicial de giro

La consola registró `MOTOR_DONE t_ms=62506` en el firmware de prueba de 64 semipasos. El mensaje confirma que la secuencia programada terminó. Falta observar el giro del eje en ambos sentidos y verificar el recorrido calibrado a 90°.

## Giro de prueba por SW2 en placa

```text
SW2_PRESS t_ms=62181 count=9
MOTOR_FORWARD t_ms=62188
MOTOR_DONE t_ms=62506
```

Transcurrieron 325 ms desde la pulsación aceptada hasta `MOTOR_DONE`: 64 semipasos de 5 ms y un intervalo final de 5 ms antes de desenergizar las bobinas. La línea `MOTOR_FORWARD` se envió 7 ms después de la marca de SW2. La traza siguiente registra el recorrido inverso.

### Recorrido inverso

```text
SW2_PRESS t_ms=306031 count=16
MOTOR_REVERSE t_ms=306034
MOTOR_DONE t_ms=306356
```

El recorrido inverso registró 325 ms entre la pulsación y `MOTOR_DONE`, igual que la ida. El operador confirmó visualmente que el eje volvió a la marca inicial.

## Referencia y recorrido nominal de 90° en placa

Con el firmware `24b232a2`, el operador confirmó la prueba de referencia y recorrido. El procedimiento fue alinear el indicador en la marca de cerrado, confirmar 0° con `#`, pulsar SW2 para ir a 90° y pulsar SW2 de nuevo para regresar a 0°. La configuración probada usa 1024 semipasos por recorrido.

La simulación verificó que el motor queda inmóvil antes de confirmar la referencia y que las órdenes de ida y retorno llevan el mismo número de pasos. La comprobación del ángulo y del regreso a la marca se registró por confirmación del operador.
