/* muerto.c - Hito 3: eliminacion de codigo muerto (Hector)
 *
 * Dos pases, que se repiten hasta que ninguno cambie nada:
 *   1. Temporales muertos: un _tN que nadie lee se quita junto con la
 *      instruccion que lo define (binaria, copia o negacion).
 *   2. Inalcanzable: despues de un goto (TAC_GOTO) se quita todo hasta
 *      la siguiente etiqueta.
 *
 * Nunca se quitan print, asignaciones a variables, etiquetas ni saltos.
 */
#include <string.h>
#include "tac.h"

/* 1 si algun cuadruplo lee el operando 'nombre'. Solo miramos los campos
 * que cada tipo realmente usa como operando (res es destino o etiqueta). */
static int esta_usado(const Tac *t, const char *nombre)
{
    for (int i = 0; i < t->n; i++) {
        const Cuadruplo *q = &t->v[i];
        switch (q->tipo) {
        case TAC_BINARIA:
            if (strcmp(q->a, nombre) == 0 || strcmp(q->b, nombre) == 0)
                return 1;
            break;
        case TAC_COPIA:
        case TAC_NEG:
        case TAC_IFFALSO:
        case TAC_PRINT:
            if (strcmp(q->a, nombre) == 0)
                return 1;
            break;
        case TAC_GOTO:
        case TAC_ETIQUETA:
            break;
        }
    }
    return 0;
}

/* Quita temporales que nadie lee. Repite mientras haya cambios, porque
 * quitar una instruccion puede dejar otro temporal sin uso. */
static int quitar_temporales_muertos(Tac *t)
{
    int total = 0;
    int cambio = 1;

    while (cambio) {
        cambio = 0;
        for (int i = 0; i < t->n; i++) {
            const Cuadruplo *q = &t->v[i];
            int define = (q->tipo == TAC_BINARIA || q->tipo == TAC_COPIA ||
                          q->tipo == TAC_NEG);

            if (define && tac_es_temporal(q->res) && !esta_usado(t, q->res)) {
                tac_quitar(t, i);
                total++;
                cambio = 1;
                i--; /* el siguiente cuadruplo ocupo la posicion i */
            }
        }
    }
    return total;
}

/* Despues de un goto incondicional, todo hasta la siguiente etiqueta es
 * inalcanzable. Se compara el tipo (TAC_GOTO), no el texto: ifFalso
 * tambien dice "goto" pero es condicional y si se ejecuta. */
static int quitar_inalcanzable(Tac *t)
{
    int total = 0;

    for (int i = 0; i < t->n; i++) {
        if (t->v[i].tipo == TAC_GOTO) {
            int j = i + 1;
            while (j < t->n && t->v[j].tipo != TAC_ETIQUETA) {
                tac_quitar(t, j); /* los demas se recorren, no hay j++ */
                total++;
            }
        }
    }
    return total;
}

int eliminar_codigo_muerto(Tac *t)
{
    int total = 0;
    int cambio = 1;

    if (t == NULL)
        return 0;

    /* Cada pase puede dejar trabajo para el otro (un goto quita la unica
     * lectura de un temporal). Se repiten hasta que ninguno cambie. */
    while (cambio) {
        int a = quitar_inalcanzable(t);
        int b = quitar_temporales_muertos(t);
        cambio = (a + b) > 0;
        total += a + b;
    }
    return total;
}
