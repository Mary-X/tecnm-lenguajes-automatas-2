/* tac_gen.c - TAC de las sentencias (--tac).
 * Responsable: Jordi.
 *
 * Recorre el AST del programa y agrega los cuadruplos de cada sentencia,
 * como los laboratorios 23 a 25. Las expresiones las traduce tac_expr
 * (Oscar); aqui solo se decide el orden, las etiquetas y los nombres.
 *
 *   int x;          -> nada (solo se registra el nombre)
 *   int x = e;      -> igual que x = e;
 *   x = e;          -> <TAC de e>, x = lugar
 *   print(e);       -> <TAC de e>, print lugar
 *   { ... }         -> abre un ambito de nombres y lo cierra al salir
 *   if (c) A        -> <c>, ifFalso c goto L1, A, L1:
 *   if (c) A else B -> <c>, ifFalso c goto L1, A, goto L2, L1:, B, L2:
 *   while (c) A     -> L1:, <c>, ifFalso c goto L2, A, goto L1, L2:
 *
 * Shadowing: se reutiliza el entorno de José (entorno.c), pero en lugar
 * del valor de la variable se guarda su sufijo. Si al declarar el nombre
 * ya es visible, la nueva recibe el sufijo siguiente (x.1, x.2...); si no,
 * sufijo 0 (el nombre tal cual). El punto no puede aparecer en un nombre
 * de Lenguajito, asi que x.1 no choca con ninguna variable del usuario.
 */
#include "tac.h"

#include <stdio.h>
#include <string.h>

void tac_nombre_var(const Entorno *nombres, const char *nombre, char dst[TAC_TEXTO]) {
    if (dst == NULL) return;
    dst[0] = '\0';
    if (nombre == NULL) return;

    int sufijo = 0;
    if (nombres == NULL || !entorno_leer(nombres, nombre, &sufijo) || sufijo <= 0) {
        snprintf(dst, TAC_TEXTO, "%s", nombre);           /* x   */
    } else {
        snprintf(dst, TAC_TEXTO, "%s.%d", nombre, sufijo); /* x.1 */
    }
}

/* Agrega un cuadruplo sin operandos de expresion (goto, etiqueta). */
static int agregar_salto(Tac *t, TacTipo tipo, const char *etiqueta) {
    Cuadruplo q = {0};
    q.tipo = tipo;
    snprintf(q.res, TAC_TEXTO, "%s", etiqueta);
    return tac_agregar(t, q);
}

/* res = a  (copia) */
static int agregar_copia(Tac *t, const char *res, const char *a) {
    Cuadruplo q = {0};
    q.tipo = TAC_COPIA;
    snprintf(q.res, TAC_TEXTO, "%s", res);
    snprintf(q.a, TAC_TEXTO, "%s", a);
    return tac_agregar(t, q);
}

/* Registra la declaracion de 'nombre' en el ambito actual con su sufijo. */
static void declarar_nombre(Entorno *nombres, const char *nombre) {
    int visible = 0;
    int sufijo = 0;
    if (entorno_leer(nombres, nombre, &visible)) {
        sufijo = visible + 1;   /* tapa a una x de afuera: x.1, x.2... */
    }
    entorno_declarar(nombres, nombre, sufijo);
}

static int gen_sentencia(Tac *t, const ASTNode *s, Entorno *nombres);

static int gen_lista(Tac *t, const ASTNode *primera, Entorno *nombres) {
    for (const ASTNode *s = primera; s != NULL; s = s->next) {
        if (!gen_sentencia(t, s, nombres)) return 0;
    }
    return 1;
}

