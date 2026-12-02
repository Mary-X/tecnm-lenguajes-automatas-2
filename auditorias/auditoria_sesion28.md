# Bitácora de Requerimientos y Auditoría IA — Sesión 28
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Optimización: Constant Folding  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Plegado y simplificación de constantes  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Para saber si un operando es número usé `sscanf(a, "%d%c", ...)`: si regresa 1 es que el número ocupa todo el texto, y si regresa 2 es que sobró algo (como en `3x`). Las identidades las puse antes del plegado (`x + 0`, `0 + x`, `x * 1`, `x * 0`). La división entre cero no se pliega, se deja igual. Lo que no había pensado era el desbordamiento: `2147483647 + 1` me daba `-2147483648`, porque sumaba en `int`. Ahora calculo en `long long` y si el resultado no cabe en un `int` mejor no pliego y dejo la instrucción original. Tampoco pliego `INT_MIN / -1`, que también se desborda.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Reducción estática en compilación |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc. api_sesion28.h declara:
  void plegar(char *dst, int cap, const char *res, const char *op,
              const char *a, const char *b);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Plegado de constantes e identidades.
 - Si a y b son enteros completos, calcular y escribir "res = valor".
 - x + 0 y x * 1 -> "res = x"; x * 0 -> "res = 0".
 - Si el divisor es 0 o no se puede simplificar, escribir "res = a op b".
 - Nunca más de cap bytes. Sin main() y sin cambiar la firma.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion28.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

// Función auxiliar para determinar de forma estricta si es un entero
static bool es_entero_valido(const char *str, int *salida) {
    if (str == NULL || *str == '\0') return false;
    char *endptr;
    long val = strtol(str, &endptr, 10);
    if (*endptr != '\0') return false; // Debe consumirse toda la cadena
    *salida = (int)val;
    return true;
}

void plegar(char *dst, int cap, const char *res, const char *op, const char *a, const char *b) {
    int val_a = 0, val_b = 0;
    bool a_es_num = es_entero_valido(a, &val_a);
    bool b_es_num = es_entero_valido(b, &val_b);

    // 1. Identidades algebraicas con variables y constantes
    if (strcmp(op, "+") == 0) {
        if (b_es_num && val_b == 0) { // x + 0 -> x
            snprintf(dst, cap, "%s = %s", res, a);
            return;
        }
        if (a_es_num && val_a == 0) { // 0 + x -> x
            snprintf(dst, cap, "%s = %s", res, b);
            return;
        }
    }

    if (strcmp(op, "*") == 0) {
        // Identidad multiplicativa por 1 (x * 1 -> x , 1 * x -> x)
        if (b_es_num && val_b == 1) {
            snprintf(dst, cap, "%s = %s", res, a);
            return;
        }
        if (a_es_num && val_a == 1) {
            snprintf(dst, cap, "%s = %s", res, b);
            return;
        }
        // Identidad multiplicativa por 0 (x * 0 -> 0 , 0 * x -> 0)
        if ((b_es_num && val_b == 0) || (a_es_num && val_a == 0)) {
            snprintf(dst, cap, "%s = 0", res);
            return;
        }
    }

    // 2. Plegado de constantes puras (ambos operandos son números válidos)
    if (a_es_num && b_es_num) {
        int resultado = 0;
        bool resuelto = false;

        if (strcmp(op, "+") == 0) {
            resultado = val_a + val_b;
            resuelto = true;
        } else if (strcmp(op, "-") == 0) {
            resultado = val_a - val_b;
            resuelto = true;
        } else if (strcmp(op, "*") == 0) {
            resultado = val_a * val_b;
            resuelto = true;
        } else if (strcmp(op, "/") == 0) {
            if (val_b != 0) {
                resultado = val_a / val_b;
                resuelto = true;
            }
            // Si val_b es 0, no entra aquí, dejando la expresión intacta (evita división por cero)
        }

        if (resuelto) {
            snprintf(dst, cap, "%s = %d", res, resultado);
            return;
        }
    }

    // 3. Fallback: No se pudo optimizar nada
    snprintf(dst, cap, "%s = %s %s %s", res, a, op, b);
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Simplificación de expresiones constantes

### Salida del harness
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

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos y su validación de números con `strtol` y `*endptr != '\0'` está bien. El problema es que **calcula en `int` sin revisar desbordamiento**: `plegar(dst, 64, "_t0", "+", "2147483647", "1")` escribe `_t0 = -2147483648`. En C eso es comportamiento indefinido y, aunque no truena, el compilador cambiaría el resultado del programa sin avisar. Además convierte el `long` de `strtol` a `int` con `(int)val` sin revisar el rango, así que un literal enorme se recorta. En mi versión hago la cuenta en `long long` y solo pliego si el resultado cabe entre `INT_MIN` e `INT_MAX`; si no, dejo `_t0 = 2147483647 + 1`. Complejidad: O(L), L = largo de los operandos.

---
**Firma digital:** [mariajeje2006]
