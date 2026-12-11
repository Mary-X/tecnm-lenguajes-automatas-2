/* asm_control.c - Hito 4 (Héctor): traducción del control y la salida.
 * TAC_GOTO, TAC_IFFALSO, TAC_ETIQUETA y TAC_PRINT -> ensamblador x86-64 AT&T.
 * Contrato: codegen.h
 */
#include <stdio.h>
#include "codegen.h"

void asm_control(FILE *f, const Cuadruplo *q, const Ranuras *r) {
    char op[TAC_TEXTO];

    switch (q->tipo) {

    case TAC_GOTO:                          /* goto L1 */
        fprintf(f, "    jmp .%s\n", q->res);
        break;

    case TAC_IFFALSO:                       /* ifFalso a goto L1 */
        asm_operando(r, q->a, op);
        fprintf(f, "    movl %s, %%eax\n", op);
        fprintf(f, "    cmpl $0, %%eax\n");
        fprintf(f, "    je .%s\n", q->res);
        break;

    case TAC_ETIQUETA:                      /* L1: */
        fprintf(f, ".%s:\n", q->res);
        break;

    case TAC_PRINT:                         /* print a */
        asm_operando(r, q->a, op);
        fprintf(f, "    leaq .Lfmt(%%rip), %%rdi\n");
        fprintf(f, "    movl %s, %%esi\n", op);
        fprintf(f, "    movl $0, %%eax\n");
        fprintf(f, "    call printf@PLT\n");
        break;

    default:                                /* no es mío: lo ve Oscar */
        break;
    }
}
