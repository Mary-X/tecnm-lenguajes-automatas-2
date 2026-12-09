# Bitácora de Requerimientos y Auditoría IA — Sesión 38
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Enlace y Creación de Binarios ELF  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Llamada a ensamblador as y enlazador gcc  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> `codigo_salida` fue directo: el shell solo ve el byte bajo, así que `& 0xFF` hace que `-1` dé 255 y `256` dé 0. En `simbolos_sin_resolver` al principio copiaba la tabla a un arreglo de 1024 para usar `strtok`, pero me di cuenta de que una tabla más larga se cortaba y se perdían símbolos (probé con 300 símbolos y contaba 256). Lo cambié para recorrer la tabla directo, sin copiarla: salto espacios y tabuladores, mido cada token y cuento solo si **termina** en `:U` y tiene nombre antes, porque `":U"` solo no es un símbolo.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Generación de binario ejecutable nativo |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion38.h declara:
  int codigo_salida(int retorno_main);
  int simbolos_sin_resolver(const char *tabla);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN:
Ensamblado (as) y enlazado (gcc).
 - codigo_salida(r): lo que ve el shell en $?, o sea r & 0xFF.
 - simbolos_sin_resolver(tabla): tokens separados por espacios; cuenta los
   que terminan en ":U". Tabla vacía o NULL -> 0.
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion38.h"
#include <stdio.h>
#include <string.h>

int codigo_salida(int retorno_main) {
    // El sistema operativo Unix/Linux trunca el valor de retorno a 8 bits sin signo
    return retorno_main & 0xFF;
}

int simbolos_sin_resolver(const char *tabla) {
    if (tabla == NULL || *tabla == '\0') {
        return 0;
    }

    // Usamos un buffer local seguro en lugar de strdup para maxima portabilidad estándar C11
    char copia[1024];
    strncpy(copia, tabla, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    int contador = 0;
    char *token = strtok(copia, " ");

    while (token != NULL) {
        size_t len = strlen(token);
        // Validamos de forma segura que el token finalice exactamente con ":U"
        if (len >= 2 && token[len - 2] == ':' && token[len - 1] == 'U') {
            contador++;
        }
        token = strtok(NULL, " ");
    }

    return contador;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Comprobación de código de salida ($?)

### Salida del harness
```text
=== AUDITORIA SESION 38 - Llamada a ensamblador as y enlazador gcc ===
Caso                               esperado:              obtenido:              resultado
[ 1] codigo_salida(42)                  esperado: 42           obtenido: 42           OK
[ 2] codigo_salida(256)                 esperado: 0            obtenido: 0            OK
[ 3] codigo_salida(-1)                  esperado: 255          obtenido: 255          OK
[ 4] simbolos_sin_resolver("printf:U malloc:U main:T") esperado: 2            obtenido: 2            OK
[ 5] simbolos_sin_resolver("")          esperado: 0            obtenido: 0            OK
[ 6] simbolos_sin_resolver("main:T")    esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion38.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos, pero copia la tabla a `char copia[1024]` con `strncpy` antes de usar `strtok`. Si la tabla mide más de 1023 caracteres **se corta sin avisar**: con 300 símbolos `f:U` (1200 caracteres) cuenta **256**, y si el corte cae a la mitad de un nombre puede contar mal el último. Además cuenta `":U"` (sin nombre) como símbolo y solo separa por espacio, entonces `"a:U\tb:U"` con tabulador cuenta 1 en lugar de 2. En un programa grande el enlazador tiene cientos de símbolos, así que el límite fijo sí importa. En mi versión recorro la tabla original con un puntero, sin copiarla, separo por espacio y tabulador, y exijo que haya nombre antes de `:U`; con los 300 símbolos cuenta 300. Complejidad: O(L), una pasada.

---
**Firma digital:** [mariajeje2006]
