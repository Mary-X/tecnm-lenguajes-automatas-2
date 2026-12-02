# Bitácora de Requerimientos y Auditoría IA — Sesión 25
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Control de Flujo: Bucles while y for  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Estructura de ciclo en instrucciones TAC  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> El orden de las líneas fue lo más difícil: en el `while` va la marca de inicio, luego `IFFALSE cond GOTO fin`, luego el `GOTO` de regreso y al final la marca de fin. En el `for` el `inicio` va **antes** de la marca y el `post` va antes del `GOTO` de regreso; yo al principio puse el `post` después y nunca se ejecutaba. Cada ciclo gasta dos etiquetas, por eso hago `*etiquetas += 2`. Lo que cambié después fue que antes revisaba `*n < max` línea por línea, y si no cabía todo quedaba un ciclo a medias (con la marca de inicio pero sin la de fin). Ahora calculo cuántas líneas lleva el ciclo completo (4 en el `while`, hasta 6 en el `for`) y si no caben no escribo nada.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Garantía de actualización de iterador |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc. api_sesion25.h declara:
  void emitir_while(char lineas[][64], int max, int *n, const char *cond, int *etiquetas);
  void emitir_for(char lineas[][64], int max, int *n, const char *inicio,
                  const char *cond, const char *post, int *etiquetas);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Esqueleto TAC de while y for.
 - while: "Lk:", "IFFALSE cond GOTO Lk+1", "GOTO Lk", "Lk+1:".
 - for: inicio, "Lk:", "IFFALSE cond GOTO Lk+1", post, "GOTO Lk", "Lk+1:".
   inicio y post pueden ser NULL y entonces no se escriben.
 - Cada ciclo toma dos etiquetas de *etiquetas; se escribe desde lineas[*n].
 - Nunca más de max líneas. Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion25.h"
#include <stdio.h>
#include <string.h>

void emitir_while(char lineas[][64], int max, int *n, const char *cond, int *etiquetas) {
    if (lineas == NULL || n == NULL || etiquetas == NULL || cond == NULL) {
        return;
    }

    int lbl_start = (*etiquetas)++;
    int lbl_end = (*etiquetas)++;

    // 1. L_start:
    if (*n < max) {
        snprintf(lineas[*n], 64, "L%d:", lbl_start);
        (*n)++;
    }
    // 2. IFFALSE cond GOTO L_end
    if (*n < max) {
        snprintf(lineas[*n], 64, "IFFALSE %s GOTO L%d", cond, lbl_end);
        (*n)++;
    }
    // 3. GOTO L_start
    if (*n < max) {
        snprintf(lineas[*n], 64, "GOTO L%d", lbl_start);
        (*n)++;
    }
    // 4. L_end:
    if (*n < max) {
        snprintf(lineas[*n], 64, "L%d:", lbl_end);
        (*n)++;
    }
}

void emitir_for(char lineas[][64], int max, int *n, const char *inicio, const char *cond, const char *post, int *etiquetas) {
    if (lineas == NULL || n == NULL || etiquetas == NULL || cond == NULL) {
        return;
    }

    int lbl_start = (*etiquetas)++;
    int lbl_end = (*etiquetas)++;

    // 1. Inicialización (si existe)
    if (inicio != NULL && *n < max) {
        snprintf(lineas[*n], 64, "%s", inicio);
        (*n)++;
    }
    // 2. L_start:
    if (*n < max) {
        snprintf(lineas[*n], 64, "L%d:", lbl_start);
        (*n)++;
    }
    // 3. IFFALSE cond GOTO L_end
    if (*n < max) {
        snprintf(lineas[*n], 64, "IFFALSE %s GOTO L%d", cond, lbl_end);
        (*n)++;
    }
    // 4. Actualización/post (si existe)
    if (post != NULL && *n < max) {
        snprintf(lineas[*n], 64, "%s", post);
        (*n)++;
    }
    // 5. GOTO L_start
    if (*n < max) {
        snprintf(lineas[*n], 64, "GOTO L%d", lbl_start);
        (*n)++;
    }
    // 6. L_end:
    if (*n < max) {
        snprintf(lineas[*n], 64, "L%d:", lbl_end);
        (*n)++;
    }
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Bucles anidados y condiciones de parada

### Salida del harness
```text
=== AUDITORIA SESION 25 - Esqueleto TAC de while y for ===
Caso                               esperado:              obtenido:              resultado
[ 1] while: marca de inicio             esperado: L0:          obtenido: L0:          OK
[ 2] while: condicion
     esperado: IFFALSE a < b GOTO L1
     obtenido: IFFALSE a < b GOTO L1
     -> OK
[ 3] dos ciclos sin colision            esperado: L2:          obtenido: L2:          OK
[ 4] for: inicializacion                esperado: i = 0        obtenido: i = 0        OK
[ 5] for: actualizacion                 esperado: i = i + 1    obtenido: i = i + 1    OK
[ 6] for sin post (NULL)                esperado: 5            obtenido: 5            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion25.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos y sí revisa los punteros `NULL`, pero revisa el espacio **línea por línea**. Lo probé con `max = 2`: escribe `L0:` y `IFFALSE a<b GOTO L1` y se detiene, o sea que queda un ciclo sin `GOTO L0` de regreso y sin la marca `L1:`. El salto `GOTO L1` apunta a una etiqueta que no existe y el ciclo nunca regresa. Además ya gastó las dos etiquetas (`etiquetas = 2`). En mi versión primero calculo cuántas líneas necesita el ciclo completo y, si `*n + total > max`, no escribo nada ni gasto etiquetas. Complejidad: O(1), máximo 6 líneas por ciclo.

---
**Firma digital:** [mariajeje2006]
