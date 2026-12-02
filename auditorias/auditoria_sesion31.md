# Bitácora de Requerimientos y Auditoría IA — Sesión 31
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Introducción a Ensamblador x86-64  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Mapeo de TAC a instrucciones mov/add/sub  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> `mnemonico` fue fácil: `+` es `addq`, `-` es `subq` y `*` es `imulq` (la `q` es de 64 bits). Lo difícil fue leer el cuádruplo. Usé `sscanf(tac, " t%d = %ld %c %ld %n", ...)`; el `%n` me dice cuántos caracteres se leyeron y así puedo revisar que no sobre texto después del segundo número. Si `sscanf` no regresa 4, falta alguna parte y regreso 0. Para la cuenta usé `unsigned long`, porque si un `long` se desborda en C es comportamiento indefinido y la CPU en cambio solo da la vuelta. Al principio olvidé el espacio antes de `t%d` en el formato y fallaba si la cadena empezaba con espacio.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Sintaxis estándar de ensamblador GNU |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion31.h declara:
  const char *mnemonico(char op);
  long ejecutar_tac(const char *tac);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Mapeo de TAC a instrucciones x86-64.
 - mnemonico: '+' -> "addq", '-' -> "subq", '*' -> "imulq", otro -> "nop".
 - ejecutar_tac recibe "tN = A op B" (A y B literales con signo) y regresa
   el resultado como lo calcula la CPU.
 - Operador desconocido o cuádruplo mal formado -> 0.
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion31.h"
#include <stdlib.h>
#include <string.h>

const char *mnemonico(char op) {
    switch (op) {
        case '+': return "addq";
        case '-': return "subq";
        case '*': return "imulq";
        default:  return "nop";
    }
}

long ejecutar_tac(const char *tac) {
    if (tac == NULL) {
        return 0;
    }
    const char *igual = strchr(tac, '=');
    if (igual == NULL) {
        return 0;
    }

    char *fin;
    long a = strtol(igual + 1, &fin, 10);
    while (*fin == ' ') fin++;
    char op = *fin;
    long b = strtol(fin + 1, NULL, 10);

    switch (op) {
        case '+': return a + b;
        case '-': return a - b;
        case '*': return a * b;
        default:  return 0;
    }
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Ejecución de operaciones aritméticas en CPU

### Salida del harness
```text
=== AUDITORIA SESION 31 - Mapeo de TAC a instrucciones mov/add/sub ===
Caso                               esperado:              obtenido:              resultado
[ 1] mnemonico('+')                     esperado: addq         obtenido: addq         OK
[ 2] mnemonico('*')                     esperado: imulq        obtenido: imulq        OK
[ 3] mnemonico('?')                     esperado: nop          obtenido: nop          OK
[ 4] ejecutar_tac("t0 = 4 + 5")         esperado: 9            obtenido: 9            OK
[ 5] ejecutar_tac("t1 = 10 - 25")       esperado: -15          obtenido: -15          OK
[ 6] ejecutar_tac("t2 = 7 * 6")         esperado: 42           obtenido: 42           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion31.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos y sí revisa `NULL`, pero **no comprueba que el cuádruplo esté completo ni bien formado**: busca el `=` con `strchr` y lee los números con `strtol` sin revisar dónde terminan. Los resultados: `"t0 = 4 + 5xyz"` da 9, `"t2 = 7 * 6 basura"` da 42, `"x = 2 * 3"` (sin temporal) da 6, y `"t3 = 8 +"` (sin segundo número) da 8. El contrato dice que un cuádruplo mal formado vale cero, y en los cuatro mi versión regresa 0. Esto importa porque el error se escondería: el compilador seguiría con un valor que parece correcto. Complejidad: O(L), L = largo del cuádruplo.

---
**Firma digital:** [mariajeje2006]
