/* tac.c - la estructura del codigo de tres direcciones (--tac).
 * Responsable: José Manuel.
 *
 * El TAC es una lista de cuadruplos que crece sola con realloc (se duplica
 * cuando se llena). Aqui tambien viven los contadores de temporales (_t0,
 * _t1...) y de etiquetas (L1, L2...), quitar un cuadruplo, imprimir en el
 * formato de docs/gramatica.md (seccion 8) y liberar todo. Es como el
 * entorno del Hito 2, pero para instrucciones.
 */
#include "tac.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define TAC_CAP_INICIAL 16

/* Copia segura: nunca se pasa de TAC_TEXTO y siempre termina en '\0'. */
static void copiar_campo(char dst[TAC_TEXTO], const char *src) {
    if (src == NULL) { dst[0] = '\0'; return; }
    size_t n = 0;
    while (n < TAC_TEXTO - 1 && src[n] != '\0') n++;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

Tac *tac_nuevo(void) {
    Tac *t = malloc(sizeof *t);
    if (t == NULL) return NULL;
    t->v = NULL;
    t->n = 0;
    t->cap = 0;
    t->temporales = 0;   /* el primero es _t0 */
    t->etiquetas = 1;    /* la primera es L1 */
    return t;
}

void tac_liberar(Tac *t) {
    if (t == NULL) return;
    free(t->v);
    free(t);
}

/* Agrega q al final. Si ya no cabe, duplica la capacidad. */
int tac_agregar(Tac *t, Cuadruplo q) {
    if (t == NULL) return 0;
    if (t->n == t->cap) {
        int nueva = (t->cap == 0) ? TAC_CAP_INICIAL : t->cap * 2;
        if (nueva <= t->cap) return 0;                       /* desbordamiento */
        Cuadruplo *v = realloc(t->v, (size_t)nueva * sizeof *v);
        if (v == NULL) return 0;                             /* la lista vieja sigue bien */
        t->v = v;
        t->cap = nueva;
    }
    Cuadruplo *dst = &t->v[t->n];
    dst->tipo = q.tipo;
    copiar_campo(dst->res, q.res);
    copiar_campo(dst->a, q.a);
    copiar_campo(dst->b, q.b);
    memcpy(dst->op, q.op, sizeof dst->op);
    dst->op[sizeof dst->op - 1] = '\0';
    t->n++;
    return 1;
}

void tac_temporal(Tac *t, char dst[TAC_TEXTO]) {
    if (dst == NULL) return;
    if (t == NULL) { dst[0] = '\0'; return; }
    snprintf(dst, TAC_TEXTO, "_t%d", t->temporales);
    t->temporales++;
}

void tac_etiqueta(Tac *t, char dst[TAC_TEXTO]) {
    if (dst == NULL) return;
    if (t == NULL) { dst[0] = '\0'; return; }
    snprintf(dst, TAC_TEXTO, "L%d", t->etiquetas);
    t->etiquetas++;
}

/* Borra v[i] y recorre los de atras una posicion, sin dejar huecos. */
void tac_quitar(Tac *t, int i) {
    if (t == NULL || i < 0 || i >= t->n) return;
    int atras = t->n - i - 1;
    if (atras > 0) memmove(&t->v[i], &t->v[i + 1], (size_t)atras * sizeof *t->v);
    t->n--;
}

void tac_imprimir(const Tac *t, FILE *f) {
    if (t == NULL || f == NULL) return;
    for (int i = 0; i < t->n; i++) {
        const Cuadruplo *q = &t->v[i];
        switch (q->tipo) {
            case TAC_BINARIA:  fprintf(f, "%s = %s %s %s\n", q->res, q->a, q->op, q->b); break;
            case TAC_COPIA:    fprintf(f, "%s = %s\n", q->res, q->a); break;
            case TAC_NEG:      fprintf(f, "%s = -%s\n", q->res, q->a); break;
            case TAC_GOTO:     fprintf(f, "goto %s\n", q->res); break;
            case TAC_IFFALSO:  fprintf(f, "ifFalso %s goto %s\n", q->a, q->res); break;
            case TAC_ETIQUETA: fprintf(f, "%s:\n", q->res); break;
            case TAC_PRINT:    fprintf(f, "print %s\n", q->a); break;
        }
    }
}

/* Un temporal es "_t" seguido de uno o mas digitos: _t0, _t12.
 * Asi una variable que se llame _tx no se confunde con un temporal. */
int tac_es_temporal(const char *s) {
    if (s == NULL || s[0] != '_' || s[1] != 't' || s[2] == '\0') return 0;
    for (const char *p = s + 2; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') return 0;
    }
    return 1;
}

/* Entero completo con '-' opcional ("5", "-5", "0") que cabe en int.
 * "5x", "x", "", "-", " 5" y "+5" no cuentan. valor puede ser NULL. */
int tac_es_literal(const char *s, int *valor) {
    if (s == NULL) return 0;
    const char *p = (s[0] == '-') ? s + 1 : s;
    if (*p < '0' || *p > '9') return 0;          /* al menos un digito, sin espacios */
    char *fin;
    errno = 0;
    long v = strtol(s, &fin, 10);
    if (*fin != '\0') return 0;                  /* sobra texto */
    if (errno == ERANGE || v < INT_MIN || v > INT_MAX) return 0;
    if (valor != NULL) *valor = (int)v;
    return 1;
}
