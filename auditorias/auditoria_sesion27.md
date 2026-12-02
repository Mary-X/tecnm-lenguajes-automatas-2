# Bitácora de Requerimientos y Auditoría IA — Sesión 27
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Indexación de Arreglos en TAC  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Cálculo de desplazamientos base + offset  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Al principio escribía `_t0 = A[i]` directo, pero el índice primero se tiene que multiplicar por el ancho del elemento (`i * 4`) porque la memoria se cuenta en bytes. En 2D me equivoqué en el orden y puse `j * filas + i`, que lee otra celda; lo correcto es `i * filas + j` y luego por el ancho. Otro detalle que tenía mal: reservaba los temporales (`*temporales = t1 + 1`) **antes** de revisar `max`, entonces si no cabía regresaba 0 pero los temporales ya se habían gastado. Ahora valido todo primero (base, índice, ancho mayor que 0 y `max`) y solo después reservo.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Aplanado de direcciones unidimensionales |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc. api_sesion27.h declara:
  int emitir_acceso(char lineas[][64], int max, const char *base,
                    const char *indice, int ancho, int *temporales);
  int emitir_acceso_2d(char lineas[][64], int max, const char *base,
                       const char *i, const char *j, int filas, int ancho, int *temporales);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Desplazamientos de arreglos en TAC.
 - 1D: "_tA = indice * ancho" y "_tB = base[_tA]"; regresa 2.
 - 2D: "_tA = i * filas", "_tB = _tA + j", "_tC = _tB * ancho", "_tD = base[_tC]"; regresa 4.
 - Los temporales salen de (*temporales)++ y nunca se repiten.
 - Si base es NULL o no cabe en max, regresa 0.
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion27.h"
#include <stdio.h>
#include <stddef.h>

int emitir_acceso(char lineas[][64], int max, const char *base, const char *indice, int ancho, int *temporales) {
    if (base == NULL || lineas == NULL || temporales == NULL || max < 2) {
        return 0;
    }

    int t0 = (*temporales)++;
    int t1 = (*temporales)++;

    // _t0 = indice * ancho
    snprintf(lineas[0], 64, "_t%d = %s * %d", t0, indice, ancho);
    // _t1 = base[_t0]
    snprintf(lineas[1], 64, "_t%d = %s[_t%d]", t1, base, t0);

    return 2;
}

int emitir_acceso_2d(char lineas[][64], int max, const char *base, const char *i, const char *j, int filas, int ancho, int *temporales) {
    if (base == NULL || lineas == NULL || temporales == NULL || max < 4) {
        return 0;
    }

    int t0 = (*temporales)++;
    int t1 = (*temporales)++;
    int t2 = (*temporales)++;
    int t3 = (*temporales)++;

    // 1. _t0 = i * filas
    snprintf(lineas[0], 64, "_t%d = %s * %d", t0, i, filas);
    // 2. _t1 = _t0 + j
    snprintf(lineas[1], 64, "_t%d = _t%d + %s", t1, t0, j);
    // 3. _t2 = _t1 * ancho
    snprintf(lineas[2], 64, "_t%d = _t%d * %d", t2, t1, ancho);
    // 4. _t3 = base[_t2]
    snprintf(lineas[3], 64, "_t%d = %s[_t%d]", t3, base, t2);

    return 4;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Arreglos multidimensionales en TAC

### Salida del harness
```text
=== AUDITORIA SESION 27 - Desplazamientos para arreglos 1D y 2D ===
Caso                               esperado:              obtenido:              resultado
[ 1] 1D: i * 4                          esperado: _t0 = i * 4  obtenido: _t0 = i * 4  OK
[ 2] 1D: A[_t0]                         esperado: _t1 = A[_t0] obtenido: _t1 = A[_t0] OK
[ 3] 2D: i * 3                          esperado: _t0 = i * 3  obtenido: _t0 = i * 3  OK
[ 4] 2D: offset por ancho
     esperado: _t2 = _t1 * 4
     obtenido: _t2 = _t1 * 4
     -> OK
[ 5] 2D: M[_t2]                         esperado: _t3 = M[_t2] obtenido: _t3 = M[_t2] OK
[ 6] base NULL (sin acceso)             esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion27.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos y sí revisa `max` antes de reservar temporales (en eso estaba mejor que mi primera versión). Pero **no valida el índice ni el ancho**: con `ancho = 0` genera `_t0 = i * 0` y `_t1 = A[_t0]`, así que siempre lee `A[0]` sin importar el índice, y con `indice = NULL` escribe `_t0 = (null) * 4`. Las dos cosas pasan el harness sin error y producen TAC que lee la celda equivocada sin avisar. En mi versión regreso 0 si el índice es `NULL` o si el ancho (o las filas en 2D) es 0 o negativo. Complejidad: O(1), 2 líneas en 1D y 4 en 2D.

---
**Firma digital:** [mariajeje2006]
