# Pruebas propias

Programas del equipo, además de las pruebas doradas del curso.

| Archivo | Qué cubre | Salida esperada |
| :--- | :--- | :--- |
| `valido1.lj` | `while`, asignaciones y `print` | `valido1.ast` |
| `valido2.lj` | precedencia, paréntesis y menos unario `(neg ...)` | `valido2.ast` |
| `valido3.lj` | `if/else`, `while` y variable declarada dentro de un bloque | `valido3.ast` |
| `invalido1.lj` | caracteres inválidos `@` y `#` (`S01`) | `invalido1.check` |
| `invalido2.lj` | `E01` (no declarada y sin valor), `E02` y `E04` en una pasada | `invalido2.check` |

Para comprobarlas (desde `proyecto_integrador/`):

```bash
./lenguajito tests/propias/valido2.lj --ast        # debe ser igual a valido2.ast
./lenguajito tests/propias/invalido2.lj --check    # debe ser igual a invalido2.check y salir con 1
```

## Pruebas de --run (Hito 2)

| Archivo | Qué cubre | Salida esperada |
| :--- | :--- | :--- |
| `run1.lj` | `while` que calcula el factorial de 5 | `run1.out` |
| `run2.lj` | `if/else` con `>` y `==` | `run2.out` |
| `run3.lj` | shadowing en bloques anidados | `run3.out` |
| `run4.lj` | precedencia, paréntesis, menos unario y asociatividad | `run4.out` |
| `run5.lj` | `while` con `<=` (tabla del 3) | `run5.out` |

Para comprobar una (desde `proyecto_integrador/`):

```bash
./lenguajito tests/propias/run1.lj --run | diff - tests/propias/run1.out && echo OK
```

## Flujo y recuperación de errores (Hito 2)

Prueban la inicialización sensible al flujo de `semantica.c` y que un error de sintaxis en una declaración ya no provoque un `E01` en cascada. Todas empiezan con `int x = 5;`.

| Archivo | Qué cubre | Salida esperada |
| :--- | :--- | :--- |
| `invalido3.lj` | `if` sin `else`: lo asignado adentro no cuenta después (`E01`) | `invalido3.check` |
| `invalido4.lj` | `while`: lo asignado en el cuerpo no cuenta después del ciclo (`E01`) | `invalido4.check` |
| `invalido5.lj` | `int z = 5 # 2;` y luego `print(z)`: solo el `S01` del `#`, sin `E01` de más | `invalido5.check` |
| `valido4.lj` | `if/else` que asigna en las dos ramas: `--check` sin errores y `--run` imprime `1` | `valido4.out` |

Para comprobarlas (desde `proyecto_integrador/`):

```bash
./lenguajito tests/propias/invalido3.lj --check | diff - tests/propias/invalido3.check && echo OK
./lenguajito tests/propias/valido4.lj --run | diff - tests/propias/valido4.out && echo OK
```

## Pruebas de --tac (Hito 3)

Cada programa tiene su `.esperado` con el TAC exacto que debe salir, ya optimizado.

| Archivo | Qué cubre | Salida esperada |
| :--- | :--- | :--- |
| `01_suma_en_variable.lj` | `int a = 2 + 3;` se pliega y el temporal desaparece | `01_suma_en_variable.esperado` |
| `02_comparacion_constante.lj` | `3 < 5` se pliega a `1` | `02_comparacion_constante.esperado` |
| `03_ifelse.lj` | `if/else` con sus etiquetas `L1` y `L2` | `03_ifelse.esperado` |
| `04_while.lj` | `while` con etiqueta de inicio y de salida | `04_while.esperado` |
| `05_sombra_y_unario.lj` | menos unario y shadowing (`x.1`) | `05_sombra_y_unario.esperado` |
| `06_desborde.lj` | `2147483647 + 1` y `-INT_MIN` se pliegan dando la vuelta, igual que en `--run` | `06_desborde.esperado` |

## Pruebas de --run con el binario (Hito 4)

Los `.out` se sacaron del intérprete del Hito 2. Con el Hito 4, `--run` ejecuta el binario generado y debe imprimir lo mismo.

| Archivo | Qué cubre | Salida esperada |
| :--- | :--- | :--- |
| `run6.lj` | división entre una variable que vale 0: imprime `10`, el mensaje de error va a `stderr` y sale con 1 sin llegar al `print(5)` | `run6.out` |
| `run7.lj` | `INT_MIN / -1` y `INT_MIN * -1` dan `-2147483648` sin tronar el programa | `run7.out` |
| `run8.lj` | las seis comparaciones entre `-3` y `2`: `1 1 0 0 0 1` | `run8.out` |

Para comprobarlas (desde `proyecto_integrador/`):

```bash
./lenguajito tests/propias/run7.lj --run | diff - tests/propias/run7.out && echo OK
./lenguajito tests/propias/run6.lj --run; echo "codigo: $?"    # 10, el mensaje y codigo: 1
```

## Casos límite (después del Hito 3)

| Archivo | Qué cubre | Salida esperada |
| :--- | :--- | :--- |
| `invalido6.lj` | `INT_MIN / -1` en un divisor ya no truena `--check`; `5 / (1 < 0)` da `E04` | `invalido6.check` |
| `invalido7.lj` | la `ñ` da un solo `S01` y `99999999999` es `S01` por no caber en `int` | `invalido7.check` |

Para comprobar una (desde `proyecto_integrador/`):

```bash
./lenguajito tests/propias/04_while.lj --tac | diff - tests/propias/04_while.esperado && echo OK
```
