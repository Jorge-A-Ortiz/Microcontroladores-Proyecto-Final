# Hito 3 — Ultrasonido, ADC, presencia y temperatura

**Resultado** H3-01 a H3-05 aprobadas con evidencia de placa y pruebas simuladas complementarias. La simulación del fallo I2C sustituye la respuesta del driver en la aplicación.

| ID | Prueba | Criterio de aceptación | Estado |
| --- | --- | --- | --- |
| H3-01 | Acercar un objeto al HC-SR04, retirarlo hasta perder el eco y volver a colocarlo. | Se registran lecturas de distancia, `ECHO_TIMEOUT` cuando falta el eco y lecturas válidas al recuperarlo. | PASS. La traza muestra eco válido, timeout y recuperación. |
| H3-02 | Girar el potenciómetro al mínimo, al centro y al máximo. | Se observan lecturas crudas cercanas a 0 y 4095 en los extremos y umbrales de 5.0, 17.5 y 30.0 cm. | PASS. Se registraron los tres puntos del umbral. |
| H3-03 | Ajustar el umbral de 5 a 30 cm y mover el objeto a ambos lados de la banda de histéresis de 3 cm. | Dos lecturas válidas confirman el cambio. Una lectura en la banda intermedia o un eco inválido conserva la última decisión. | PASS. En placa se conservó ZONA_LIBRE a 180 mm con umbral de 152 mm. La simulación verificó dos muestras consecutivas y que una lectura intermedia rompe la secuencia. |
| H3-04 | Consultar el P3T1755 por I2C y simular o provocar una lectura fallida de forma controlada. | La temperatura actualiza el cálculo de distancia. Ante el fallo se usan 20 °C y aparece un aviso en UART. | PASS. TEMP y ECHO muestran la temperatura aplicada en placa. La simulación del fallo registró el respaldo de 20 °C y la recuperación con la siguiente lectura válida. |
| H3-05 | Escribir en el teclado y pulsar SW2 mientras se reporta la medición. | El LCD responde y siguen apareciendo `TICK` y `SW2_PRESS` junto con la telemetría. | PASS. SW2 y TICK aparecen con telemetría activa. El operador confirmó que el LCD responde al teclado durante la medición. |

### Extracto de COM3

```text
POT t_ms=412840 raw=4095
ECHO t_ms=412883 width_us=672 distance_mm=115
TICK t_ms=413000
ECHO_TIMEOUT t_ms=421550
```

Fuente del comportamiento inicial: commits `bd368b2b` (ultrasonido) y `a1928a72` (lectura del potenciómetro). Las líneas `POT` representan el ADC crudo. [README](../readme.md)

### Extracto posterior de COM3

Lecturas aportadas durante la validación de la compensación. Los fragmentos seleccionados muestran eventos de distintos momentos de la sesión.

```text
ECHO t_ms=72083 width_us=652 distance_mm=114 state=PRESENCIA threshold_mm=299 temp_mc=31875
POT t_ms=109140 raw=4088 avg=4088 threshold_cm=30.0
ECHO_TIMEOUT t_ms=109150 state=PRESENCIA threshold_mm=300
POT t_ms=179760 raw=3 avg=4 threshold_cm=5.0
POT t_ms=205140 raw=2014 avg=2054 threshold_cm=17.5
POT t_ms=305200 raw=1667 avg=1666 threshold_cm=15.2
ECHO t_ms=305205 width_us=3071 distance_mm=538 state=ZONA_LIBRE threshold_mm=152 temp_mc=31875
ECHO t_ms=437683 width_us=592 distance_mm=104 state=PRESENCIA threshold_mm=152 temp_mc=31625
POT t_ms=437740 raw=1668 avg=1667 threshold_cm=15.2
SW2_PRESS t_ms=437749 count=28
ECHO t_ms=470962 width_us=436 distance_mm=76 state=PRESENCIA threshold_mm=152 temp_mc=31563
TICK t_ms=471000
TEMP t_ms=471000 temp_mc=31563
POT t_ms=471000 raw=1668 avg=1668 threshold_cm=15.2
```

Con un umbral de 152 mm, la banda de histéresis va de más de 152 mm hasta 182 mm inclusive. Las muestras de 104 y 538 mm están fuera de esa banda y muestran los dos estados confirmados. El eco de 652 µs a 31.875 °C da 114 mm al redondear con la fórmula del firmware.

### Comprobación adicional en placa

```text
ECHO t_ms=722243 width_us=1026 distance_mm=180 state=ZONA_LIBRE threshold_mm=152 temp_mc=31438
POT t_ms=722320 raw=1666 avg=1664 threshold_cm=15.2
ECHO t_ms=722323 width_us=1176 distance_mm=206 state=ZONA_LIBRE threshold_mm=152 temp_mc=31438
```

El estado `ZONA_LIBRE` se mantuvo dentro de la banda a 180 mm. El operador también confirmó la respuesta del LCD mientras el sistema reportaba mediciones.

### Simulación de respaldo térmico e histéresis

Se ejecutaron la lógica de la aplicación, el conversor ultrasónico y el módulo de presencia del commit `da9dedbd`. Un sustituto de la interfaz I2C entregó una lectura válida, un fallo y una lectura válida posterior. Con un eco fijo de 2000 µs se verificaron 350 mm a 31.438 °C y 343 mm al pasar al respaldo de 20 °C. La lectura posterior volvió a actualizar la temperatura aplicada.

```text
TEMP_ERROR t_ms=2000 fallback_mc=20000
PASS: respaldo termico, recuperacion y dos muestras de histeresis
```
