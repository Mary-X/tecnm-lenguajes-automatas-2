# Bitácora de Requerimientos y Auditoría IA — Sesión 36
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Traducción de Comparaciones y Saltos  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Instrucciones cmp, jmp y saltos condicionales  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Aquí lo importante fue no confundir los saltos con signo y sin signo: `<` con signo es `jl` y sin signo es `jb`; `>` es `jg` o `ja`. El `==` y el `!=` son iguales en los dos casos (`je`, `jne`), por eso los reviso primero. Comparo el operador completo con `strcmp`, así `"="` o `"<>"` no se confunden con otro y regresan `nop` o falso. Al probar fuera del harness vi que si el operador llega `NULL`, `strcmp` truena, así que agregué esa revisión al inicio de las dos funciones.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Mapeo de banderas de estado de CPU |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion36.h declara:
  const char *salto_para(const char *operador, int con_signo);
  int evaluar_salto(const char *operador, long a, long b);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN:
Instrucciones cmp y saltos condicionales.
 - Operadores: <, <=, >, >=, ==, !=.
 - Con signo: jl, jle, jg, jge; sin signo: jb, jbe, ja, jae; == je, != jne.
 - Operador desconocido: salto_para -> "nop", evaluar_salto -> 0.
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion36.h"
#include <string.h>

const char *salto_para(const char *operador, int con_signo) {
    if (strcmp(operador, "==") == 0) {
        return "je";
    }
    if (strcmp(operador, "!=") == 0) {
        return "jne";
    }
    if (con_signo) {
        if (strcmp(operador, "<") == 0) return "jl";
        if (strcmp(operador, "<=") == 0) return "jle";
        if (strcmp(operador, ">") == 0) return "jg";
        if (strcmp(operador, ">=") == 0) return "jge";
    } else {
        if (strcmp(operador, "<") == 0) return "jb";
        if (strcmp(operador, "<=") == 0) return "jbe";
        if (strcmp(operador, ">") == 0) return "ja";
        if (strcmp(operador, ">=") == 0) return "jae";
    }
    return "nop";
}

int evaluar_salto(const char *operador, long a, long b) {
    if (strcmp(operador, "==") == 0) return a == b;
    if (strcmp(operador, "!=") == 0) return a != b;
    if (strcmp(operador, "<") == 0) return a < b;
    if (strcmp(operador, "<=") == 0) return a <= b;
    if (strcmp(operador, ">") == 0) return a > b;
    if (strcmp(operador, ">=") == 0) return a >= b;
    return 0;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Estructuras if y ciclos en ensamblador

### Salida del harness
```text
=== AUDITORIA SESION 36 - Instrucciones cmp, jmp y saltos condicionales ===
Caso                               esperado:              obtenido:              resultado
[ 1] salto_para("<", 1)                 esperado: jl           obtenido: jl           OK
[ 2] salto_para("<", 0)                 esperado: jb           obtenido: jb           OK
[ 3] salto_para("==", 0)                esperado: je           obtenido: je           OK
[ 4] evaluar_salto("<", 3, 5)           esperado: 1            obtenido: 1            OK
[ 5] evaluar_salto(">=", 5, 5)          esperado: 1            obtenido: 1            OK
[ 6] evaluar_salto("!=", 7, 7)          esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion36.md
```

* [ ] Caso base y límites superados sin *Crash*. (mi artesano sí; la IA truena con `NULL`, ver reporte)
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos y la tabla de saltos está bien, incluyendo que operadores inválidos como `"="` den `nop`/0. El problema es que **no revisa `NULL`**: `salto_para(NULL, 1)` llama `strcmp(NULL, "==")`, que es comportamiento indefinido (UBSan avisa *null pointer passed as argument 1*) y en la práctica truena con *segmentation fault*. Lo mismo pasa con `evaluar_salto(NULL, ...)`. En un compilador real eso pasaría si el parser deja una comparación sin operador por un error de sintaxis. En mi versión regreso `"nop"` y 0 cuando el operador es `NULL`. Complejidad: O(1), son 6 operadores fijos.

---
**Firma digital:** [mariajeje2006]
