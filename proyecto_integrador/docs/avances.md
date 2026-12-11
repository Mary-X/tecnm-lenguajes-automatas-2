# Avances del proyecto

**Equipo:** José Manuel, Oscar Mauricio, María Jesús, Jordi Geovany y Héctor Iván  
**Repositorio:** https://github.com/jordipech76-boop/tecnm-lenguajes-automatas-2  
**Tag actual:** `v0.1-hito1`

Completa una sección antes de cada clase de avance. Tres bullets y el commit.

---

## Avance 0 · Sesión 05 · Hito 0

1. **Qué compila hoy** (comando exacto): `cd proyecto_integrador && make` genera `./lenguajito` sin warnings.
2. **Qué falla y por qué**: nada del compilador todavía; solo estaba la estructura que da el curso.
3. **Qué sigue**: leer `docs/gramatica.md`, repartir roles y empezar el lexer.
4. **Commit**: `361f194`

---

## Avance 1 · Sesión 08

1. **Qué compila hoy** (comando exacto): `make` y `./lenguajito tests/propias/valido1.lj --tokens` imprime un token por línea con `línea:columna TIPO lexema` y `EOF` al final. Ignora espacios y comentarios `//`.
2. **Qué falla y por qué**: el lexer ya marca `S01` con línea y columna (`./lenguajito tests/propias/invalido1.lj --tokens`), pero `--ast`, `--check` y los demás modos todavía dicen "sin implementar" porque falta el parser.
3. **Qué sigue**: parser descendente recursivo de expresiones, declaraciones y asignaciones, y `--ast`, para tener `make test-hito1` en verde en la sesión 10.
4. **Commit**: `b066d71`

---

## Avance 2 · Sesión 15

1. **Qué compila hoy** (comando exacto): `make`; `./lenguajito tests/propias/valido3.lj --ast` imprime el árbol completo con `if/else`, `while` y una variable declarada dentro de un bloque, y `./lenguajito tests/propias/invalido2.lj --check` reporta `E01`, `E02` y `E04` en una sola pasada usando la tabla de símbolos con ámbitos anidados.
2. **Qué falla y por qué**: `--run` todavía responde "sin implementar", así que las pruebas de `tests/validos/` no pasan. Además, la inicialización no sigue el flujo del programa: una asignación dentro de un `if` marca la variable como inicializada aunque el `if` no se cumpla.
3. **Qué sigue**: un intérprete que recorra el AST para `--run` (valores por ámbito, comparaciones que dan 1 o 0 y `print`), para tener `make test-hito2` en verde en la sesión 20.
4. **Commit**: `79864aa`

---

## Avance 3 · Sesión 25

1. **Qué compila hoy** (comando exacto): `make`; `make test-hito2` pasa 14/14 y `./lenguajito tests/validos/05_shadowing.lj --run` imprime `2` y `1` (la `x` del bloque tapa a la de afuera). `--check` y `--run` funcionan completos desde el Hito 2.
2. **Qué falla y por qué**: `./lenguajito tests/tac/01_folding.lj --tac` responde "modo --tac todavia sin implementar" y sale con 1, porque todavía no existe el código de tres direcciones: falta la estructura del TAC, la traducción de expresiones y sentencias, el plegado de constantes y la eliminación de código muerto. Por eso `make test-hito3` no pasa.
3. **Qué sigue**: repartir el Hito 3 según el Plan del Hito 3: `tac.h` y `tac_expr.c` + `plegado.c` (Oscar), `tac.c` (José Manuel), `tac_gen.c` y `--tac` en `compilador.c` (Jordi), `muerto.c` (Héctor), y pruebas propias con su TAC esperado, README, entrega y guion (María). Meta: `make test-hito3` en verde y tag `v0.3-hito3` en la sesión 30.
4. **Commit**: `9789f41` (el mismo del Hito 2, `v0.2-hito2`)

---

## Avance 4 · Sesión 35

1. **Qué compila hoy** (comando exacto): `make`; `make test-hito3` pasa 15/15 y `./lenguajito tests/tac/01_folding.lj --tac` imprime `print 10`. Después del tag `v0.3-hito3` corregimos casos límite: `E04` ya no truena con `INT_MIN / -1`, un entero que no cabe en `int` es `S01`, el plegado da la vuelta como un `int` de 32 bits y la `ñ` cuenta como un solo `S01` (`invalido6` e `invalido7` en `tests/propias/`).
2. **Qué falla y por qué**: `./lenguajito tests/validos/01_suma.lj --asm` responde "modo --asm todavia sin implementar" y sale con 1, porque todavía no existe el backend que pasa el TAC a ensamblador x86-64. Además, `--run` sigue interpretando el AST (`interprete.c`), y el Hito 4 pide que ejecute el binario generado. Por eso `make test-hito4` no pasa.
3. **Qué sigue**: repartir el Hito 4 según el Plan del Hito 4: `codegen.h` y `asm_expr.c` (Oscar), `asm_marco.c` (José Manuel), `asm_control.c` (Héctor), `--asm` y `--run` en `compilador.c` y `enlace.c` (Jordi), y pruebas propias de `--run`, README, entrega y guion (María). Meta: `make test` en verde (20/20) y tag `v1.0-hito4` en la sesión 40.
4. **Commit**: `756a05f`
