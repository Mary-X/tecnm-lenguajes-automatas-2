# Bitácora de Requerimientos y Auditoría IA — Sesión 26
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** TAC para Llamadas a Funciones  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Instrucciones param, call y return  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Al principio ponía siempre `CALL f, 2`, pero el número tiene que ser cuántos `PARAM` se emitieron de verdad, así que lo cuento con la variable `params`. El resultado también cambia el formato: si hay variable es `_t0 = CALL f, 1` y si no, solo `CALL f, 1`. Para la llamada anidada `f(g(x))` no tuve que hacer nada especial porque como uso `*n`, la segunda llamada se escribe después de la primera. Lo que agregué después de probar fue revisar que **todos** los `PARAM` y el `CALL` quepan antes de escribir, porque si no quedaban parámetros sueltos sin su `CALL`. También en `emitir_return` agregué la revisión de `dst` NULL.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Convención de paso de argumentos TAC |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc. api_sesion26.h declara:
  int emitir_llamada(char lineas[][64], int max, int *n, const char *funcion,
                     const char *a1, const char *a2, const char *resultado);
  void emitir_return(char *dst, int cap, const char *valor);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: TAC de llamadas, parámetros y retorno.
 - Por cada argumento no NULL (a1 y luego a2) escribir "PARAM x".
 - Luego "res = CALL f, k" (k = PARAM emitidos), o "CALL f, k" si resultado es NULL.
 - emitir_return escribe "RETURN v", o "RETURN" si valor es NULL.
 - Nunca más de max líneas. Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion26.h"
#include <stdio.h>
#include <string.h>

int emitir_llamada(char lineas[][64], int max, int *n, const char *funcion, const char *a1, const char *a2, const char *resultado) {
    if (lineas == NULL || n == NULL || funcion == NULL) {
        return -1;
    }

    int contador_params = 0;

    // Procesar el primer argumento si está presente
    if (a1 != NULL && *n < max) {
        snprintf(lineas[*n], 64, "PARAM %s", a1);
        (*n)++;
        contador_params++;
    }

    // Procesar el segundo argumento si está presente
    if (a2 != NULL && *n < max) {
        snprintf(lineas[*n], 64, "PARAM %s", a2);
        (*n)++;
        contador_params++;
    }

    // Emitir instrucción CALL de forma segura
    if (*n < max) {
        if (resultado != NULL && strlen(resultado) > 0) {
            snprintf(lineas[*n], 64, "%s = CALL %s, %d", resultado, funcion, contador_params);
        } else {
            snprintf(lineas[*n], 64, "CALL %s, %d", funcion, contador_params);
        }
        (*n)++;
    }

    return 0;
}

void emitir_return(char *dst, int cap, const char *valor) {
    if (dst == NULL || cap <= 0) {
        return;
    }

    if (valor != NULL && strlen(valor) > 0) {
        snprintf(dst, cap, "RETURN %s", valor);
    } else {
        snprintf(dst, cap, "RETURN");
    }
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Llamadas anidadas f(g(x))

### Salida del harness
```text
=== AUDITORIA SESION 26 - Llamadas, parametros y retorno ===
Caso                               esperado:              obtenido:              resultado
[ 1] PARAM x                            esperado: PARAM x      obtenido: PARAM x      OK
[ 2] PARAM y                            esperado: PARAM y      obtenido: PARAM y      OK
[ 3] CALL con dos argumentos
     esperado: _t0 = CALL f, 2
     obtenido: _t0 = CALL f, 2
     -> OK
[ 4] llamada anidada f(g(x))
     esperado: _t1 = CALL f, 1
     obtenido: _t1 = CALL f, 1
     -> OK
[ 5] CALL sin argumentos
     esperado: _t0 = CALL p, 0
     obtenido: _t0 = CALL p, 0
     -> OK
[ 6] RETURN con valor                   esperado: RETURN _t0   obtenido: RETURN _t0   OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion26.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos, pero igual que en la sesión 25 revisa el espacio por línea. Con `max = 2` y la llamada `f(x, y)` escribe `PARAM x` y `PARAM y` y **ya no cabe el `CALL`**, pero aun así regresa 0 como si todo hubiera salido bien. Esos dos `PARAM` quedan sueltos y la siguiente llamada del programa los tomaría como suyos. En mi versión cuento cuántas líneas necesito (`PARAM`s + 1) y si no caben regreso -1 sin escribir nada. La IA sí revisaba `funcion == NULL`, eso lo tomé para mi versión. Complejidad: O(1), máximo 3 líneas.

---
**Firma digital:** [mariajeje2006]
