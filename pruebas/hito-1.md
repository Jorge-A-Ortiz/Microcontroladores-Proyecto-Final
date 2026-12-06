# Hito 1 — Base de tiempo, UART y SW2

**Resultado** Aprobado con compilación y evidencia serial registrada en placa.

| ID | Prueba | Resultado observado |
| --- | --- | --- |
| H1-01 | Compilar desde una carpeta limpia con el preset `debug`. | Compilación exitosa del código de `0b61477a`. El binario recompilado coincidió con el binario existente. |
| H1-02 | Reiniciar con el monitor serial a 115200 baudios, 8N1. | El registro COM3 muestra `BOOT` y `TICK` con intervalos de 1000 ms en las marcas de tiempo del firmware. |
| H1-03 | Pulsar SW2 cinco veces por separado y mantener una sexta pulsación durante la prueba. | Se registraron seis eventos `SW2_PRESS`, uno por pulsación. Los mensajes `TICK` continuaron hasta los 10 s. |

El firmware usa `CTIMER0` como base de tiempo y un antirrebote de 30 ms en presión y liberación. El siguiente extracto proviene de la prueba en placa que figura en el README.

```text
BOOT Hito=1 tick_ms=1 baud=115200
TICK t_ms=1000
SW2_PRESS t_ms=1649 count=1
SW2_PRESS t_ms=2622 count=2
SW2_PRESS t_ms=3515 count=3
SW2_PRESS t_ms=4426 count=4
SW2_PRESS t_ms=4990 count=5
SW2_PRESS t_ms=6156 count=6
TICK t_ms=7000
TICK t_ms=8000
TICK t_ms=9000
TICK t_ms=10000
```

[Verificación del Hito 1 en el README](../readme.md#verificación-del-hito-1)
