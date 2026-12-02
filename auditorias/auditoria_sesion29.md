# Bitácora de Requerimientos y Auditoría IA — Sesión 29
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Optimización: Dead Code Elimination  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Detección de código inalcanzable  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> La idea es: copio las líneas hacia arriba mientras sean alcanzables, y después de un `GOTO` o `RETURN` me salto todo hasta la próxima etiqueta (línea que termina en `:`). Uso dos índices, `i` para leer y `escribir_index` para escribir, y solo copio con `strcpy` si son distintos. Mi primera versión usaba `strstr(linea, "GOTO")` y pasaba los 6 casos, pero al probar el esqueleto de un `if` me di cuenta de que `IFFALSE a < b GOTO L1` **también contiene "GOTO"** y me borraba el cuerpo del `if`. Lo cambié a `strncmp(linea, "GOTO ", 5) == 0`, que solo es verdad si la línea **empieza** con `GOTO`, o sea el salto incondicional.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Análisis de flujo tras retornos y gotos |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc. api_sesion29.h declara:
  int eliminar_muerto(char lineas[][64], int n);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Eliminación de código inalcanzable.
 - Conservar todo hasta un GOTO o RETURN (incluyéndolos).
 - Descartar lo que sigue hasta la próxima etiqueta (línea que termina en ':').
 - Compactar en el mismo arreglo sin cambiar el orden y regresar el nuevo tamaño.
 - Sin main() y sin cambiar la firma.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion29.h"
#include <stdio.h>
#include <string.h>

int eliminar_muerto(char lineas[][64], int n) {
    int escribir_index = 0;
    int codigo_muerto = 0;

    for (int i = 0; i < n; i++) {
        int longitud = strlen(lineas[i]);
        int es_etiqueta = (longitud > 0 && lineas[i][longitud - 1] == ':');

        if (es_etiqueta) {
            codigo_muerto = 0;
        }

        if (!codigo_muerto) {
            if (escribir_index != i) {
                strcpy(lineas[escribir_index], lineas[i]);
            }
            escribir_index++;
        }

        if (strstr(lineas[i], "GOTO") != NULL || strstr(lineas[i], "RETURN") != NULL) {
            codigo_muerto = 1;
        }
    }

    return escribir_index;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Eliminación de bloques inalcanzables

### Salida del harness
```text
=== AUDITORIA SESION 29 - Eliminacion de codigo inalcanzable ===
Caso                               esperado:              obtenido:              resultado
[ 1] tras GOTO: nuevo tamano            esperado: 4            obtenido: 4            OK
[ 2] tras GOTO: etiqueta viva           esperado: L1:          obtenido: L1:          OK
[ 3] tras RETURN: nuevo tamano          esperado: 4            obtenido: 4            OK
[ 4] tras RETURN: etiqueta viva         esperado: L5:          obtenido: L5:          OK
[ 5] sin codigo muerto                  esperado: 3            obtenido: 3            OK
[ 6] lista vacia                        esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion29.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos, pero tiene el mismo error que tenía mi primera versión: usa `strstr(lineas[i], "GOTO")`, que encuentra `GOTO` **en cualquier parte** de la línea. Con este TAC de un `if`: `IFFALSE a < b GOTO L1`, `_t0 = 1`, `x = _t0`, `L1:`, `RETURN x`, la IA regresa 3 líneas y **borra `_t0 = 1` y `x = _t0`**, que sí se ejecutan cuando la condición es verdadera. Es el error más peligroso de este bloque porque cambia lo que hace el programa sin dar ningún error. Mi versión corregida usa `strncmp(lineas[i], "GOTO ", 5)` y `strncmp(lineas[i], "RETURN", 6)`, y con el mismo TAC conserva las 5 líneas. Complejidad: O(n·L), una pasada copiando cada línea (L = 64).

---
**Firma digital:** [mariajeje2006]
