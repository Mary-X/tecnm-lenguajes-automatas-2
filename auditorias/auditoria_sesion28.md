# Bitácora de Requerimientos y Auditoría IA — Sesión 28

**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Optimización: Constant Folding  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** [Hector Ivan Varguez Andrade]  
**Matrícula:** [24531321]  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)

---

## 1. Fase 1: El Artesano (Dificultad Manual)

*Reto:* Plegado y simplificación de constantes.

*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*

> Al realizar el código tuve algunas dificultades para identificar cuándo los operandos eran números enteros y cuándo eran variables. También tuve que cuidar que las operaciones se calcularan correctamente y que el resultado se guardara en el formato solicitado. Otro detalle importante fue evitar que el programa realizara una división entre cero, ya que eso podría provocar un error durante la ejecución.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal

| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar. |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores. |
| **Especificación (E)** | Reducción estática de expresiones constantes y aplicación de identidades algebraicas durante la compilación. |
| **Output (O)** | Código modular en C que implemente la función `plegar()`, respetando la interfaz de `api_sesion28.h`. |

### 2.2 Prompt Estructurado

```text
CONTEXTO:
Estoy trabajando en la Sesión 28 de Lenguajes y Autómatas II.
Necesito implementar una función en C que realice plegado
de constantes y simplificación de expresiones TAC.

ROL:
Actúa como un ingeniero de software especializado en
compiladores y optimización de código.

ESPECIFICACIÓN:
Implementa la función:

void plegar(char *dst, int cap, const char *res,
            const char *op, const char *a, const char *b);

Debe cumplir con lo siguiente:

1. Calcular operaciones cuando ambos operandos sean
   números enteros completos.
2. Aplicar la identidad x + 0 = x.
3. Aplicar la identidad x * 1 = x.
4. Aplicar la identidad x * 0 = 0.
5. Si los operandos son variables, conservar la operación.
6. Si existe una división entre cero, no realizar
   el cálculo y conservar la expresión original.
7. Evitar desbordamientos numéricos.
8. Respetar la capacidad del arreglo de destino.
9. No incluir una función main().
10. Respetar la interfaz de api_sesion28.h.

OUTPUT:
Devuelve el código C completo, modular y compatible
con el harness de la Sesión 28.
```

---

## 3. Código Devuelto por el Modelo

```c
#include "api_sesion28.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <string.h>

static int convertir_entero(const char *texto, long long *valor) {
    char *fin;

    errno = 0;
    *valor = strtoll(texto, &fin, 10);

    return texto[0] != '\0' && *fin == '\0' && errno == 0;
}

void plegar(char *dst, int cap, const char *res,
            const char *op, const char *a, const char *b) {

    long long x = 0;
    long long y = 0;
    long long resultado = 0;

    int valido_a;
    int valido_b;
    int plegado = 0;

    if (dst == NULL || cap <= 0 || res == NULL ||
        op == NULL || a == NULL || b == NULL) {
        return;
    }

    valido_a = convertir_entero(a, &x);
    valido_b = convertir_entero(b, &y);

    if (strcmp(op, "+") == 0) {
        if (valido_b && y == 0) {
            snprintf(dst, (size_t)cap, "%s = %s", res, a);
            return;
        }

        if (valido_a && x == 0) {
            snprintf(dst, (size_t)cap, "%s = %s", res, b);
            return;
        }
    }

    if (strcmp(op, "*") == 0) {
        if ((valido_a && x == 0) ||
            (valido_b && y == 0)) {
            snprintf(dst, (size_t)cap, "%s = 0", res);
            return;
        }

        if (valido_a && x == 1) {
            snprintf(dst, (size_t)cap, "%s = %s", res, b);
            return;
        }

        if (valido_b && y == 1) {
            snprintf(dst, (size_t)cap, "%s = %s", res, a);
            return;
        }
    }

    if (valido_a && valido_b) {
        if (strcmp(op, "+") == 0) {
            plegado = !__builtin_add_overflow(x, y, &resultado);
        } else if (strcmp(op, "-") == 0) {
            plegado = !__builtin_sub_overflow(x, y, &resultado);
        } else if (strcmp(op, "*") == 0) {
            plegado = !__builtin_mul_overflow(x, y, &resultado);
        } else if (strcmp(op, "/") == 0 && y != 0 &&
                   !(x == LLONG_MIN && y == -1)) {
            resultado = x / y;
            plegado = 1;
        }
    }

    if (plegado) {
        snprintf(dst, (size_t)cap, "%s = %lld", res, resultado);
    } else {
        snprintf(dst, (size_t)cap, "%s = %s %s %s",
                 res, a, op, b);
    }
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)

*Pruebas ejecutadas:* Simplificación de expresiones constantes.

### Salida del harness — Artesano

```text
=== AUDITORIA SESION 28 - Plegado de constantes e identidades ===
Caso                               esperado:              obtenido:              resultado
[ 1] 3 + 5                              esperado: _t0 = 8      obtenido: _t0 = 8      OK
[ 2] 2 * 3                              esperado: _t0 = 6      obtenido: _t0 = 6      OK
[ 3] 7 - 10                             esperado: _t0 = -3     obtenido: _t0 = -3     OK
[ 4] x + 0                              esperado: _t0 = x      obtenido: _t0 = x      OK
[ 5] x + y (sin plegar)                 esperado: _t0 = x + y  obtenido: _t0 = x + y  OK
[ 6] 10 / 0 (no plegar)                 esperado: _t0 = 10 / 0 obtenido: _t0 = 10 / 0 OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion28.md
```

### Salida del harness — Científico

```text
=== AUDITORIA SESION 28 - Plegado de constantes e identidades ===
Caso                               esperado:              obtenido:              resultado
[ 1] 3 + 5                              esperado: _t0 = 8      obtenido: _t0 = 8      OK
[ 2] 2 * 3                              esperado: _t0 = 6      obtenido: _t0 = 6      OK
[ 3] 7 - 10                             esperado: _t0 = -3     obtenido: _t0 = -3     OK
[ 4] x + 0                              esperado: _t0 = x      obtenido: _t0 = x      OK
[ 5] x + y (sin plegar)                 esperado: _t0 = x + y  obtenido: _t0 = x + y  OK
[ 6] 10 / 0 (no plegar)                 esperado: _t0 = 10 / 0 obtenido: _t0 = 10 / 0 OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion28.md
```

- [x] Caso base y límites superados sin *Crash*.
- [x] No existen accesos fuera de límites ni *Memory Leaks*.
- [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico

*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*

> Al revisar el código me enfoqué en los casos donde los operandos no son números, como cuando se utilizan variables, y en la división entre cero. También consideré que podían presentarse números demasiado grandes para el tipo de dato utilizado.
>
> Para evitar esos problemas se comprobó que los operandos fueran números enteros completos antes de realizar las operaciones. También se agregaron validaciones para evitar divisiones entre cero y desbordamientos numéricos. Cuando no se puede realizar una optimización, se conserva la expresión original.
>
> Finalmente, ejecuté el harness para comprobar que las seis pruebas funcionaran correctamente tanto en el código del Artesano como en el del Científico.

---

**Firma digital:** [kirito2906]

