# Hito 4 — Perfiles, contraseñas y bloqueo

**Estado** H4-01 a H4-04 aprobadas en simulación. En placa quedaron documentados los cinco saludos, el código inválido y el bloqueo. También se observó el desbloqueo con cero intentos. Los 30 s se verificaron con las dos marcas del mismo ciclo. El operador verificó en placa el aviso del séptimo carácter con el firmware ajustado.

| ID | Procedimiento | Resultado esperado |
| --- | --- | --- |
| H4-01 | Probar los cinco perfiles, incluyendo uno con cero inicial y otro con letras. | Cada credencial devuelve el saludo del perfil correspondiente. La UART registra el resultado sin revelar el código digitado. |
| H4-02 | Confirmar en blanco, luego confirmar una entrada con menos de cuatro dígitos y una credencial completa sin coincidencia. | La entrada vacía se ignora. Cada entrada incompleta o sin coincidencia consume un intento. |
| H4-03 | Acumular errores, retirar y volver a colocar el objeto antes del quinto y completar el quinto error. Intentar teclear durante la espera. | Se conservan los intentos. El quinto activa el bloqueo de 30 s. El teclado ignora la entrada durante el bloqueo y la consola informa el estado. |
| H4-04 | Dejar vencer el bloqueo con presencia. Repetir con la zona libre. | El contador vuelve a cero. Con presencia confirmada se solicita otro código. Con la zona libre aparece «Sin autos». |

Evidencia prevista: mensajes del LCD y traza serial del saludo, intentos y bloqueo. La activación del canal rojo se verifica en el [Hito 7](hito-7.md). Estas pruebas aportan evidencia para P04 en la [validación final](hito-8.md).

## Resultados simulados

Se ejecutó la lógica de entrada, perfiles y bloqueo de `13f884dc` con
teclado, tiempo, presencia y LCD simulados. Se comprobó el contenido de las
dos líneas del LCD y de los registros de acceso por UART.

| ID | Resultado |
| --- | --- |
| H4-01 | PASS. Los cinco perfiles mostraron el saludo correspondiente. Una tecla nueva retiró el aviso de aprobación. |
| H4-02 | PASS. Confirmar en vacío no generó un intento. Las entradas incompletas y los códigos sin coincidencia sumaron un intento. El aviso de código inválido desapareció a los 3000 ms. |
| H4-03 | PASS. La cuenta se conservó al cambiar la presencia. El quinto error generó `ACCESS_LOCKED` y el teclado descartó un código completo durante el bloqueo. |
| H4-04 | PASS. Al cumplirse 30 s se registró `ACCESS_UNLOCKED` con cero intentos. Con presencia volvió la solicitud de código. Con zona libre apareció `Sin autos` hasta detectar presencia. |

Las secciones siguientes recogen la evidencia de placa.

## Evidencia de placa

Los saludos de [Ana](evidencia/hito-4/ana.jpeg), [Luis](evidencia/hito-4/luis.jpeg), [Marta](evidencia/hito-4/marta.jpeg), [Joel](evidencia/hito-4/joel.jpeg) y [Eva](evidencia/hito-4/eva.jpeg) se ven en el LCD. Las otras fotos muestran [código inválido e intento 1/5](evidencia/hito-4/codigo-invalido.jpeg), [el bloqueo a 28 s](evidencia/hito-4/bloqueo.jpeg) y [el estado Sin autos](evidencia/hito-4/sin-autos.jpeg).

```text
ACCESS_GRANTED t_ms=1820749 attempts=0
ACCESS_DENIED t_ms=1854569 attempts=1
ACCESS_DENIED t_ms=1876545 attempts=2
ACCESS_DENIED t_ms=1876545 attempts=3
ACCESS_DENIED t_ms=1876545 attempts=4
ACCESS_LOCKED t_ms=1909477 attempts=5
```

El extracto conserva las marcas de tiempo tal como se recibieron. Los intentos 2, 3 y 4 repiten la misma marca. En una captura posterior apareció `ACCESS_UNLOCKED t_ms=106908 attempts=0`. Esa línea confirma el desbloqueo y el reinicio del contador. Las marcas disponibles no pertenecen al mismo ciclo, por lo que la duración de 30 s sigue respaldada por la simulación.

### Regresión del límite de entrada

El operador informó que vio `Maximo 6` al ingresar el código de Eva. La simulación del flujo actualizado verificó seis asteriscos con ese código, el aviso solo tras una séptima tecla, la conservación del código durante los 3 s y la aprobación al confirmar después del aviso.

### Confirmación del desbloqueo en placa

```text
ACCESS_LOCKED t_ms=472211 attempts=5
ACCESS_UNLOCKED t_ms=502211 attempts=0
```

Transcurrieron exactamente 30 000 ms según el temporizador del firmware. El contador volvió a cero y el operador confirmó que el teclado volvió a responder al terminar el bloqueo.

### Confirmación del límite en placa

El operador confirmó que el sexto carácter muestra seis asteriscos, el séptimo se descarta y aparece `Maximo 6`. Tras 3 s vuelven a mostrarse los seis asteriscos.
