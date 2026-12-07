# Bitácora de Requerimientos y Auditoría IA — Sesión 30
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Hito 3: Generador de TAC End-to-End  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Héctor Iván Varguez Andrade  
**Matrícula:** 24531321  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Traductor completo de AST a TAC  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Lo que más me costó fue llevar la cuenta de los temporales porque el contador solo debe subir cuando de verdad se emite una instrucción y no en cada nodo del árbol si no me quedaban huecos como _t1 sin que existiera _t0 también tuve que decidir cómo devolver el lugar del resultado en un solo texto ya sea un literal plegado o el último temporal y cuidar que una división entre cero no se pliegue sino que llegue al backend además de revisar el límite max para no escribir fuera del arreglo de líneas

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Contrato de Emisión Lineal Optimizada |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
Contexto: Estoy haciendo un compilador en C99 compilado con gcc -std=c11 -Wall -Wextra -Werror sin bibliotecas no estándar. Tengo un AST con nodos de tipo 'N' (número) 'V' (variable) y 'B' (operador binario) definidos en api_sesion30.h.

Rol: Actúa como ingeniero de software de sistemas y compiladores.

Especificación: Implementa int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max, char *resultado, int cap) que traduce el AST a código de tres direcciones (TAC) optimizado. Reglas: (1) un subárbol con dos operandos constantes se pliega a un literal y no emite instrucción (2) las identidades x + 0, x * 1 y x * 0 se resuelven sin generar operación (3) no plegar una división entre cero (4) los temporales se numeran _t0 _t1 solo cuando se emite una instrucción con el formato "_t0 = a + b" (5) escribe en resultado el literal o el temporal final (6) devuelve el número de líneas emitidas y -1 si hay error o se excede max (7) sin main() y sin variables globales.

Output: Solo el código C modular y un breve análisis de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
/* ia_sesion30_c.c - Fase 2: El Cientifico */
#include "api_sesion30.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    char txt[24];
    int cte;
    long val;
} Op;

typedef struct {
    char (*lin)[64];
    int max;
    int n;
    int error;
} Ctx;

static Op traducir(const Nodo *nd, Ctx *c) {
    Op r = { "", 0, 0 };
    Op a, b;

    if (nd == NULL || c->error) { c->error = 1; return r; }

    if (nd->tipo == 'N') {
        r.val = strtol(nd->valor, NULL, 10);
        r.cte = 1;
        snprintf(r.txt, sizeof r.txt, "%ld", r.val);
        return r;
    }
    if (nd->tipo == 'V') {
        snprintf(r.txt, sizeof r.txt, "%s", nd->valor);
        return r;
    }
    if (nd->tipo != 'B') { c->error = 1; return r; }

    a = traducir(nd->izq, c);
    b = traducir(nd->der, c);
    if (c->error) return r;

    /* Plegado de constantes (sin tocar la division entre cero) */
    if (a.cte && b.cte && !(nd->op == '/' && b.val == 0)) {
        switch (nd->op) {
            case '+': r.val = a.val + b.val; break;
            case '-': r.val = a.val - b.val; break;
            case '*': r.val = a.val * b.val; break;
            case '/': r.val = a.val / b.val; break;
            default: c->error = 1; return r;
        }
        r.cte = 1;
        snprintf(r.txt, sizeof r.txt, "%ld", r.val);
        return r;
    }

    /* Identidades algebraicas */
    if (nd->op == '*' && ((a.cte && a.val == 0) || (b.cte && b.val == 0))) {
        r.cte = 1;
        r.val = 0;
        snprintf(r.txt, sizeof r.txt, "0");
        return r;
    }
    if (b.cte && ((b.val == 0 && (nd->op == '+' || nd->op == '-')) ||
                  (b.val == 1 && (nd->op == '*' || nd->op == '/')))) return a;
    if (a.cte && ((a.val == 0 && nd->op == '+') ||
                  (a.val == 1 && nd->op == '*'))) return b;

    /* Emitir instruccion TAC */
    if (c->n >= c->max) { c->error = 1; return r; }
    snprintf(c->lin[c->n], 64, "_t%d = %s %c %s", c->n, a.txt, nd->op, b.txt);
    snprintf(r.txt, sizeof r.txt, "_t%d", c->n);
    c->n++;
    return r;
}

int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max, char *resultado, int cap) {
    Ctx c;
    Op r;

    if (raiz == NULL || lineas == NULL || resultado == NULL || cap <= 0) return -1;

    c.lin = lineas;
    c.max = max;
    c.n = 0;
    c.error = 0;

    r = traducir(raiz, &c);
    if (c.error) return -1;

    snprintf(resultado, (size_t)cap, "%s", r.txt);
    return c.n;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Suite de 5 programas complejos

### Salida del harness
```text
=== AUDITORIA SESION 30 - AST a TAC optimizado de punta a punta ===
Caso                               esperado:              obtenido:              resultado
[ 1] x + 2 * 3 (linea)                  esperado: _t0 = x + 6  obtenido: _t0 = x + 6  OK
[ 2] x + 2 * 3 (resultado)              esperado: _t0          obtenido: _t0          OK
[ 3] x * y + 2 * 3
     esperado: _t1 = _t0 + 6
     obtenido: _t1 = _t0 + 6
     -> OK
[ 4] todo constante: sin lineas         esperado: 0            obtenido: 0            OK
[ 5] todo constante: resultado          esperado: 45           obtenido: 45           OK
[ 6] x + 0 (identidad)                  esperado: x            obtenido: x            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion30.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Al revisar el código de la IA probé casos extra como x / (2 - 2) y x * 0 y también el límite de max y lo que más cuidé fue la división entre cero porque es común que una IA pliegue 5 / 0 en compilación y eso truena el compilador en mi caso la versión pedida con el contrato C-R-E-O ya la dejaba pasar al backend sin plegarla pero lo detecté probando esos árboles a mano y revisando cuántas líneas devolvía la función y que el resultado fuera el esperado además comprobé que si el árbol genera más instrucciones que max la función regresa -1 en lugar de escribir fuera del arreglo

---
**Firma digital:** kirito2906
