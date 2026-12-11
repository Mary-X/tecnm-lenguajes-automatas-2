# Compilador de Lenguajito · Proyecto Integrador

**Curso:** Lenguajes y Autómatas II (SCD-1016)  
**Equipo:** José Manuel, Oscar Mauricio, María Jesús, Jordi Geovany y Héctor Iván  
**Tag actual:** `v1.0-hito4` (proyecto completo: los 4 hitos)

Compilador escrito en C11 (`gcc -std=c11 -Wall -Wextra -Werror`, solo `libc`; `enlace.c` usa además funciones POSIX de la misma `libc`) con un parser descendente recursivo LL(1) hecho a mano. Las reglas están en [`../PROYECTO.md`](../PROYECTO.md) y el lenguaje en [`docs/gramatica.md`](docs/gramatica.md).

## Cómo se usa

```bash
cd proyecto_integrador
make                 # construye ./lenguajito
make test-hito1      # pruebas del Hito 1 (4/4)
make test-hito2      # pruebas del Hito 2 (14/14)
make test-hito3      # pruebas del Hito 3 (15/15)
make test-hito4      # pruebas del Hito 4 (16/16)
make test            # todas las pruebas del curso (20/20)

./lenguajito tests/propias/valido1.lj --tokens     # un token por línea
./lenguajito tests/propias/valido2.lj --ast        # árbol en una línea
./lenguajito tests/propias/invalido2.lj --check    # diagnósticos, sale con 1
./lenguajito tests/validos/05_shadowing.lj --run   # compila a un binario y lo ejecuta: imprime 2 y 1
./lenguajito tests/propias/04_while.lj --tac       # código de tres direcciones ya optimizado
./lenguajito tests/validos/08_anidado.lj --asm     # ensamblador x86-64 (AT&T)
```

Todo se prueba en **Linux** (Colab o Codespaces): el ensamblador es para Linux x86-64 (System V) y en Windows `gcc` usa otra convención de llamadas y otro formato de ejecutable.

## Qué funciona

### Hito 1

- `--tokens`: `línea:columna TIPO lexema`, ignora espacios y comentarios `//`, termina en `EOF` y marca `S01` en caracteres inválidos (una letra como `ñ` cuenta como un solo carácter, aunque en UTF-8 ocupe dos bytes).
- `--ast`: declaraciones, asignaciones, `if/else`, `while`, `print`, bloques y expresiones con precedencia; el `-` unario es `(neg ...)` y el `+` unario no genera nodo.
- `--check`: `S01` de sintaxis con recuperación (varios errores por pasada, máximo 20), `E01`, `E02` y `E04`, en `stdout` con el formato `archivo:línea:columna: error EXX: mensaje`. Un entero que no cabe en `int` (más de 2147483647) es `S01`; el mínimo se escribe `-2147483647 - 1`, como en C.

### Hito 2

- `--run` (versión del Hito 2, ya no se usa): ejecutaba el programa interpretando el AST. Primero hace la misma revisión de `--check`; si hay errores los imprime y sale con 1 sin ejecutar nada. Si no, recorre las sentencias y cada `print` escribe el valor seguido de `\n`.
  - **Entorno** (`entorno.c`): pila de ámbitos con el valor de cada variable. Cada bloque abre un ámbito y al cerrarlo sus variables desaparecen; la variable interna oculta a la externa (shadowing).
  - **Evaluador** (`evaluador.c`): números, variables, `neg`, `+ - * /` y las comparaciones, que dan 1 o 0. Revisa el divisor antes de dividir y las cuentas dan la vuelta como un `int` de 32 bits en vez de ser comportamiento indefinido.
  - **Intérprete** (`interprete.c`): declaraciones (sin valor quedan en 0), asignaciones, `print`, bloques, `if/else` y `while`, que vuelve a evaluar la condición en cada vuelta.
- Errores en ejecución: una división entre cero que no es constante (por ejemplo, `int z = 0; print(10 / z);`) pasa `--check`, pero el intérprete la detectaba, escribía `línea:columna: error en ejecucion: division entre cero` en `stderr` y salía con 1. `interprete.c` se queda en el repo como lo que usamos en el Hito 2, pero desde el Hito 4 `--run` ya no lo llama.
- **Inicialización sensible al flujo** en `--check`: lo que se asigna dentro de un `if` sin `else` o dentro de un `while` no cuenta después; en un `if/else`, la variable cuenta como asignada solo si se asignó en las dos ramas. Leerla antes da `E01`.
- **Sin E01 en cascada**: si una declaración falla después de leer el nombre (como `int z = 5 # 2;`), el parser la conserva marcada con `con_error`, así que usar `z` después ya no da un `E01` de más; solo sale el `S01` real.

