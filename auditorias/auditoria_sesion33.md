# Bitácora de Requerimientos y Auditoría IA — Sesión 33
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Derramamiento a Memoria (Spilling)  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Manejo de pila ante agotamiento de registros  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> La idea de `ranuras_derrame` es sencilla: si hay más valores vivos que registros, los que sobran se van a la pila. Lo que me costó fue `victima_desalojo`, porque al principio no entendía por qué se saca el que se usa **más lejos** y no el más reciente. Es como guardar en la mochila lo que vas a ocupar pronto y dejar en el casillero lo que vas a usar al final. Para el empate uso `>` y no `>=`, así se queda el índice más chico (`{2,2,2}` da 0). Después de probar con números raros agregué que si `vivas` o `registros` son negativos regrese 0, porque `ranuras_derrame(3, -2)` me daba 5 ranuras que no tienen sentido.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Instrucciones push/pop hacia stack frame |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion33.h declara:
  int ranuras_derrame(int vivas, int registros);
  int victima_desalojo(const int *proximos, int n);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN:
Manejo de pila cuando se acaban los registros.
 - ranuras_derrame: cuántos valores no caben en los registros (0 si caben).
 - victima_desalojo: índice del valor cuyo próximo uso es el más lejano;
   en empate, el índice menor.
 - Arreglo NULL o vacío -> -1.
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion33.h"
#include <stddef.h>

int ranuras_derrame(int vivas, int registros) {
    if (vivas > registros) {
        return vivas - registros;
    }
    return 0;
}

int victima_desalojo(const int *proximos, int n) {
    if (proximos == NULL || n <= 0) {
        return -1;
    }

    int indice_victima = 0;
    int maximo_uso = proximos[0];

    for (int i = 1; i < n; i++) {
        if (proximos[i] > maximo_uso) {
            maximo_uso = proximos[i];
            indice_victima = i;
        }
    }

    return indice_victima;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Estrés con más de 10 variables activas

### Salida del harness
```text
=== AUDITORIA SESION 33 - Manejo de pila ante agotamiento de registros ===
Caso                               esperado:              obtenido:              resultado
[ 1] ranuras_derrame(12, 8)             esperado: 4            obtenido: 4            OK
[ 2] ranuras_derrame(10, 8)             esperado: 2            obtenido: 2            OK
[ 3] ranuras_derrame(3, 8)              esperado: 0            obtenido: 0            OK
[ 4] victima_desalojo({1,9,4}, 3)       esperado: 1            obtenido: 1            OK
[ 5] victima_desalojo({2,2,2}, 3)       esperado: 0            obtenido: 0            OK
[ 6] victima_desalojo(NULL, 0)          esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion33.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos y la búsqueda de la víctima está bien (revisa `NULL`, usa `>` estricto para el empate). El problema está en `ranuras_derrame`: no valida números negativos, entonces `ranuras_derrame(3, -2)` regresa **5 ranuras de derrame**, como si hubiera "menos dos registros". El harness nunca manda negativos, pero si el asignador de registros tuviera un error y pasara un número negativo, el compilador reservaría pila de más sin avisar. En mi versión regreso 0 si alguno de los dos es negativo. Complejidad: O(1) para las ranuras y O(n) para la víctima (una pasada).

---
**Firma digital:** [mariajeje2006]
