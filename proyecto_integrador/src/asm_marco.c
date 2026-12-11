/* asm_marco.c - Hito 4 (José Manuel): el marco del archivo de ensamblador.
 *
 * - ranuras_juntar: le da un lugar en la pila (ranura) a cada variable y
 *   temporal distinto del TAC. La ranura k (desde 0) vive en -8*(k+1)(%rbp).
 * - asm_operando: traduce un operando del TAC a texto de ensamblador.
 * - generar_asm: escribe el archivo completo (.rodata, .text, prologo,
 *   cuerpo, epilogo y la rutina .Ldiv_cero). Es como tac.c, pero para el .s.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codegen.h"

/* Devuelve la ranura de 'x' o -1 si no la tiene. */
static int ranura_de(const Ranuras *r, const char *x) {
    for (int k = 0; k < r->n; k++) {
        if (strcmp(r->nombre[k], x) == 0) return k;
    }
    return -1;
}

/* Agrega 'x' si es variable o temporal y todavia no tiene ranura.
 * Los numeros y el texto vacio no ocupan lugar. 1 bien, 0 sin memoria. */
static int ranura_agregar(Ranuras *r, const char *x) {
    int valor;
    if (x[0] == '\0' || tac_es_literal(x, &valor)) return 1;
    if (ranura_de(r, x) >= 0) return 1;          /* cada nombre una sola vez */

    if (r->n == r->cap) {                        /* crece con realloc, como el TAC */
        int nueva = (r->cap == 0) ? 8 : r->cap * 2;
        char (*v)[TAC_TEXTO] = realloc(r->nombre, (size_t)nueva * sizeof *v);
        if (v == NULL) return 0;
        r->nombre = v;
        r->cap = nueva;
    }
    snprintf(r->nombre[r->n], TAC_TEXTO, "%s", x);
    r->n++;
    return 1;
}

int ranuras_juntar(Ranuras *r, const Tac *t) {
    for (int i = 0; i < t->n; i++) {
        const Cuadruplo *q = &t->v[i];
        /* En goto, ifFalso y etiqueta, res es una etiqueta: no es variable. */
        int res_es_etiqueta = (q->tipo == TAC_GOTO || q->tipo == TAC_IFFALSO
                               || q->tipo == TAC_ETIQUETA);
        if (!res_es_etiqueta && !ranura_agregar(r, q->res)) return 0;
        if (!ranura_agregar(r, q->a)) return 0;
        if (!ranura_agregar(r, q->b)) return 0;
    }
    return 1;
}

void ranuras_liberar(Ranuras *r) {
    if (r == NULL) return;
    free(r->nombre);
    r->nombre = NULL;
    r->n = 0;
    r->cap = 0;
}

/* "5" -> "$5", "-3" -> "$-3", la ranura k -> "-8*(k+1)(%rbp)". */
void asm_operando(const Ranuras *r, const char *x, char dst[TAC_TEXTO]) {
    int valor;
    if (tac_es_literal(x, &valor)) {
        snprintf(dst, TAC_TEXTO, "$%d", valor);
        return;
    }
    int k = ranura_de(r, x);
    if (k < 0) k = 0;   /* no deberia pasar: ranuras_juntar ya vio todos los nombres */
    snprintf(dst, TAC_TEXTO, "%d(%%rbp)", -8 * (k + 1));
}

int generar_asm(const Tac *t, FILE *f) {
    Ranuras r = {0};
    if (!ranuras_juntar(&r, t)) {
        ranuras_liberar(&r);
        return 0;
    }

    /* Textos fijos: el formato de printf y el mensaje de la division. */
    fprintf(f, "    .section .rodata\n");
    fprintf(f, ".Lfmt:\n");
    fprintf(f, "    .string \"%%d\\n\"\n");
    fprintf(f, ".Lmsg_div:\n");
    fprintf(f, "    .string \"error en ejecucion: division entre cero\\n\"\n");
    fprintf(f, ".Lmsg_fin:\n");

    /* Prologo. El subq se redondea a 16 para que la pila quede alineada
     * antes de cada call a printf. Sin ranuras no se escribe. */
    fprintf(f, "    .text\n");
    fprintf(f, "    .globl main\n");
    fprintf(f, "main:\n");
    fprintf(f, "    pushq %%rbp\n");
    fprintf(f, "    movq %%rsp, %%rbp\n");
    int bytes = (8 * r.n + 15) / 16 * 16;
    if (bytes > 0) fprintf(f, "    subq $%d, %%rsp\n", bytes);

    /* Cuerpo: los calculos los traduce Oscar y el control Héctor. */
    int internas = 0;   /* contador de .LdivN y .LfinN */
    for (int i = 0; i < t->n; i++) {
        const Cuadruplo *q = &t->v[i];
        switch (q->tipo) {
        case TAC_COPIA:
        case TAC_NEG:
        case TAC_BINARIA:
            asm_calculo(f, q, &r, &internas);
            break;
        case TAC_GOTO:
        case TAC_IFFALSO:
        case TAC_ETIQUETA:
        case TAC_PRINT:
            asm_control(f, q, &r);
            break;
        }
    }

    /* Epilogo: main regresa 0. */
    fprintf(f, "    movl $0, %%eax\n");
    fprintf(f, "    leave\n");
    fprintf(f, "    ret\n");

    /* Division entre cero: write(2, mensaje, largo) a stderr y exit(1).
     * El - 1 es para no mandar el \0 que agrega .string. exit tambien vacia
     * lo que printf tenga pendiente. */
    fprintf(f, ".Ldiv_cero:\n");
    fprintf(f, "    movl $2, %%edi\n");
    fprintf(f, "    leaq .Lmsg_div(%%rip), %%rsi\n");
    fprintf(f, "    movl $(.Lmsg_fin - .Lmsg_div - 1), %%edx\n");
    fprintf(f, "    call write@PLT\n");
    fprintf(f, "    movl $1, %%edi\n");
    fprintf(f, "    call exit@PLT\n");
    /* Evita el aviso del enlazador sobre la pila ejecutable. */
    fprintf(f, "    .section .note.GNU-stack,\"\",@progbits\n");

    ranuras_liberar(&r);
    return ferror(f) ? 0 : 1;
}