### Hito 3

- `--tac`: primero hace la misma revisión que `--check`; si hay errores los imprime y sale con 1 sin generar nada. Si no, sigue esta línea: AST → generar el TAC → plegar constantes → quitar código muerto → imprimir. Los dos pases de optimización se repiten mientras alguno siga cambiando algo.
  - **Generar** (`tac_expr.c`, `tac_gen.c`): expresiones, asignaciones, `print`, bloques, `if`, `if/else` y `while`. Temporales `_t0, _t1...` que no se repiten y etiquetas `L1, L2...`. Con shadowing, la variable de adentro lleva sufijo (`x.1`).
  - **Plegar constantes** (`plegado.c`): resuelve las operaciones entre números y propaga los temporales. Las cuentas dan la vuelta como un `int` de 32 bits, igual que en `--run` (`2147483647 + 1` queda `-2147483648`); lo único que no pliega es una división entre cero.
  - **Código muerto** (`muerto.c`): quita los temporales que nadie usa y lo inalcanzable después de un `goto`. Nunca quita un `print`, una asignación a variable ni una etiqueta a la que alguien salta.
- Ejemplo: `./lenguajito tests/tac/01_folding.lj --tac` imprime solo `print 10`.

### Hito 4

- `--asm` y `--run` hacen primero la misma revisión de `--check`: si hay errores los imprimen y salen con 1 sin generar nada. Si no, siguen la línea del Hito 3 y le agregan el backend: AST → TAC → plegar ⇄ código muerto → ensamblador → (`--run`) `gcc` → binario ELF → ejecutar.
  - **`--asm`** escribe en pantalla el ensamblador x86-64 en sintaxis AT&T, con `.text`, `.globl main`, el prólogo (`pushq %rbp`, `movq %rsp, %rbp`, `subq` múltiplo de 16), el cuerpo y el epílogo (`leave`, `ret`), y sale con 0.
  - **`--run`** ya no interpreta: escribe ese ensamblador en un archivo temporal (`mkstemp`), lo ensambla y enlaza con `gcc`, **ejecuta el binario generado**, borra los dos archivos y sale con el código del programa: 0 si terminó bien y 1 si hubo una división entre cero.
  - **Marco** (`asm_marco.c`): cada variable y cada temporal del TAC tiene su ranura de 8 bytes en la pila (la ranura k es `-8*(k+1)(%rbp)`); los números van como inmediatos (`$5`).
  - **Cálculo** (`asm_expr.c`): copia, negación, `+ - *` con instrucciones de 32 bits (`movl`, `addl`, `subl`, `imull`, `negl`), para que las cuentas den la vuelta igual que el plegado; las 6 comparaciones con `cmpl` y `setl`/`setle`/`setg`/`setge`/`sete`/`setne`; y la división con `cltd` e `idivl`. Si el divisor vale 0 salta a una rutina que escribe el error y sale con 1; `-2147483648 / -1`, que truena en el procesador, se resuelve con `negl`.
  - **Control y salida** (`asm_control.c`): `goto` → `jmp`, `ifFalso` → `cmpl $0` + `je`, etiquetas con punto (`.L1`), y `print` llama a `printf` con el formato `"%d\n"` en `%rdi` y el valor en `%esi`.
  - **Enlace** (`enlace.c`): escribe el temporal, llama a `gcc -x assembler`, ejecuta el binario y lee su código con `WEXITSTATUS`. No deja archivos en `/tmp`.
- El binario es un ELF de verdad: `./lenguajito x.lj --asm > x.s && gcc x.s -o x && file x` muestra `ELF 64-bit LSB pie executable, x86-64`.
- La optimización se ve en el ensamblador: para `tests/tac/01_folding.lj` solo queda `movl $10, %esi` antes del `printf`, sin ninguna suma ni multiplicación.

## Qué no funciona todavía

- La división entre cero en ejecución ya no dice la línea y la columna: el binario no conoce el código fuente, así que el mensaje es solo `error en ejecucion: division entre cero` (en `stderr`, y sale con 1). Ninguna prueba del curso lo revisa.
- En `--tac`, `int x;` sin valor no genera instrucción. No afecta al programa, porque `--check` no deja leer una variable antes de asignarle valor (da `E01`), ni siquiera dentro de un `while` o de un `if`.
- `E04` solo detecta la división entre una **constante** cero, como pide la especificación (también si es una cuenta o comparación sin variables, como `5 / (1 < 0)`); con una variable que vale 0, el error aparece hasta `--run`.

