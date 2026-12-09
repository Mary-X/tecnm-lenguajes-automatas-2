# Bitácora de Requerimientos y Auditoría IA — Sesión 40
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Hito 4: Demostración Final del Compilador  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Compilador Modular Funcional Completo  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Usé las funciones que ya traía el cuaderno (`saltar`, `leer_nombre`, `evaluar`) y lo que me tocaba era el ciclo de sentencias: si empieza con `return` evalúo y regreso, si no, es `nombre = expresión` y guardo o actualizo la variable en la tabla de 16. Para que `returned = 5` no se confunda con `return`, reviso que después de las 6 letras no siga otra letra (`!es_alnum(p[6])`). Mi problema fue que al probar `x = 1 + 2 + 3` el programa **se quedaba colgado**: `evaluar` solo lee `1 + 2`, sobra `+ 3`, y como no era `;` el puntero nunca avanzaba. Lo arreglé: si después de la expresión no viene `;` ni el final, el programa está mal formado y regreso 0. Lo mismo si una sentencia no empieza con un nombre o no tiene `=`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Reporte Final de Arquitectura y Pruebas |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion40.h (struct Variable { char nombre[16]; long valor; }) declara:
  long ejecutar_programa(const char *fuente);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN:
Demostración final: mini intérprete.
 - Sentencias separadas por ';': "x = expr" guarda el valor y "return expr"
   termina el programa con ese valor.
 - expr es un átomo (número o variable) o átomo op átomo (+ - *).
 - Variables no asignadas valen 0; máximo 16. Sin return, vacío o NULL -> 0.
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion40.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* Helpers locales estaticos para evitar colisiones de enlazado */
static const char *ia_saltar(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    return p;
}

static int ia_es_letra(char c) {
    return isalpha((unsigned char)c) || c == '_';
}

static int ia_es_alnum(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static const char *ia_leer_nombre(const char *p, char *destino, int cap) {
    int len = 0;
    while (ia_es_alnum(*p)) {
        if (len < cap - 1) destino[len++] = *p;
        p++;
    }
    destino[len] = '\0';
    return p;
}

static long ia_buscar(const Variable *vars, int n, const char *nombre) {
    for (int i = 0; i < n; i++) {
        if (strcmp(vars[i].nombre, nombre) == 0) return vars[i].valor;
    }
    return 0;
}

static const char *ia_leer_atomo(const char *p, const Variable *vars, int n, long *valor) {
    p = ia_saltar(p);
    int signo = 1;
    if (*p == '+' || *p == '-') {
        if (*p == '-') signo = -1;
        p++;
        p = ia_saltar(p);
    }
    if (*p >= '0' && *p <= '9') {
        long v = 0;
        while (*p >= '0' && *p <= '9') {
            v = v * 10 + (*p - '0');
            p++;
        }
        *valor = signo * v;
        return p;
    }
    if (ia_es_letra(*p)) {
        char nombre[16];
        p = ia_leer_nombre(p, nombre, 16);
        *valor = signo * ia_buscar(vars, n, nombre);
        return p;
    }
    *valor = 0;
    return p;
}

static long ia_evaluar(const char *p, const Variable *vars, int n, const char **fin) {
    long a = 0;
    long b = 0;
    p = ia_leer_atomo(p, vars, n, &a);
    p = ia_saltar(p);
    if (*p == '+' || *p == '-' || *p == '*') {
        char op = *p;
        p++;
        p = ia_leer_atomo(p, vars, n, &b);
        if (op == '+') a += b;
        else if (op == '-') a -= b;
        else a *= b;
    }
    *fin = p;
    return a;
}

long ejecutar_programa(const char *fuente) {
    if (fuente == NULL) {
        return 0;
    }

    Variable variables[16];
    int total_vars = 0;
    const char *p = fuente;

    while (*p != '\0') {
        p = ia_saltar(p);
        if (*p == '\0') {
            break;
        }

        // Analisis de sentencia de retorno
        if (strncmp(p, "return", 6) == 0 && !ia_es_alnum(p[6])) {
            p += 6;
            p = ia_saltar(p);
            const char *fin_expr = NULL;
            long resultado = ia_evaluar(p, variables, total_vars, &fin_expr);
            return resultado;
        }

        // Analisis de asignacion de variables
        char var_nombre[16];
        p = ia_leer_nombre(p, var_nombre, 16);
        p = ia_saltar(p);

        if (*p == '=') {
            p++;
            p = ia_saltar(p);
            const char *fin_expr = NULL;
            long valor_expr = ia_evaluar(p, variables, total_vars, &fin_expr);
            p = fin_expr;

            // Guardar o actualizar valor en la tabla local
            int pos = -1;
            for (int i = 0; i < total_vars; i++) {
                if (strcmp(variables[i].nombre, var_nombre) == 0) {
                    pos = i;
                    break;
                }
            }

            if (pos != -1) {
                variables[pos].valor = valor_expr;
            } else if (total_vars < 16) {
                strcpy(variables[total_vars].nombre, var_nombre);
                variables[total_vars].valor = valor_expr;
                total_vars++;
            }
        }

        p = ia_saltar(p);
        if (*p == ';') {
            p++;
        }
    }

    return 0;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Seis programas representativos (la batería de 10 va en el proyecto)

### Salida del harness
```text
=== AUDITORIA SESION 40 - Compilador Modular Funcional Completo ===
Caso                               esperado:              obtenido:              resultado
[ 1] x = 5; return x + 3                esperado: 8            obtenido: 8            OK
[ 2] x = 2; y = x * 3; return y - 1     esperado: 5            obtenido: 5            OK
[ 3] a = 4; b = a * a; return b         esperado: 16           obtenido: 16           OK
[ 4] return 7                           esperado: 7            obtenido: 7            OK
[ 5] x = 0; return x                    esperado: 0            obtenido: 0            OK
[ 6] return z                           esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion40.md
```

* [ ] Caso base y límites superados sin *Crash*. (mi artesano sí; la IA se queda en un ciclo infinito, ver reporte)
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos, y en lo principal está bien: lee el signo dentro del átomo, no confunde `returned` con `return` y no se sale de la tabla de 16. Pero tiene un **ciclo infinito**: con `x = 1 + 2 + 3; return x`, `ia_evaluar` solo consume `1 + 2`, el puntero queda en `+ 3`, no es `;`, y en la siguiente vuelta `ia_leer_nombre` no avanza porque `+` no es letra, así que el `while` nunca termina y el programa **se queda colgado** (lo comprobé con `timeout`). Además, sentencias mal formadas como `x 3;` se ignoran en silencio. Un compilador que se cuelga con una entrada inválida es peor que uno que marca error. En mi versión, si después de una expresión no viene `;` o el final, o si la sentencia no empieza con nombre y `=`, regreso 0 y termino. Complejidad: O(L · V), L = largo del programa y V = variables (máximo 16).

---
**Firma digital:** [mariajeje2006]
