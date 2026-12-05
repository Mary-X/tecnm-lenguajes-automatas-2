/* tac.h - contrato del Hito 3: codigo de tres direcciones (--tac).
 * Lo sube Oscar el primer dia para que cada quien programe su archivo.
 *
 * Formato (docs/gramatica.md, seccion 8), una instruccion por linea:
 *   x = a op b     TAC_BINARIA   op: + - * / < <= > >= == !=
 *   x = a          TAC_COPIA
 *   x = -a         TAC_NEG
 *   goto L1        TAC_GOTO      la etiqueta va en res
 *   ifFalso a goto L1  TAC_IFFALSO  la etiqueta va en res
 *   L1:            TAC_ETIQUETA  la etiqueta va en res
 *   print a        TAC_PRINT
 *
 * Los operandos (a, b) son texto: un numero ("5", "-3"), una variable
 * ("x", "x.1" si tiene shadowing) o un temporal ("_t0").
 * Temporales desde _t0 y etiquetas desde L1; ninguno se repite.
 *
 * Linea de ensamblaje de --tac (compilador.c):
 *   generar_tac -> repetir { plegar_constantes + eliminar_codigo_muerto }
 *   mientras alguno cambie algo -> tac_imprimir
 */
#ifndef TAC_H
#define TAC_H

#include <stdio.h>

#include "ast.h"
#include "entorno.h"

#define TAC_TEXTO 64

typedef enum {
    TAC_BINARIA,   /* res = a op b         */
    TAC_COPIA,     /* res = a              */
    TAC_NEG,       /* res = -a             */
    TAC_GOTO,      /* goto res             */
    TAC_IFFALSO,   /* ifFalso a goto res   */
    TAC_ETIQUETA,  /* res:                 */
    TAC_PRINT      /* print a              */
} TacTipo;

typedef struct {
    TacTipo tipo;
    char res[TAC_TEXTO];   /* destino o etiqueta; vacio en print */
    char a[TAC_TEXTO];     /* primer operando; vacio en goto y etiqueta */
    char op[3];            /* solo en TAC_BINARIA */
    char b[TAC_TEXTO];     /* segundo operando; solo en TAC_BINARIA */
} Cuadruplo;

typedef struct {
    Cuadruplo *v;
    int n, cap;
    int temporales;        /* siguiente _tN, empieza en 0 */
    int etiquetas;         /* siguiente LN, empieza en 1  */
} Tac;

/* José - tac.c */
Tac  *tac_nuevo(void);                              /* NULL si no hay memoria */
void  tac_liberar(Tac *t);                          /* acepta NULL */
int   tac_agregar(Tac *t, Cuadruplo q);             /* 1 si pudo, 0 sin memoria */
void  tac_temporal(Tac *t, char dst[TAC_TEXTO]);    /* "_t0", "_t1"... */
void  tac_etiqueta(Tac *t, char dst[TAC_TEXTO]);    /* "L1", "L2"... */
void  tac_quitar(Tac *t, int i);                    /* borra v[i] y recorre los demas */
void  tac_imprimir(const Tac *t, FILE *f);          /* formato de arriba */
int   tac_es_temporal(const char *s);               /* 1 si empieza con "_t" */
int   tac_es_literal(const char *s, int *valor);    /* 1 si s es un entero completo, con '-'
                                                       opcional, que cabe en int; deja el valor
                                                       en *valor */

/* Oscar - tac_expr.c y plegado.c */
/* Agrega el TAC de la expresion e (en postorden) y deja en 'lugar' donde
 * quedo el resultado: un numero, una variable o un temporal. Las variables
 * se nombran con tac_nombre_var. Devuelve 1 si pudo y 0 si no. */
int   tac_expr(Tac *t, const ASTNode *e, const Entorno *nombres, char lugar[TAC_TEXTO]);
/* Pliega las operaciones entre numeros y propaga los temporales que quedan
 * como copia de un numero. Devuelve cuantos cambios hizo (0 = nada que hacer). */
int   plegar_constantes(Tac *t);

/* Jordi - tac_gen.c */
int   generar_tac(Tac *t, const ASTNode *programa); /* 1 bien, 0 error */
void  tac_nombre_var(const Entorno *nombres, const char *nombre, char dst[TAC_TEXTO]); /* x o x.1 */

/* Héctor - muerto.c */
int   eliminar_codigo_muerto(Tac *t);               /* cuantas quito */

#endif /* TAC_H */
