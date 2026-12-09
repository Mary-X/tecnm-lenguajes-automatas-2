# Bitácora de Requerimientos y Auditoría IA — Sesión 34
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Marco de Pila y Prólogo/Epílogo  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Configuración de punteros RBP y RSP  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Primero tuve que entender de dónde sale el desfase: al entrar a la función ya están la dirección de retorno (8 bytes) y el `%rbp` (8 bytes), o sea 16, más 8 por cada registro callee-saved. Busco el menor `N >= locales` que haga que `16 + 8·k + N` sea múltiplo de 16. Lo hice con un `while` que suma de uno en uno, que es más fácil de entender. Al principio tenía un atajo: si `locales == 0` regresaba 0 directo, pero al probar `marco_alineado(0, 1)` me di cuenta de que con **un** callee-saved la pila queda desalineada 8 bytes y hay que restar 8 aunque no haya locales. Quité el atajo. También agregué un tope para que la suma no se pase de `int`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Convención de llamada ABI System V |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion34.h declara:
  int marco_alineado(int locales, int callee_saved);
  const char *epilogo(void);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN:
Configuración de RBP y RSP.
 - El prólogo ya hizo push %rbp y empujó k registros callee-saved.
 - marco_alineado(locales, k): el menor N >= locales que deje %rsp alineado
   a 16 después de subq $N, %rsp. Negativos -> -1.
 - epilogo() regresa "leave; ret".
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion34.h"

int marco_alineado(int locales, int callee_saved) {
    if (locales < 0 || callee_saved < 0) {
        return -1;
    }
    if (locales == 0) {
        return 0;
    }

    // 8 bytes (retorno) + 8 bytes (rbp) + 8 * callee_saved
    int bytes_previos = 16 + (callee_saved * 8);

    // Sumamos las variables locales requeridas
    int total_bytes = bytes_previos + locales;

    // Redondeamos hacia arriba al siguiente múltiplo de 16
    int total_alineado = (total_bytes + 15) & ~15;

    // El espacio adicional N que necesitamos restar en la pila es la diferencia
    return total_alineado - bytes_previos;
}

const char *epilogo(void) {
    return "leave; ret";
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Preservación de registros Callee-Saved

### Salida del harness
```text
=== AUDITORIA SESION 34 - Configuracion de punteros RBP y RSP ===
Caso                               esperado:              obtenido:              resultado
[ 1] marco_alineado(0, 0)               esperado: 0            obtenido: 0            OK
[ 2] marco_alineado(8, 0)               esperado: 16           obtenido: 16           OK
[ 3] marco_alineado(24, 0)              esperado: 32           obtenido: 32           OK
[ 4] marco_alineado(8, 1)               esperado: 8            obtenido: 8            OK
[ 5] marco_alineado(-1, 0)              esperado: -1           obtenido: -1           OK
[ 6] epilogo()                          esperado: leave; ret   obtenido: leave; ret   OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion34.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> La IA pasó los 6 casos, pero tiene el mismo atajo que yo tenía: `if (locales == 0) return 0;`. Con `marco_alineado(0, 1)` regresa **0**, y con un registro callee-saved empujado la pila queda en 8 mod 16, o sea **desalineada**. Si esa función llama a otra que usa instrucciones SSE (como `printf` con flotantes), el programa puede tronar con *segmentation fault*. Lo correcto es 8. Además, con `marco_alineado(2147483640, 0)` la suma `16 + locales` se desborda (UBSan lo marca como *signed integer overflow*) y regresa -2147483648. En mi versión quité el atajo, así que `(0, 1)` da 8, y si el número es tan grande que se desbordaría regreso -1. Complejidad: O(1) en la IA; en la mía el `while` da a lo mucho 15 vueltas, así que también es O(1).

---
**Firma digital:** [mariajeje2006]
