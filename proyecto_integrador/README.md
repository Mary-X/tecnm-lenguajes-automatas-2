# Compilador de Lenguajito · Proyecto Integrador

**Curso:** Lenguajes y Autómatas II (SCD-1016)  
**Equipo:** José Manuel, Oscar Mauricio, María Jesús, Jordi Geovany y Héctor Iván  
**Tag actual:** `v0.3-hito3` (el Hito 4 se cierra con `v1.0-hito4`)

Compilador escrito en C11 (`gcc -std=c11 -Wall -Wextra -Werror`, solo `libc`) con un parser descendente recursivo LL(1) hecho a mano. Las reglas están en [`../PROYECTO.md`](../PROYECTO.md) y el lenguaje en [`docs/gramatica.md`](docs/gramatica.md).

## Cómo se usa

```bash
cd proyecto_integrador
make                 # construye ./lenguajito
make test-hito1      # pruebas del Hito 1 (4/4)
make test-hito2      # pruebas del Hito 2 (14/14)
make test-hito3      # pruebas del Hito 3 (15/15)

./lenguajito tests/propias/valido1.lj --tokens     # un token por línea
./lenguajito tests/propias/valido2.lj --ast        # árbol en una línea
./lenguajito tests/propias/invalido2.lj --check    # diagnósticos, sale con 1
./lenguajito tests/validos/05_shadowing.lj --run   # ejecuta el programa: imprime 2 y 1
./lenguajito tests/propias/04_while.lj --tac       # código de tres direcciones ya optimizado
```

## Qué funciona

### Hito 1

- `--tokens`: `línea:columna TIPO lexema`, ignora espacios y comentarios `//`, termina en `EOF` y marca `S01` en caracteres inválidos (una letra como `ñ` cuenta como un solo carácter, aunque en UTF-8 ocupe dos bytes).
- `--ast`: declaraciones, asignaciones, `if/else`, `while`, `print`, bloques y expresiones con precedencia; el `-` unario es `(neg ...)` y el `+` unario no genera nodo.
- `--check`: `S01` de sintaxis con recuperación (varios errores por pasada, máximo 20), `E01`, `E02` y `E04`, en `stdout` con el formato `archivo:línea:columna: error EXX: mensaje`. Un entero que no cabe en `int` (más de 2147483647) es `S01`; el mínimo se escribe `-2147483647 - 1`, como en C.

### Hito 2

- `--run`: ejecuta el programa interpretando el AST. Primero hace la misma revisión de `--check`; si hay errores los imprime y sale con 1 sin ejecutar nada. Si no, recorre las sentencias y cada `print` escribe el valor seguido de `\n`.
  - **Entorno** (`entorno.c`): pila de ámbitos con el valor de cada variable. Cada bloque abre un ámbito y al cerrarlo sus variables desaparecen; la variable interna oculta a la externa (shadowing).
  - **Evaluador** (`evaluador.c`): números, variables, `neg`, `+ - * /` y las comparaciones, que dan 1 o 0. Revisa el divisor antes de dividir y las cuentas dan la vuelta como un `int` de 32 bits en vez de ser comportamiento indefinido.
  - **Intérprete** (`interprete.c`): declaraciones (sin valor quedan en 0), asignaciones, `print`, bloques, `if/else` y `while`, que vuelve a evaluar la condición en cada vuelta.
- Errores en ejecución: una división entre cero que no es constante (por ejemplo, `int z = 0; print(10 / z);`) pasa `--check`, pero `--run` la detecta, escribe `línea:columna: error en ejecucion: division entre cero` en `stderr` y sale con 1.
- **Inicialización sensible al flujo** en `--check`: lo que se asigna dentro de un `if` sin `else` o dentro de un `while` no cuenta después; en un `if/else`, la variable cuenta como asignada solo si se asignó en las dos ramas. Leerla antes da `E01`.
- **Sin E01 en cascada**: si una declaración falla después de leer el nombre (como `int z = 5 # 2;`), el parser la conserva marcada con `con_error`, así que usar `z` después ya no da un `E01` de más; solo sale el `S01` real.

### Hito 3

