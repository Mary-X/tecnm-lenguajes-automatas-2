/* tac_expr.c - TAC de las expresiones (--tac).
 * Responsable: Oscar.
 *
 * Es el generador en postorden del laboratorio 22: primero los hijos y
 * luego el nodo, porque para escribir "x = a op b" ya hay que saber donde
 * quedaron a y b. Cada nodo deja su "lugar":
 *   numero    -> el mismo numero, sin instruccion
 *   variable  -> su nombre (x, o x.1 con shadowing), sin instruccion
 *   neg       -> _tN = -a
 *   binaria   -> _tN = a op b
 * Aqui no se pliega nada, ni siquiera -5: el plegado es un pase aparte
 * (plegado.c). Asi la numeracion de temporales sale igual para todos.
 */
#include "tac.h"

#include <string.h>

/* Los 10 operadores de docs/gramatica.md, seccion 8. */
static int operador_valido(const char *op) {
    static const char *const OPS[] = {"+", "-", "*", "/", "<", "<=", ">", ">=", "==", "!="};
    if (op == NULL) return 0;
    for (size_t i = 0; i < sizeof OPS / sizeof OPS[0]; i++) {
        if (strcmp(op, OPS[i]) == 0) return 1;
    }
    return 0;
}

int tac_expr(Tac *t, const ASTNode *e, const Entorno *nombres, char lugar[TAC_TEXTO]) {
    if (t == NULL || e == NULL || lugar == NULL) return 0;
    lugar[0] = '\0';

    switch (e->type) {
    case AST_NUM:
        snprintf(lugar, TAC_TEXTO, "%d", e->num_val);
        return 1;

    case AST_VAR:
        if (e->text == NULL) return 0;
        tac_nombre_var(nombres, e->text, lugar);
        return 1;

    case AST_NEG: {
        Cuadruplo q = {0};
        q.tipo = TAC_NEG;
        if (!tac_expr(t, e->left, nombres, q.a)) return 0;
        tac_temporal(t, q.res);             /* despues del hijo: postorden */
        if (!tac_agregar(t, q)) return 0;
        strcpy(lugar, q.res);
        return 1;
    }

    case AST_BINARIA: {
        if (!operador_valido(e->text)) return 0;
        Cuadruplo q = {0};
        q.tipo = TAC_BINARIA;
        strcpy(q.op, e->text);              /* cabe: a lo mas 2 letras */
        if (!tac_expr(t, e->left, nombres, q.a)) return 0;
        if (!tac_expr(t, e->right, nombres, q.b)) return 0;
        tac_temporal(t, q.res);
        if (!tac_agregar(t, q)) return 0;
        strcpy(lugar, q.res);
        return 1;
    }

    default:
        return 0;                           /* una sentencia no es expresion */
    }
}
