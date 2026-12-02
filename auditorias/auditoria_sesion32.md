# Bitácora de Requerimientos y Auditoría IA — Sesión 32
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Asignación Ingenua de Registros  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Asignador directo de temporales a registros  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Primero no entendía por qué `t0` es `-8` y no `0`: es porque en `0(%rbp)` está guardado el `%rbp` anterior, así que el primer temporal va en `-8(%rbp)` y cada uno ocupa 8 bytes más abajo: `-8 * (N + 1)`. Para validar el nombre reviso que empiece con `t`, que lo siguiente sea un dígito y que con `strtol` no sobre nada (`*fin == '\0'`); así `"t"`, `"tx"`, `"t1a"` y `"t-3"` regresan 0. También le puse un tope al número para que la multiplicación no se desborde. Los registros los hice con un `switch`, y el `default` cubre los índices de 4 en adelante y los negativos.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Uso de registros de propósito general |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion32.h declara:
  int slot_temporal(const char *temporal);
  const char *registro_de_trabajo(int indice);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Asignador directo de temporales.
 - slot_temporal("tN") regresa -8 * (N + 1); si el nombre no es 't' seguido
   de dígitos regresa 0.
 - registro_de_trabajo: 0 "%rax", 1 "%rbx", 2 "%r10", 3 "%r11"; cualquier
   otro índice "ninguno".
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion32.h"
#include <stdio.h>
#include <stddef.h>

int slot_temporal(const char *temporal) {
    int n;
    if (temporal == NULL || sscanf(temporal, "t%d", &n) != 1) {
        return 0;
    }
    return -8 * (n + 1);
}

const char *registro_de_trabajo(int indice) {
    static const char *const REGISTROS[] = { "%rax", "%rbx", "%r10", "%r11" };
    if (indice < 0 || indice >= 4) {
        return "ninguno";
    }
    return REGISTROS[indice];
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Mapeo eficiente de registros RAX, RBX

### Salida del harness
```text
=== AUDITORIA SESION 32 - Asignador directo de temporales a registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] slot_temporal("t0")                esperado: -8           obtenido: -8           OK
[ 2] slot_temporal("t7")                esperado: -64          obtenido: -64          OK
[ 3] slot_temporal("x")                 esperado: 0            obtenido: 0            OK
[ 4] registro_de_trabajo(0)             esperado: %rax         obtenido: %rax         OK
[ 5] registro_de_trabajo(3)             esperado: %r11         obtenido: %r11         OK
[ 6] registro_de_trabajo(4)             esperado: ninguno      obtenido: ninguno      OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion32.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos y los registros los hizo bien (sí revisa negativos). El problema está en `slot_temporal`: usa `sscanf(temporal, "t%d", &n)`, y `%d` acepta signo y se detiene en la primera letra. Con `"t-3"` lee `n = -3` y regresa **`+16`**, un desplazamiento **positivo**, o sea `16(%rbp)`, que está arriba del marco, donde vive la dirección de retorno de la función; escribir ahí rompería el programa. Con `"t1a"` regresa `-16`, igual que `t1`, así que dos nombres distintos compartirían ranura. En mi versión exijo que después de la `t` haya un dígito y que no sobre nada, y en los dos casos regreso 0. Complejidad: O(L) para el nombre y O(1) para el registro.

---
**Firma digital:** [mariajeje2006]
