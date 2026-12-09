# Bitácora de Requerimientos y Auditoría IA — Sesión 35
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Paso de Argumentos por Registro  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Mapeo a registros RDI, RSI, RDX, RCX, R8, R9  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Lo hice con dos `switch`, uno para enteros (`%rdi`, `%rsi`, `%rdx`, `%rcx`, `%r8`, `%r9`) y otro para flotantes (`%xmm0` a `%xmm7`), porque así se ve clarito qué registro va en cada posición. Me confundía que el índice fuera "global", pero cada tipo lleva **su propio contador**: `(3, 'f')` es `%xmm3` aunque antes haya enteros. Al releer el contrato vi que también dice que `double` va en `%xmm`, así que acepté `'d'` igual que `'f'`. En `en_pila` cuento por separado lo que pasa de 6 enteros y de 8 flotantes, y agregué que si hay más flotantes que el total (o negativos) regrese -1.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Alineación de pila a 16 bytes |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion35.h declara:
  const char *registro_argumento(int indice, char tipo);
  int en_pila(int total, int flotantes);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN:
Paso de argumentos (System V ABI).
 - Enteros/punteros ('e'): %rdi, %rsi, %rdx, %rcx, %r8, %r9; después "pila".
 - Flotantes ('f'): %xmm0 a %xmm7, con contador propio; después "pila".
 - en_pila(total, flotantes): cuántos argumentos de la firma van a la pila.
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion35.h"
#include <stddef.h>

const char *registro_argumento(int indice, char tipo) {
    static const char *reg_enteros[] = {"%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9"};
    static const char *reg_flotantes[] = {"%xmm0", "%xmm1", "%xmm2", "%xmm3", "%xmm4", "%xmm5", "%xmm6", "%xmm7"};

    if (tipo == 'e') {
        if (indice >= 0 && indice < 6) {
            return reg_enteros[indice];
        }
    } else if (tipo == 'f') {
        if (indice >= 0 && indice < 8) {
            return reg_flotantes[indice];
        }
    }
    return "pila";
}

int en_pila(int total, int flotantes) {
    int enteros = total - flotantes;
    int exceso_enteros = (enteros > 6) ? (enteros - 6) : 0;
    int exceso_flotantes = (flotantes > 8) ? (flotantes - 8) : 0;
    return exceso_enteros + exceso_flotantes;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Funciones con múltiples parámetros

### Salida del harness
```text
=== AUDITORIA SESION 35 - Mapeo a registros RDI, RSI, RDX, RCX, R8, R9 ===
Caso                               esperado:              obtenido:              resultado
[ 1] registro_argumento(0, 'e')         esperado: %rdi         obtenido: %rdi         OK
[ 2] registro_argumento(5, 'e')         esperado: %r9          obtenido: %r9          OK
[ 3] registro_argumento(3, 'f')         esperado: %xmm3        obtenido: %xmm3        OK
[ 4] registro_argumento(6, 'e')         esperado: pila         obtenido: pila         OK
[ 5] en_pila(8, 0)                      esperado: 2            obtenido: 2            OK
[ 6] en_pila(7, 3)                      esperado: 0            obtenido: 0            OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion35.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos y sí revisa el rango del índice, pero solo reconoce `'e'` y `'f'`: con `registro_argumento(2, 'd')` (un `double`) regresa **"pila"**, cuando el contrato dice que float y double van en `%xmm`; ese argumento iría en `%xmm2`. Si el compilador lo pusiera en la pila, la función llamada lo buscaría en `%xmm2` y leería basura. Además `en_pila(3, 5)` (5 flotantes de 3 en total) regresa 0 como si fuera válido, y con totales negativos también. En mi versión `'d'` va a `%xmm` y `en_pila` regresa -1 cuando la firma no tiene sentido. Complejidad: O(1).

---
**Firma digital:** [mariajeje2006]
