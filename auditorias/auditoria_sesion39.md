# Bitácora de Requerimientos y Auditoría IA — Sesión 39
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Auditoría de Rendimiento y Memoria  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Inspección de tiempos y fugas de memoria  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Para los bloques al principio sumé todos los bytes (`objetos * tamano`) y dividí entre el tamaño del bloque hacia arriba, pero eso supone que un objeto se puede **partir** entre dos bloques. Con objetos de 40 en bloques de 100 solo caben 2 por bloque (sobran 20), entonces 5 objetos necesitan 3 bloques y no 2. Lo cambié a calcular primero cuántos caben por bloque (`bloque / tamano`). Además mi versión anterior dividía entre `bloque` sin revisar, y con bloque 0 tronaba con *division by zero*; ahora regresa -1. En la bitácora de fugas reviso que cada token sea una sola letra, porque `"mm"` no es un token válido.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Compilador sin memory leaks en Heap |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion39.h declara:
  int bloques_arena(int objetos, int tamano, int bloque);
  int fugas_en_log(const char *log);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN:
Arenas y fugas de memoria.
 - bloques_arena: cuántos bloques de arena hacen falta para los objetos;
   cada bloque se llena antes de pedir otro.
 - fugas_en_log: tokens "m" (reserva) y "f" (libera) separados por espacios;
   regresa las reservas que quedaron vivas. Más f que m o token inválido -> -1.
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion39.h"
#include <stddef.h>

int bloques_arena(int objetos, int tamano, int bloque) {
    if (objetos <= 0 || tamano <= 0 || bloque <= 0) {
        return 0;
    }

    // Se utiliza aritmética de enteros de precisión extendida para evitar desbordamientos
    unsigned long long total_bytes = (unsigned long long)objetos * (unsigned long long)tamano;
    unsigned long long total_bloques = (total_bytes + (unsigned long long)bloque - 1) / (unsigned long long)bloque;

    return (int)total_bloques;
}

int fugas_en_log(const char *log) {
    if (log == NULL) {
        return -1;
    }

    int reservas_activas = 0;

    for (size_t i = 0; log[i] != '\0'; i++) {
        char ch = log[i];

        if (ch == ' ') {
            continue;
        }

        if (ch == 'm') {
            reservas_activas++;
        } else if (ch == 'f') {
            reservas_activas--;
            // Intento de liberación sin una reserva activa previa
            if (reservas_activas < 0) {
                return -1;
            }
        } else {
            // Carácter no permitido o token inválido
            return -1;
        }
    }

    return reservas_activas;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Compilación de programas largos

### Salida del harness
```text
=== AUDITORIA SESION 39 - Inspeccion de tiempos y fugas de memoria ===
Caso                               esperado:              obtenido:              resultado
[ 1] bloques_arena(1000, 32, 4096)      esperado: 8            obtenido: 8            OK
[ 2] bloques_arena(10, 32, 1024)        esperado: 1            obtenido: 1            OK
[ 3] bloques_arena(0, 32, 4096)         esperado: 0            obtenido: 0            OK
[ 4] fugas_en_log("m f")                esperado: 0            obtenido: 0            OK
[ 5] fugas_en_log("m m f")              esperado: 1            obtenido: 1            OK
[ 6] fugas_en_log("f")                  esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion39.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos e hizo bien en usar `unsigned long long` para que `objetos * tamano` no se desborde, pero tiene tres problemas. (1) **Parte los objetos**: `bloques_arena(5, 40, 100)` da 2, cuando en un bloque de 100 solo caben dos objetos de 40 y hacen falta 3; el programa se quedaría sin memoria. Con `(2, 200, 100)` da 4 aunque un objeto de 200 nunca cabe en un bloque de 100. (2) Con `bloque = 0` regresa 0 en silencio en lugar de marcar error. (3) En `fugas_en_log` revisa carácter por carácter y no token por token, así que `"mm f"` regresa 1 cuando `"mm"` es un token inválido y debería ser -1. En mi versión calculo los que caben por bloque, regreso -1 si el bloque es 0 o el objeto no cabe, y valido que cada token sea una sola letra. Complejidad: O(1) para los bloques y O(L) para la bitácora.

---
**Firma digital:** [mariajeje2006]