static int gen_sentencia(Tac *t, const ASTNode *s, Entorno *nombres) {
    char lugar[TAC_TEXTO];
    char nombre[TAC_TEXTO];

    switch (s->type) {
    case AST_DECLARAR:
        if (s->text == NULL) return 0;
        if (s->left == NULL) {          /* int x;  -> no genera nada */
            declarar_nombre(nombres, s->text);
            return 1;
        }
        /* La expresion se traduce ANTES de declarar: en { int x = x + 1; }
         * la x de la derecha todavia es la de afuera. */
        if (!tac_expr(t, s->left, nombres, lugar)) return 0;
        declarar_nombre(nombres, s->text);
        tac_nombre_var(nombres, s->text, nombre);
        return agregar_copia(t, nombre, lugar);

    case AST_ASIGNAR:
        if (s->text == NULL) return 0;
        if (!tac_expr(t, s->left, nombres, lugar)) return 0;
        tac_nombre_var(nombres, s->text, nombre);
        return agregar_copia(t, nombre, lugar);   /* siempre pasa por el lugar */

    case AST_IMPRIMIR: {
        if (!tac_expr(t, s->left, nombres, lugar)) return 0;
        Cuadruplo q = {0};
        q.tipo = TAC_PRINT;
        snprintf(q.a, TAC_TEXTO, "%s", lugar);
        return tac_agregar(t, q);
    }

    case AST_BLOQUE: {
        entorno_abrir_ambito(nombres);
        int ok = gen_lista(t, s->extra, nombres);
        entorno_cerrar_ambito(nombres);   /* se cierra aunque haya fallado */
        return ok;
    }

    case AST_SI: {
        char l_sino[TAC_TEXTO], l_fin[TAC_TEXTO];
        if (!tac_expr(t, s->left, nombres, lugar)) return 0;

        /* Las etiquetas se piden antes de generar los cuerpos: primero la
         * del else y luego la del final, como acordamos en el plan. */
        tac_etiqueta(t, l_sino);
        if (s->extra != NULL) tac_etiqueta(t, l_fin);

        Cuadruplo q = {0};
        q.tipo = TAC_IFFALSO;
        snprintf(q.a, TAC_TEXTO, "%s", lugar);
        snprintf(q.res, TAC_TEXTO, "%s", l_sino);
        if (!tac_agregar(t, q)) return 0;

        if (!gen_sentencia(t, s->right, nombres)) return 0;   /* entonces */

        if (s->extra == NULL) {                                /* if sin else */
            return agregar_salto(t, TAC_ETIQUETA, l_sino);
        }
        if (!agregar_salto(t, TAC_GOTO, l_fin)) return 0;
        if (!agregar_salto(t, TAC_ETIQUETA, l_sino)) return 0;
        if (!gen_sentencia(t, s->extra, nombres)) return 0;   /* si_no */
        return agregar_salto(t, TAC_ETIQUETA, l_fin);
    }

    case AST_MIENTRAS: {
        char l_inicio[TAC_TEXTO], l_salida[TAC_TEXTO];
        tac_etiqueta(t, l_inicio);    /* primero la del inicio */
        tac_etiqueta(t, l_salida);    /* luego la de salida    */

        if (!agregar_salto(t, TAC_ETIQUETA, l_inicio)) return 0;
        /* la condicion va DESPUES de la etiqueta: se vuelve a evaluar en cada vuelta */
        if (!tac_expr(t, s->left, nombres, lugar)) return 0;

        Cuadruplo q = {0};
        q.tipo = TAC_IFFALSO;
        snprintf(q.a, TAC_TEXTO, "%s", lugar);
        snprintf(q.res, TAC_TEXTO, "%s", l_salida);
        if (!tac_agregar(t, q)) return 0;

        if (!gen_sentencia(t, s->right, nombres)) return 0;   /* cuerpo */
        if (!agregar_salto(t, TAC_GOTO, l_inicio)) return 0;
        return agregar_salto(t, TAC_ETIQUETA, l_salida);
    }

    default:
        return 0;   /* una expresion suelta no es sentencia en Lenguajito */
    }
}

int generar_tac(Tac *t, const ASTNode *programa) {
    if (t == NULL || programa == NULL || programa->type != AST_PROGRAMA) return 0;

    /* El entorno aqui no guarda valores sino el sufijo de cada nombre. */
    Entorno *nombres = entorno_nuevo();
    if (nombres == NULL) return 0;

    int ok = gen_lista(t, programa->extra, nombres);   /* ambito global */
    entorno_liberar(nombres);
    return ok;
}