## Pruebas

- Pruebas del curso: `make test-hito1` (4/4), `make test-hito2` (14/14: los 9 programas de `tests/validos/` con `--run` y los 5 de `tests/invalidos/` con `--check`), `make test-hito3` (15/15: las anteriores más `tests/tac/01_folding.lj` con `--tac`), `make test-hito4` (16/16: las del Hito 3 más una de `--asm`; los 9 válidos ya se corren con el binario generado) y `make test` (20/20: todas, incluidas las 4 del Hito 1).
- Pruebas propias en [`tests/propias/`](tests/propias/README.md): `valido1` a `valido3` (`--ast`), `invalido1` e `invalido2` (`--check`), `run1` a `run5` (`--run` con su `.out`) los casos de flujo y de recuperación (`invalido3` a `invalido5` y `valido4`), `01` a `06` para `--tac`, cada uno con su `.esperado`, e `invalido6` e `invalido7` para los casos límite de `E04`, la `ñ` y los enteros fuera de rango. Para el Hito 4: `run6` (división entre cero en ejecución), `run7` (`-2147483648 / -1`), `run8` (las 6 comparaciones con negativos), `run_h1` (un `while`) y `run_h2` (dos `while` anidados), todos con `--run` y su `.out`.

## Archivos

| Archivo | Qué hace | Responsable |
| :--- | :--- | :--- |
| `src/main.c`, `src/compilador.h` | interfaz de línea de comandos (vienen del curso) | — |
| `src/compilador.c` | conecta las etapas según el modo: `--tac`, `--asm` y `--run` con el binario | Jordi y José Manuel |
| `src/lexer.h`, `src/lexer.c` | tokens con línea y columna | María |
| `src/parser.h`, `src/parser.c` | parser LL(1): expresiones (Oscar), sentencias (Jordi) y declaraciones con `con_error` (Héctor) | Oscar, Jordi y Héctor |
| `src/ast.h`, `src/ast.c` | nodos del AST, impresión `--ast` y liberación de memoria | Jordi |
| `src/semantica.h`, `src/semantica.c` | tabla de símbolos con ámbitos y `--check` (José Manuel); inicialización sensible al flujo (Héctor) | José Manuel y Héctor |
| `src/entorno.h`, `src/evaluador.h`, `src/interprete.h` | contratos de las piezas de `--run` | Oscar |
| `src/entorno.c` | valores de las variables por ámbito | José Manuel |
| `src/evaluador.c` | cálculo de expresiones | Oscar |
| `src/interprete.c` | ejecución de las sentencias (`--run` del Hito 2; ya no se usa) | Jordi |
| `src/tac.h` | contrato del TAC (cuádruplos y funciones de cada quien) | Oscar |
| `src/tac.c` | lista de cuádruplos, contadores, imprimir y liberar | José Manuel |
| `src/tac_expr.c`, `src/plegado.c` | TAC de expresiones y plegado de constantes | Oscar |
| `src/tac_gen.c` | TAC de sentencias, etiquetas y nombres con shadowing | Jordi |
| `src/muerto.c` | eliminación de código muerto | Héctor |
| `src/codegen.h` | contrato del Hito 4 (del TAC a ensamblador) | Oscar |
| `src/asm_marco.c` | ranuras en la pila, operandos y el archivo `.s` completo (`generar_asm`) | José Manuel |
| `src/asm_expr.c` | ensamblador de copia, negación, aritmética, comparaciones y división | Oscar |
| `src/asm_control.c` | ensamblador de `goto`, `ifFalso`, etiquetas y `print` | Héctor |
| `src/enlace.c` | `--run`: ensamblar, enlazar y ejecutar el binario (`ejecutar_binario`) | José Manuel y Jordi |
| `tests/propias/` | pruebas del equipo: Hito 1 (Héctor), `run1` a `run5` (María), flujo y recuperación (Héctor), `01` a `05` de `--tac` (María), `test_muerto.c` (Héctor), `06_desborde` e `invalido6`/`invalido7` (Oscar), `run6` a `run8` (María) y `run_h1`/`run_h2` (Héctor) | Héctor, María y Oscar |
| `docs/avances.md`, `docs/entrega_hito1.md` | avances y bitácora de IA | María y Héctor |
| `docs/entrega_hito3.md`, `docs/entrega_hito4.md`, `docs/guion_demo.md` | entregas de los Hitos 3 y 4 y guion de la demo final | María |
