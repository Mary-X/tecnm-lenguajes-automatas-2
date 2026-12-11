/* asm_expr.c - ensamblador de las instrucciones que calculan (Hito 4, Oscar).
 *
 *   x = a          movl a, %eax / movl %eax, x
 *   x = -a         ... negl %eax ...
 *   x = a + b      ... addl b, %eax ...       (- con subl, * con imull)
 *   x = a < b      ... cmpl b, %eax / setl %al / movzbl %al, %eax ...
 *   x = a / b      revisa el divisor: 0 salta a .Ldiv_cero, -1 usa negl
 *                  (idivl truena con -2147483648 / -1), si no cltd + idivl
 */
#include <string.h>

#include "codegen.h"

/* addl, subl o imull; NULL si op no es + - * */
static const char *instr_aritmetica(const char *op) {
    if (strcmp(op, "+") == 0) return "addl";
    if (strcmp(op, "-") == 0) return "subl";
    if (strcmp(op, "*") == 0) return "imull";
    return NULL;
}

/* el set que prende %al cuando a op b es verdad; NULL si op no compara */
static const char *instr_set(const char *op) {
    if (strcmp(op, "<") == 0)  return "setl";
    if (strcmp(op, "<=") == 0) return "setle";
    if (strcmp(op, ">") == 0)  return "setg";
    if (strcmp(op, ">=") == 0) return "setge";
    if (strcmp(op, "==") == 0) return "sete";
    if (strcmp(op, "!=") == 0) return "setne";
    return NULL;
}

/* %eax = %eax / b, con los dos casos que el procesador no aguanta */
static void division(FILE *f, const char *b, int *internas) {
    int n = (*internas)++;
    fprintf(f, "    movl %s, %%ecx\n", b);
    fprintf(f, "    cmpl $0, %%ecx\n");
    fprintf(f, "    je .Ldiv_cero\n");
    fprintf(f, "    cmpl $-1, %%ecx\n");
    fprintf(f, "    jne .Ldiv%d\n", n);
    fprintf(f, "    negl %%eax\n");
    fprintf(f, "    jmp .Lfin%d\n", n);
    fprintf(f, ".Ldiv%d:\n", n);
    fprintf(f, "    cltd\n");
    fprintf(f, "    idivl %%ecx\n");
    fprintf(f, ".Lfin%d:\n", n);
}

void asm_calculo(FILE *f, const Cuadruplo *q, const Ranuras *r, int *internas) {
    char a[TAC_TEXTO], b[TAC_TEXTO], x[TAC_TEXTO];
    asm_operando(r, q->a, a);
    asm_operando(r, q->res, x);

    fprintf(f, "    movl %s, %%eax\n", a);
    if (q->tipo == TAC_NEG) {
        fprintf(f, "    negl %%eax\n");
    } else if (q->tipo == TAC_BINARIA) {
        const char *ins = instr_aritmetica(q->op);
        const char *set = instr_set(q->op);
        asm_operando(r, q->b, b);
        if (ins != NULL) {
            fprintf(f, "    %s %s, %%eax\n", ins, b);
        } else if (set != NULL) {
            fprintf(f, "    cmpl %s, %%eax\n", b);
            fprintf(f, "    %s %%al\n", set);
            fprintf(f, "    movzbl %%al, %%eax\n");
        } else {
            division(f, b, internas);
        }
    }
    fprintf(f, "    movl %%eax, %s\n", x);
}
