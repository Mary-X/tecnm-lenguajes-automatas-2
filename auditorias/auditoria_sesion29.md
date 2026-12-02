# Bitácora de Requerimientos y Auditoría IA — Sesión 29

**Materia:** Lenguajes y Autómatas II (SCD-1016)  
**Tema:** Optimización: Eliminación de Código Muerto (Dead Code Elimination)  
**Docente Titular:** MCC. Iván Márquez Larios (`ijmarquezl`)  
**Estudiante:** Héctor Ivan Varguez Andrade  
**Matrícula:** 24531321  
**Track:** C (el harness evalúa C; la versión en Rust es opcional y no se califica con este harness)

---

## 1. Fase 1: El Artesano (Dificultad Manual)

*Reto:* Eliminación de instrucciones inalcanzables después de GOTO o RETURN.

*Describe qué problema o restricción de memoria/sintaxis identificaste al codificar a mano:*

> Al realizar el código tuve que identificar cuándo una instrucción ya no podía ejecutarse después de encontrar un GOTO o un RETURN. Una de las dificultades fue conservar las etiquetas, porque indican dónde puede continuar la ejecución del programa. También tuve que cuidar que las instrucciones restantes se copiaran correctamente dentro del mismo arreglo, respetando su orden original y evitando modificar las que todavía eran necesarias.

---

## 2. Fase 2: El Científico (Ingeniería de Requerimientos C-R-E-O)

### 2.1 Matriz de Especificación Formal

| Elemento C-R-E-O | Definición Técnica |
| :--- | :--- |
| **Contexto (C)** | C11 / GCC con bibliotecas estándar de C. |
| **Rol (R)** | Ingeniero de software especializado en compiladores y optimización de código. |
| **Especificación (E)** | Detectar y eliminar instrucciones inalcanzables después de GOTO o RETURN, conservando las etiquetas y compactando el arreglo original. |
| **Output (O)** | Función modular `eliminar_muerto()` en C, compatible con `api_sesion29.h` y sin incluir `main()`. |

### 2.2 Prompt Estructurado

```text
CONTEXTO:
Estoy trabajando en la Sesión 29 de Lenguajes y Autómatas II.
Necesito implementar una función en C para eliminar código
inalcanzable de una lista de instrucciones TAC.

ROL:
Actúa como un ingeniero de software especializado en
compiladores y optimización de código.

ESPECIFICACIÓN:
Implementa la función:

int eliminar_muerto(char lineas[][64], int n);

Debe cumplir con lo siguiente:

1. Detectar instrucciones GOTO y RETURN.
2. Conservar las instrucciones GOTO y RETURN.
3. Eliminar las instrucciones posteriores hasta encontrar
   una etiqueta que termine en dos puntos.
4. Conservar todas las etiquetas porque siempre son alcanzables.
5. Compactar las instrucciones en el mismo arreglo.
6. Mantener el orden original de las instrucciones.
7. Devolver 0 cuando la lista esté vacía.
8. No utilizar memoria dinámica.
9. No incluir una función main().
10. Respetar la compilación con -std=c11 -Wall -Wextra -Werror.

OUTPUT:
Devuelve el código C completo, modular y compatible
con api_sesion29.h.
```

---

## 3. Código Devuelto por el Modelo

```c
#include "api_sesion29.h"
#include <string.h>
#include <ctype.h>

static int buscar_etiqueta(const char *linea) {
    int longitud = (int)strlen(linea);

    while (longitud > 0 &&
           isspace((unsigned char)linea[longitud - 1])) {
        longitud--;
    }

    return longitud > 0 && linea[longitud - 1] == ':';
}

static int buscar_terminador(const char *linea) {
    while (isspace((unsigned char)*linea)) {
        linea++;
    }

    if (strncmp(linea, "GOTO", 4) == 0 &&
        (linea[4] == '\0' ||
         isspace((unsigned char)linea[4]))) {
        return 1;
    }

    if (strncmp(linea, "RETURN", 6) == 0 &&
        (linea[6] == '\0' ||
         isspace((unsigned char)linea[6]))) {
        return 1;
    }

    return 0;
}

int eliminar_muerto(char lineas[][64], int n) {
    int posicion = 0;
    int descartar = 0;
    int i;

    if (n <= 0) {
        return 0;
    }

    for (i = 0; i < n; i++) {

        if (buscar_etiqueta(lineas[i])) {
            descartar = 0;
        }

        if (descartar == 0) {

            if (posicion != i) {
                strcpy(lineas[posicion], lineas[i]);
            }

            posicion++;

            if (buscar_terminador(lineas[i])) {
                descartar = 1;
            }
        }
    }

    return posicion;
}
```

---

## 4. Fase 3: El Auditor (Resultados del Test Harness)

*Pruebas ejecutadas:* Eliminación de código inalcanzable después de GOTO y RETURN.

### Salida del harness — Artesano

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

### Salida del harness — Científico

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

- [x] Caso base y límites superados sin *Crash*.
- [x] Las seis pruebas del harness terminaron correctamente.
- [x] La implementación conserva las etiquetas y respeta el orden de las instrucciones.

### Reporte Crítico

*¿Qué caso borde o problema omitió la IA y cómo lo solucionaste?*

> Un caso que no se probó directamente en el harness fue cuando aparecen varias instrucciones inalcanzables seguidas después de un GOTO o RETURN antes de encontrar una etiqueta. La IA debía asegurarse de que ninguna de esas instrucciones se conservara por error.
>
> Revisé el funcionamiento del ciclo y comprobé que la variable que controla el código muerto mantiene activado el descarte hasta encontrar una etiqueta. De esta manera se pueden eliminar varias instrucciones seguidas y conservar la etiqueta que permite continuar con el programa.
>
> También revisé el caso de una lista vacía para asegurar que la función devolviera cero sin intentar leer posiciones del arreglo.

---

**Firma digital:** [kirito2906]
