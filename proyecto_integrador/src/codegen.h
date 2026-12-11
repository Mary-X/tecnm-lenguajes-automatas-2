/* codegen.h - contrato del Hito 4: del TAC a ensamblador x86-64 (AT&T, Linux).
 * Lo sube Oscar el primer dia para que cada quien programe su archivo.
 *
 * Cada variable y cada temporal del TAC tiene su ranura de 8 bytes en la pila:
 * la ranura k (desde 0) es -8*(k+1)(%rbp). Los numeros van como inmediatos ($5).
 * %eax y %ecx son de trabajo. Se usan instrucciones de 32 bits (movl, addl,
 * imull, negl) para que las cuentas den la vuelta igual que --run y el plegado.
 *
 * Linea de --asm y --run (compilador.c):
 *   AST -> TAC -> plegar <-> codigo muerto -> generar_asm -> (--run) gcc -> ejecutar
 */
#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>
#include "tac.h"

typedef struct {
    char (*nombre)[TAC_TEXTO];   /* nombre[k] vive en -8*(k+1)(%rbp) */
    int n, cap;
} Ranuras;

/* José Manuel - asm_marco.c */
int  ranuras_juntar(Ranuras *r, const Tac *t);      /* 1 bien, 0 sin memoria */
void ranuras_liberar(Ranuras *r);
void asm_operando(const Ranuras *r, const char *x, char dst[TAC_TEXTO]);
                                                    /* "5" -> "$5", "x" -> "-8(%rbp)" */
int  generar_asm(const Tac *t, FILE *f);            /* el archivo completo; 1 bien */

/* Oscar - asm_expr.c: TAC_COPIA, TAC_NEG y TAC_BINARIA.
 * internas es el contador de las etiquetas .LdivN y .LfinN de la division:
 * generar_asm lo declara en 0 y se lo pasa. Si el divisor vale 0 salta a
 * .Ldiv_cero, que la escribe generar_asm. */
void asm_calculo(FILE *f, const Cuadruplo *q, const Ranuras *r, int *internas);

/* Héctor - asm_control.c: TAC_GOTO, TAC_IFFALSO, TAC_ETIQUETA y TAC_PRINT */
void asm_control(FILE *f, const Cuadruplo *q, const Ranuras *r);

/* Jordi - enlace.c */
int  ejecutar_binario(const Tac *t);                /* --run: 0 bien, 1 error */

#endif /* CODEGEN_H */
