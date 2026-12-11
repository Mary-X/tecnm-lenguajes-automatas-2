# Entrega Hito 4: Lenguajito (Lenguajes y Autómatas II)

Equipo: José Manuel, Oscar Mauricio, María Jesús, Jordi Geovany y Héctor Iván

## Qué se entrega
`--asm` genera el ensamblador x86-64 (AT&T, Linux) del programa y `--run` ya no interpreta: ensambla y enlaza ese ensamblador con `gcc` y ejecuta el binario ELF generado. Los dos parten del TAC optimizado del Hito 3. Se prueba con `make test` y con las pruebas propias de `--run` en `tests/propias/`.

## Requisitos de la guía
| Requisito | Cómo se comprueba |
|---|---|
| `--asm` genera AT&T con `.text`, `.globl main`, prólogo, cuerpo y epílogo | `./lenguajito tests/validos/08_anidado.lj --asm` |
| `--run` ejecuta el binario generado (no un intérprete) | `src/enlace.c`; los 9 programas de `tests/validos/` y las pruebas propias `run1` a `run8`, `run_h1` y `run_h2` |
| `file` o `readelf` muestran un ELF ejecutable | `./lenguajito x.lj --asm > x.s && gcc x.s -o x && file x` → `ELF 64-bit LSB pie executable, x86-64` |
| `make test` completo en verde | `make test` |
| Tag `v1.0-hito4` | tag de Jordi |
| Demo final de 5 minutos: un programa anidado, uno con errores y uno con la optimización visible | `docs/guion_demo.md` |

Resultado de `make test` al cerrar: **todos: 20/20 pruebas superadas** (también `make test-hito4` 16/16). Las pruebas propias de `--run` coinciden con su `.out`, por ejemplo:

```bash
./lenguajito tests/propias/run7.lj --run | diff - tests/propias/run7.out && echo OK
```

## Tabla C-R-E-O
| Integrante | IA que usó | Prompt | Qué se le corrigió |
|---|---|---|---|
| José Manuel | Claude | Hacer mi parte del Hito 4 siguiendo el Plan: `asm_marco.c` con `ranuras_juntar` (una ranura por cada variable y temporal, con un arreglo que crece con `realloc`), `asm_operando` (`"5"` → `"$5"`, la ranura k → `-8*(k+1)(%rbp)`) y `generar_asm` (sección `.rodata`, `.text`, `.globl main`, prólogo con el `subq` redondeado a 16, el cuerpo y la rutina `.Ldiv_cero`) | **Aceptado con correcciones:** la IA también generó `enlace.c` y el cambio de `compilador.c`, que en el plan eran de Jordi, y se subieron antes que `asm_expr.c` y `asm_control.c`, así que el `make` dejó de enlazar. Se borró `enlace.c` y Jordi lo subió en su turno; el cambio de `compilador.c` se quedó porque ya era el del plan. Probado con el while del plan: sale `subq $32` con 3 ranuras y el ensamblador es igual al de la sección 3. Con todas las partes, `make test` da 20/20 |
| Oscar | Claude (Anthropic) | Hacer mi parte del Hito 4 siguiendo el Plan: el contrato `codegen.h` el primer día y `asm_expr.c` (copia, negación, `+ - *`, las 6 comparaciones con su `set` y la división revisando el 0 y el -1), con instrucciones de 32 bits para que las cuentas den la vuelta igual que `--run` y el plegado | **Aceptado sin cambios en el código.** Antes de subirlo se probó con un generador que ensambla cada caso y lo compara con la cuenta en C: 2484/2484, incluidos `-2147483648 / -1` y la división entre 0; para comprobar que la prueba sí detecta errores se cambió `setl` por `setg` y fallaron 216 casos. Se encontró que si `asm_expr.c` se subía antes que `asm_marco.c` el make dejaba de enlazar (faltaba `asm_operando`), así que `codegen.h` se subió primero y `asm_expr.c` hasta que José subió el suyo. En el plan que dio la IA se corrigieron dos cosas: la salida de `08_anidado` decía `1 2 4 3 6 9 7` (es `1 2 4 3 6 9`) y pedía generar `x = 0` para `int x;`, que no hace falta porque leer una variable antes de asignarla ya es `E01` |
| Jordi | Claude | Revisar y subir mi parte del backend: `compilador.c` (conectar `--asm` y `--run`) y `enlace.c` (escribir el `.s` con `mkstemp`, ensamblar con `gcc`, ejecutar el binario, leer el código con `WEXITSTATUS` y borrar los temporales) | **Aceptado con correcciones:** el cambio de `compilador.c` se subió antes que `asm_expr.c` y `asm_control.c` y el `make` dejó de compilar; se probó con versiones temporales que todo daba 20/20 y se subió `enlace.c` en orden (lo había escrito José Manuel; lo revisé y lo subí). No se cambió `int x;` → `x = 0` porque la semántica ya da E01 si se lee una variable sin valor. Resultado: `make test` 20/20, `file` muestra un ELF x86-64 y no quedan temporales en `/tmp`. |
| Héctor | Claude | Traducir cuatro tipos de instrucciones del TAC a ensamblador x86-64 en sintaxis AT&T para Linux: `GOTO`, `IFFALSO`, `ETIQUETA` y `PRINT`, siguiendo el contrato `codegen.h`; las etiquetas con punto (`.L1`) y `PRINT` llamando a `printf` con el formato `%d\n` en `%rdi`, el valor en `%esi` y `%eax` en 0. Además, las pruebas `run_h1` (while simple) y `run_h2` (dos while anidados) con su `.out` | **Aceptado casi sin cambios.** Se comprobó que `run_h1` imprime `0 1 2` y `run_h2` imprime `11 12 21 22`, igual que sus `.out`, y que en `04_while` los saltos (`je .L2`, `jmp .L1`) apuntan a etiquetas que sí existen. Con todas las partes, `make test` da 20/20 |
| María | Claude | Pedí el Avance 4, las pruebas de `--run` con su salida esperada (`run6` a `run8`: división entre cero en ejecución, `-2147483648 / -1` y las 6 comparaciones con negativos), el README, la entrega y el guion de la demo final a partir del Plan del Hito 4 | **Aceptado con correcciones:** el README todavía decía que `--asm` estaba "sin implementar"; se agregó la sección del Hito 4 y se cambió el tag a `v1.0-hito4`. El plan pedía una prueba de un `while` que imprimiera `int x;` antes de asignarlo, pero no se puede hacer: el compilador ya da `E01` si se lee una variable sin valor, así que se quitó. En el guion se corrigió la salida de `08_anidado`: el plan decía `1 2 4 3 6 9 7` y en realidad es `1 2 4 3 6 9`. Las salidas esperadas se sacaron del intérprete del Hito 2 y coinciden con el binario |
