# Bitácora de Requerimientos y Auditoría IA — Sesión 24
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Control de Flujo: Sentencia if-else  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Saltos condicionales y evaluación booleana  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Me costó entender el cortocircuito: en `a && b`, si `a` es falso ya no hace falta revisar `b`, así que las **dos** líneas saltan a la misma etiqueta con `IFFALSE`; en `a || b`, si `a` es verdadero ya se cumple todo, entonces se usa `IFTRUE`. Al principio tenía un `if/else` repetido para cada operando y quedaba muy largo; lo simplifiqué guardando en una variable `salto` si toca `IFFALSE` o `IFTRUE`. También cambié `sprintf` por `snprintf(..., 64, ...)`, porque con una condición muy larga `sprintf` escribía más de 64 caracteres y se pasaba a la siguiente línea del arreglo. Y agregué que con un operador que no sea `&` o `|`, o sin etiqueta, regrese 0.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Cortocircuito lógico en expresiones |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc. api_sesion24.h declara:
  int emitir_condicion(char lineas[][64], int max, const char *a, const char *b,
                       char op, const char *etiqueta);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Saltos condicionales con cortocircuito.
 - op '&' (AND): cada operando genera "IFFALSE x GOTO etiqueta".
 - op '|' (OR): cada operando genera "IFTRUE x GOTO etiqueta".
 - Si b es NULL solo se genera la línea de a.
 - Nunca más de max líneas; regresa cuántas escribió.
 - Sin main() y sin cambiar la firma.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion24.h"
#include <stdio.h>
#include <string.h>

int emitir_condicion(char lineas[][64], int max, const char *a, const char *b, char op, const char *etiqueta) {
    int cant_lineas = 0;

    // Evaluar primer operando (a)
    if (a != NULL && cant_lineas < max) {
        if (op == '&') {
            sprintf(lineas[cant_lineas], "IFFALSE %s GOTO %s", a, etiqueta);
        } else if (op == '|') {
            sprintf(lineas[cant_lineas], "IFTRUE %s GOTO %s", a, etiqueta);
        }
        cant_lineas++;
    }

    // Evaluar segundo operando (b) usando cortocircuito si existe
    if (b != NULL && cant_lineas < max) {
        if (op == '&') {
            sprintf(lineas[cant_lineas], "IFFALSE %s GOTO %s", b, etiqueta);
        } else if (op == '|') {
            sprintf(lineas[cant_lineas], "IFTRUE %s GOTO %s", b, etiqueta);
        }
        cant_lineas++;
    }

    return cant_lineas;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Condiciones compuestas con AND y OR

### Salida del harness
```text
=== AUDITORIA SESION 24 - Saltos condicionales con cortocircuito ===
Caso                               esperado:              obtenido:              resultado
[ 1] a && b (primer salto)
     esperado: IFFALSE a GOTO L9
     obtenido: IFFALSE a GOTO L9
     -> OK
[ 2] a && b (segundo salto)
     esperado: IFFALSE b GOTO L9
     obtenido: IFFALSE b GOTO L9
     -> OK
[ 3] a && b (dos saltos)                esperado: 2            obtenido: 2            OK
[ 4] a || b (primer salto)
     esperado: IFTRUE a GOTO L9
     obtenido: IFTRUE a GOTO L9
     -> OK
[ 5] a || b (segundo salto)
     esperado: IFTRUE b GOTO L9
     obtenido: IFTRUE b GOTO L9
     -> OK
[ 6] condicion simple (b NULL)
     esperado: IFFALSE a GOTO L0
     obtenido: IFFALSE a GOTO L0
     -> OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion24.md
```

* [x] Caso base y límites superados sin *Crash*.
* [ ] No existen accesos fuera de límites ni *Memory Leaks*. (en los casos del harness; el reporte describe un caso donde la IA escribe fuera de la línea)
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos, pero tiene tres problemas. (1) Si llega un operador que no es `&` ni `|` (por ejemplo `'^'`), **no escribe nada en la línea pero igual suma** `cant_lineas++`, así que regresa 2 con dos líneas llenas de basura. (2) No revisa la etiqueta: con `etiqueta = NULL` escribe `"IFFALSE a GOTO (null)"`. (3) Usa `sprintf` sin límite: con una condición de 70 caracteres la línea mide más de 64 y se escribe encima de la siguiente fila del arreglo. En mi versión regreso 0 si el operador no es válido o no hay etiqueta, y uso `snprintf(lineas[i], 64, ...)`. Complejidad: O(1), porque son a lo mucho dos líneas.

---
**Firma digital:** [mariajeje2006]