- `--tac`: primero hace la misma revisión que `--check`; si hay errores los imprime y sale con 1 sin generar nada. Si no, sigue esta línea: AST → generar el TAC → plegar constantes → quitar código muerto → imprimir. Los dos pases de optimización se repiten mientras alguno siga cambiando algo.
  - **Generar** (`tac_expr.c`, `tac_gen.c`): expresiones, asignaciones, `print`, bloques, `if`, `if/else` y `while`. Temporales `_t0, _t1...` que no se repiten y etiquetas `L1, L2...`. Con shadowing, la variable de adentro lleva sufijo (`x.1`).
  - **Plegar constantes** (`plegado.c`): resuelve las operaciones entre números y propaga los temporales. Las cuentas dan la vuelta como un `int` de 32 bits, igual que en `--run` (`2147483647 + 1` queda `-2147483648`); lo único que no pliega es una división entre cero.
  - **Código muerto** (`muerto.c`): quita los temporales que nadie usa y lo inalcanzable después de un `goto`. Nunca quita un `print`, una asignación a variable ni una etiqueta a la que alguien salta.
- Ejemplo: `./lenguajito tests/tac/01_folding.lj --tac` imprime solo `print 10`.

## Qué no funciona todavía

- `--asm` (Hito 4): responde "todavía sin implementar" y sale con 1.
- En `--tac`, `int x;` sin valor no genera instrucción (así lo acordamos en el plan). En `--run` esa variable vale 0; dentro de un `while`, en el TAC conservaría el valor de la vuelta anterior.
- `E04` solo detecta la división entre una **constante** cero, como pide la especificación (también si es una cuenta o comparación sin variables, como `5 / (1 < 0)`); con una variable que vale 0, el error aparece hasta `--run`.

## Pruebas

- Pruebas del curso: `make test-hito1` (4/4), `make test-hito2` (14/14: los 9 programas de `tests/validos/` con `--run` y los 5 de `tests/invalidos/` con `--check`) y `make test-hito3` (15/15: las anteriores más `tests/tac/01_folding.lj` con `--tac`).
- Pruebas propias en [`tests/propias/`](tests/propias/README.md): `valido1` a `valido3` (`--ast`), `invalido1` e `invalido2` (`--check`), `run1` a `run5` (`--run` con su `.out`) los casos de flujo y de recuperación (`invalido3` a `invalido5` y `valido4`), `01` a `06` para `--tac`, cada uno con su `.esperado`, e `invalido6` e `invalido7` para los casos límite de `E04`, la `ñ` y los enteros fuera de rango.

## Archivos

| Archivo | Qué hace | Responsable |
| :--- | :--- | :--- |
| `src/main.c`, `src/compilador.h` | interfaz de línea de comandos (vienen del curso) | — |
| `src/compilador.c` | conecta las etapas según el modo, incluidos `--run` y `--tac` | Jordi |
| `src/lexer.h`, `src/lexer.c` | tokens con línea y columna | María |
| `src/parser.h`, `src/parser.c` | parser LL(1): expresiones (Oscar), sentencias (Jordi) y declaraciones con `con_error` (Héctor) | Oscar, Jordi y Héctor |
| `src/ast.h`, `src/ast.c` | nodos del AST, impresión `--ast` y liberación de memoria | Jordi |
| `src/semantica.h`, `src/semantica.c` | tabla de símbolos con ámbitos y `--check` (José Manuel); inicialización sensible al flujo (Héctor) | José Manuel y Héctor |
| `src/entorno.h`, `src/evaluador.h`, `src/interprete.h` | contratos de las piezas de `--run` | Oscar |
| `src/entorno.c` | valores de las variables por ámbito | José Manuel |
| `src/evaluador.c` | cálculo de expresiones | Oscar |
| `src/interprete.c` | ejecución de las sentencias | Jordi |
| `src/tac.h` | contrato del TAC (cuádruplos y funciones de cada quien) | Oscar |
| `src/tac.c` | lista de cuádruplos, contadores, imprimir y liberar | José Manuel |
| `src/tac_expr.c`, `src/plegado.c` | TAC de expresiones y plegado de constantes | Oscar |
| `src/tac_gen.c` | TAC de sentencias, etiquetas y nombres con shadowing | Jordi |
| `src/muerto.c` | eliminación de código muerto | Héctor |
| `tests/propias/` | pruebas del equipo: Hito 1 (Héctor), `run1` a `run5` (María), flujo y recuperación (Héctor), `01` a `05` de `--tac` (María) y `test_muerto.c` (Héctor) | Héctor y María |
| `docs/avances.md`, `docs/entrega_hito1.md` | avances y bitácora de IA | María y Héctor |
| `docs/entrega_hito3.md`, `docs/guion_demo.md` | entrega del Hito 3 y guion de la demo | María |
