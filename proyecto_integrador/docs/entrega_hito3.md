# Entrega Hito 3: Lenguajito (Lenguajes y Autómatas II)

Equipo: José Manuel, Oscar Mauricio, María Jesús, Jordi Geovany y Héctor

## Qué se entrega
`--tac` genera el código de tres direcciones de un programa de Lenguajito, pliega constantes y quita código muerto. Se prueba con `make test-hito3` y con 5 programas propios en `tests/propias/`.

## Requisitos de la guía
| Requisito | Cómo se comprueba |
|---|---|
| --tac cubre expresiones, asignaciones, if/else, while y print | tests/propias/01 a 05 |
| Temporales únicos _t0, _t1... | tests/propias/03 y 04 |
| Plegado de constantes | tests/tac/01_folding.lj, propias 01, 02 y 05 |
| Eliminación de código muerto | propias 01 y 05 (desaparece _t0) |
| make test-hito3 en verde | `make test-hito3` |
| --tac de dos programas explicado en la demo | docs/guion_demo.md |
| README, esta entrega, tag v0.3-hito3 y demo | README.md, este archivo, tag de Jordi |

Resultado de `make test-hito3` al cerrar: **Hito 3: 15/15 pruebas superadas** (también `make test-hito1` 4/4 y `make test-hito2` 14/14). Las 5 pruebas propias coinciden con su `.esperado`, por ejemplo:

```bash
./lenguajito tests/propias/04_while.lj --tac | diff - tests/propias/04_while.esperado && echo OK
```

## Tabla C-R-E-O
| Integrante | IA que usó | Prompt | Qué se le corrigió |
|---|---|---|---|
| José Manuel | Claude | Como programador de C: escribir `tac.c` siguiendo el contrato de `tac.h` (de Oscar): lista de cuádruplos que crece con `realloc`, contadores de temporales (`_t0`...) y etiquetas (`L1`...), `tac_quitar` sin dejar huecos, `tac_imprimir` con las 7 formas de la sección 3 del plan y `tac_es_literal` que acepte negativos como `-5` y valores que quepan en `int`; compilar con `-Wall -Wextra -Werror` y sin fugas | **Aceptado con correcciones:** la primera versión copiaba los textos con `strncpy` y no compilaba con `-Werror` (aviso de truncamiento); se cambió por una copia manual que corta en 63 caracteres y siempre pone `'\0'`. Se quitó `strnlen`, que no es de C11. `tac_es_temporal` solo acepta `_t` seguido de números, para no confundir una variable como `_tx` con un temporal. Probado aparte con 19 casos y AddressSanitizer: imprime las 7 formas exactas, `tac_quitar` funciona al quitar el primero, uno de en medio y el último, crece a más de 1000 cuádruplos y no tiene fugas. |
| Oscar | Claude (Anthropic) | Hacer mi parte del Hito 3 siguiendo el Plan: el contrato `tac.h`, el TAC de las expresiones en postorden con el lugar del resultado (`tac_expr.c`) y el plegado de constantes con propagación de temporales (`plegado.c`), sin plegar la división entre cero ni lo que no cabe en un int | La primera versión propagaba -2147483648 dentro de una negación y dejaba `_t2 = --2147483648`; se cambió para no propagar ese valor a un `-`. Además, los dos .c se subieron antes que `tac.c` y `tac_gen.c` y el make dejó de compilar; se hizo revert y se subieron en orden |
| Jordi | Claude | Generar el TAC de las sentencias (`tac_gen.c`: declarar, asignar, print, bloques, if, if/else y while con shadowing `x.1`) y conectar `--tac` en `compilador.c`, siguiendo `tac.h` y las reglas del Plan del Hito 3 | La expresión de `int x = x + 1;` se traduce **antes** de declarar la `x` nueva (la de la derecha es la de afuera), y las etiquetas se piden antes de generar los cuerpos para que los ifs anidados no cambien la numeración |
| Héctor | Claude (Haiku 5.5) | "Necesito mi parte del hito 3", con el Plan del Hito 3 adjunto en .docx. Generó `src/muerto.c` (`eliminar_codigo_muerto`) y `tests/propias/test_muerto.c` (7 casos) | **Sin correcciones:** se subió como lo generó. Se verificó que cumple el plan: las 7 pruebas de `test_muerto.c` pasan con AddressSanitizer (quita temporales muertos en cadena y lo que sigue a un `goto`; conserva `print`, variables, etiquetas y no confunde `ifFalso` con `goto`) y `make test-hito3` da 15/15 |
| María | Claude | Pedí las pruebas con TAC esperado, el Avance 3, el README, la entrega y el guion a partir del Plan del Hito 3 | El comando venía como `./compilador --tac archivo.lj`; se corrigió a `./lenguajito archivo.lj --tac` (así se llama el ejecutable y el modo va después del archivo). El Avance 3 se pasó al formato de 4 puntos de `avances.md` |
