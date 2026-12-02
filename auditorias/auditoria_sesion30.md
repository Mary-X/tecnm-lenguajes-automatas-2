# Bitácora de Requerimientos y Auditoría IA — Sesión 30
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Hito 3: Generador de TAC End-to-End  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Traductor completo de AST a TAC  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Es un recorrido recursivo: primero resuelvo el hijo izquierdo y el derecho y después decido. Si los dos quedaron como número, pliego y no escribo línea; por eso `(2+3)*(4+5)` llega a `45` sin emitir nada. Si no, aplico identidades o escribo `_tN = izq op der`. Para saber si un hijo quedó como número reviso el texto con `es_num_str`. Al probar fuera del harness encontré tres cosas: `10 / 0` se plegaba a `0` (porque mi `evaluar` regresaba 0 en la división entre cero), `x * 1` y `x * 0` no se simplificaban aunque el contrato los pide, y un hijo `NULL` dejaba la línea como `_t0 = x + `. Ahora no pliego divisiones entre cero, agregué las identidades del `*` y un hijo `NULL` se escribe como `?` para que el error se vea en el TAC.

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
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc. api_sesion30.h declara el
struct Nodo (tipo 'N' número, 'V' variable, 'B' binario; op; valor[16]; izq; der) y:
  int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max,
                      char *resultado, int cap);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: AST a TAC optimizado.
 - Recorrido en postorden; si los dos hijos son constantes, plegar sin emitir línea.
 - Resolver x + 0, x * 1 y x * 0 sin emitir operación.
 - Si no, emitir "_tN = izq op der".
 - Escribir en resultado el literal o temporal final y regresar cuántas líneas emitió.
 - Sin main() y sin cambiar la firma.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion30.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

static int t_index = 0;

static bool es_const_num(const char *str) {
    if (str == NULL || *str == '\0') return false;
    if (*str == '-' || *str == '+') str++;
    if (*str == '\0') return false;
    while (*str) {
        if (*str < '0' || *str > '9') return false;
        str++;
    }
    return true;
}

static int resolver_operacion(int l_val, char op, int r_val) {
    switch (op) {
        case '+': return l_val + r_val;
        case '-': return l_val - r_val;
        case '*': return l_val * r_val;
        case '/': return r_val != 0 ? l_val / r_val : 0;
        default: return 0;
    }
}

static int evaluar_ast(const Nodo *n, char lineas[][64], int max, int *lineas_count, char *res) {
    if (n == NULL) return 0;

    if (n->tipo == 'V') {
        strcpy(res, n->valor);
        return 0;
    }
    if (n->tipo == 'N') {
        strcpy(res, n->valor);
        return atoi(n->valor);
    }

    char res_izq[64] = "";
    char res_der[64] = "";
    int val_izq = evaluar_ast(n->izq, lineas, max, lineas_count, res_izq);
    int val_der = evaluar_ast(n->der, lineas, max, lineas_count, res_der);

    // Plegado de constantes
    if (es_const_num(res_izq) && es_const_num(res_der)) {
        int res_calc = resolver_operacion(val_izq, n->op, val_der);
        sprintf(res, "%d", res_calc);
        return res_calc;
    }

    // Identidad suma con cero (x + 0 o 0 + x)
    if (n->op == '+') {
        if (es_const_num(res_der) && val_der == 0) {
            strcpy(res, res_izq);
            return val_izq;
        }
        if (es_const_num(res_izq) && val_izq == 0) {
            strcpy(res, res_der);
            return val_der;
        }
    }

    // Generación de instrucción TAC estándar si no aplica simplificación completa
    if (*lineas_count < max) {
        sprintf(res, "_t%d", t_index++);
        sprintf(lineas[*lineas_count], "%s = %s %c %s", res, res_izq, n->op, res_der);
        (*lineas_count)++;
    }

    return 0;
}

int generar_tac_opt(const Nodo *raiz, char lineas[][64], int max, char *resultado, int cap) {
    t_index = 0;
    int lineas_count = 0;
    char res_temp[64] = "";

    evaluar_ast(raiz, lineas, max, &lineas_count, res_temp);

    strncpy(resultado, res_temp, cap - 1);
    resultado[cap - 1] = '\0';

    return lineas_count;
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
> La IA pasó los 6 casos, pero el harness no prueba tres cosas que sí fallan. (1) **`10 / 0` se pliega a `0`**: su `resolver_operacion` regresa 0 cuando el divisor es 0, así que el resultado del programa cambia en silencio; lo correcto es no plegar y dejar `_t0 = 10 / 0`. (2) El prompt pedía `x * 1` y `x * 0`, pero la IA solo implementó la identidad de la suma, entonces `x * 1` sale como `_t0 = x * 1`. (3) Con un hijo `NULL` escribe `_t0 = x + ` con el operando vacío. Además usa una variable `static t_index`, que funciona porque la reinicia en cada llamada, pero no serviría si dos partes del compilador la usaran al mismo tiempo. En mi versión no pliego divisiones entre cero, agregué las identidades del `*` y un hijo `NULL` sale como `?`. Complejidad: O(N), N = nodos del árbol, y O(h) de pila por la recursión.

---
**Firma digital:** [mariajeje2006]
