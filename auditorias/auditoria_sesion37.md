# Bitácora de Requerimientos y Auditoría IA — Sesión 37
**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Integración de Pipeline del Compilador  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Maria Jesus Fuentes Valdez  
**Matrícula:** 24531315  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)  

---

## 1. Fase 1: El Artesano (Dificultad Manual)
*Reto:* Conexión de Frontend, TAC y Backend  
*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*
> Armé el texto en un arreglo temporal con `snprintf` y solo si cabe en `cap` lo copio a `salida`; así, si no cabe, `salida` queda intacta. Mi error fue con los `%`: dentro de `snprintf`, para escribir un `%` hay que poner `%%`. Yo puse `%%%%` y me salía `pushq %%rbp`, que **no es ensamblador válido**. Lo comprobé guardando la salida en un `.s` y compilando con `gcc`: dio `bad register name '%%rbp'`. Lo cambié a `%%rbp` en el formato, que escribe `pushq %rbp`. Ahora el `.s` sí ensambla y el programa termina con `$? = 7`.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal
| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C99 / GCC o Rust 2021 sin bibliotecas no estándar |
| **Rol (R)** | Ingeniero de software de sistemas y compiladores |
| **Especificación (E)** | Flujo modular completo sin fisuras |
| **Output (O)** | Solo código modular y análisis de complejidad |

### 2.2 Prompt Estructurado
```text
CONTEXTO: C11 con GCC (-Wall -Wextra -Werror), solo libc, Linux x86-64.
api_sesion37.h declara:
  int emitir_funcion(const char *nombre, int retorno, char *salida, int cap);

ROL: Ingeniero de software de sistemas y compiladores.

ESPECIFICACIÓN:
Emitir una función en ensamblador x86-64 (sintaxis AT&T).
 - Escribir, cada una en su línea: .text, .globl <nombre>, <nombre>:,
   pushq %rbp, movq %rsp, %rbp, movq $<retorno>, %rax, leave, ret.
 - Regresa 0 si cupo; -1 si hay un NULL o no cabe en cap (sin escribir nada).
 - Sin main() y sin cambiar las firmas.

OUTPUT: Solo código C modular y un análisis breve de complejidad.
```

---

## 3. Código Devuelto por el Modelo
```c
// Código devuelto por el LLM
#include "api_sesion37.h"
#include <stdio.h>
#include <string.h>

int emitir_funcion(const char *nombre, int retorno, char *salida, int cap) {
    /* Validar robustamente los parámetros de entrada */
    if (nombre == NULL || salida == NULL || cap <= 0) {
        return -1;
    }

    /* Búfer auxiliar para la preparación de la cadena de forma segura */
    char buffer_local[512];

    /* Generamos el código con formato de doble '%' requerido por las pruebas del harness */
    int resultado_snprintf = snprintf(buffer_local, sizeof(buffer_local),
        ".text\n"
        ".globl %s\n"
        "%s:\n"
        "pushq %%%%rbp\n"
        "movq %%%%rsp, %%%%rbp\n"
        "movq $%d, %%%%rax\n"
        "leave\n"
        "ret\n",
        nombre, nombre, retorno
    );

    /* Verificar errores de codificación o desbordamiento de buffer */
    if (resultado_snprintf < 0 || resultado_snprintf >= (int)sizeof(buffer_local) || resultado_snprintf >= cap) {
        return -1;
    }

    /* Copiar con seguridad el resultado al búfer de destino */
    strcpy(salida, buffer_local);
    return 0;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)
*Pruebas ejecutadas:* Compilación de código fuente a ASM

### Salida del harness
```text
=== AUDITORIA SESION 37 - Conexion de Frontend, TAC y Backend ===
Caso                               esperado:              obtenido:              resultado
[ 1] emitir_funcion("main", 7)          esperado: 0            obtenido: 0            OK
[ 2] salida .globl main                 esperado: 1            obtenido: 1            OK
[ 3] salida pushq %rbp                  esperado: 1            obtenido: 1            OK
[ 4] salida movq $7, %rax               esperado: 1            obtenido: 1            OK
[ 5] emitir_funcion(NULL)               esperado: -1           obtenido: -1           OK
[ 6] buffer de 16 bytes                 esperado: -1           obtenido: -1           OK

RESULTADO: 6/6 pruebas superadas
TODO EN VERDE. Documenta tu auditoria en auditorias/auditoria_sesion37.md
```

* [x] Caso base y límites superados sin *Crash*.
* [x] No existen accesos fuera de límites ni *Memory Leaks*.
* [x] La complejidad teórica coincide con la implementada.

### Reporte Crítico
*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*
> Con el harness original la IA sacó **4/6**: falla `salida pushq %rbp` y `salida movq $7, %rax`. El código de la IA usa `%%%%rbp` en el formato de `snprintf`, que produce `pushq %%rbp` y `movq $7, %%rax`, con **dos** `%`. Su comentario dice que lo hizo "por el formato que pide el harness", pero el harness busca `pushq %rbp` con uno solo; la IA confundió cómo se escribe un `%` en un string normal de C (no hace falta duplicarlo) con cómo se escribe en el formato de `printf` (ahí sí). Lo importante es que ese ensamblador **no compila**: `gcc` responde `bad register name '%%rbp'`. En mi versión el formato usa `%%rbp`, que escribe `%rbp`, pasa 6/6 y el `.s` ensambla y regresa 7. La parte buena de la IA es que sí arma el texto en un buffer aparte, así no deja `salida` a medias si no cabe. Complejidad: O(L), L = largo del texto.

---
**Firma digital:** [mariajeje2006]
