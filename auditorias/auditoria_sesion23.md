# Bitácora de Requerimientos y Auditoría IA — Sesión 23
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Etiquetas y Saltos Incondicionales  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Generador de etiquetas e instrucciones goto  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Lo primero fue entender que el contador se usa **y luego** se avanza: `L0`, después `L1`, y así. Al principio lo hice directo con `snprintf` y `(*contador)++`, y pasaba el harness, pero al probar un `cap` de 2 con el contador en 10 me di cuenta de que la etiqueta se cortaba a `"L"` y aun así el contador avanzaba, o sea que se perdía `L10` y quedaba una etiqueta inválida. Lo arreglé revisando lo que regresa `snprintf`: solo avanzo si `escrito < cap`, y si no cupo dejo `dst` vacío. En `emitir_flujo` la diferencia es solo el formato: `"GOTO L2"` si es salto y `"L2:"` si es marca. También traté la etiqueta vacía `""` igual que `NULL`, porque si no salía `"GOTO "` o `":"` solitos.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Trazabilidad del flujo de control |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc. La cabecera
api_sesion23.h declara:
  void nueva_etiqueta(char *dst, int cap, int *contador);
  void emitir_flujo(char *dst, int cap, const char *etiqueta, int es_salto);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN: Generador de etiquetas y saltos para TAC.
 - nueva_etiqueta escribe "L<contador>" en dst y avanza el contador.
 - emitir_flujo escribe "GOTO <etiqueta>" si es_salto != 0, o "<etiqueta>:" si es 0.
 - Si la etiqueta es NULL, dst queda como cadena vacía.
 - Nunca escribir más de cap bytes; validar punteros NULL.
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion23.h"
#include <stdio.h>
#include <string.h>

void nueva_etiqueta(char *dst, int cap, int *contador) {
    // Validaciones criticas de seguridad
    if (dst == NULL || cap <= 0 || contador == NULL) {
        return;
    }

    // Se utiliza snprintf para evitar desbordamientos en el destino
    int escrito = snprintf(dst, (size_t)cap, "L%d", *contador);

    // Si la escritura fue exitosa y no se trunco, incrementamos de forma segura
    if (escrito > 0 && escrito < cap) {
        (*contador)++;
    }
}

void emitir_flujo(char *dst, int cap, const char *etiqueta, int es_salto) {
    // Validaciones de seguridad para el buffer destino
    if (dst == NULL || cap <= 0) {
        return;
    }

    // Tratamiento robusto para etiquetas nulas o vacias
    if (etiqueta == NULL) {
        dst[0] = '\0';
        return;
    }

    // Formateo condicional seguro segun el tipo de flujo de control solicitado
    if (es_salto) {
        snprintf(dst, (size_t)cap, "GOTO %s", etiqueta);
    } else {
        snprintf(dst, (size_t)cap, "%s:", etiqueta);
    }
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Saltos adelante y atrás estructurados

### Salida del harness
```text
=== AUDITORIA SESION 23 - Etiquetas y saltos incondicionales ===
Caso                               esperado:              obtenido:              resultado
[ 1] nueva_etiqueta(L0)                 esperado: L0           obtenido: L0           OK
[ 2] nueva_etiqueta(L5)                 esperado: L5           obtenido: L5           OK
[ 3] emitir_flujo(GOTO L2)              esperado: GOTO L2      obtenido: GOTO L2      OK
[ 4] emitir_flujo(marca L2)             esperado: L2:          obtenido: L2:          OK
[ 5] emitir_flujo(NULL)                 esperado:              obtenido:              OK
[ 6] nueva_etiqueta(L10)                esperado: L10          obtenido: L10          OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion23.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos y en algo lo hizo mejor que mi primera versión: revisa el valor de `snprintf` y no avanza el contador si la etiqueta no cupo (con `cap = 2` y contador 10 deja el contador en 10). Lo que **no** cuidó fue la etiqueta vacía: solo revisa `NULL`, entonces `emitir_flujo(dst, 16, "", 1)` escribe `"GOTO "` y con `es_salto = 0` escribe `":"`, que son líneas de TAC inválidas que el siguiente paso del compilador no sabría a dónde mandar. Además, cuando la etiqueta no cabe deja en `dst` el pedazo cortado (`"L"`) y como la función es `void` el que la llama no se entera. En mi versión trato `""` igual que `NULL` y, si no cupo, dejo `dst` vacío. Complejidad: O(1) en las dos funciones (el texto mide unos cuantos caracteres).

---
**Firma digital:** [mariajeje2006]

