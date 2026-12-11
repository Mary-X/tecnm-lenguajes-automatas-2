/* compilador.c - punto de entrada del compilador.
 *
 * Hecho (Hito 1): --tokens, --ast y --check (S01, E01, E02, E04).
 * Hecho (Hito 2): --run interpretando el AST (interprete.c).
 * Hecho (Hito 3): --tac genera el TAC (tac_gen.c, tac_expr.c), lo optimiza
 *                 (plegado.c, muerto.c) y lo imprime (tac.c).
 * Hecho (Hito 4): --asm escribe el ensamblador x86-64 (AT&T) y --run ya no
 *                 interpreta: genera el binario ELF con gcc y lo ejecuta
 *                 (enlace.c). interprete.c se queda como lo del Hito 2.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "compilador.h"
#include "lexer.h"
#include "parser.h"
#include "semantica.h"
#include "tac.h"
#include "codegen.h"

/* Lee el archivo completo en memoria. Devuelve NULL si no se pudo abrir. */
static char *leer_archivo(const char *ruta) {
    FILE *f = fopen(ruta, "rb");
    if (f == NULL) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long tam = ftell(f);
    if (tam < 0) { fclose(f); return NULL; }
    rewind(f);

    char *buf = malloc((size_t)tam + 1);
    if (buf == NULL) { fclose(f); return NULL; }
    size_t leidos = fread(buf, 1, (size_t)tam, f);
    buf[leidos] = '\0';
    fclose(f);
    return buf;
}

/* AST -> TAC optimizado. Lo usan --tac, --asm y --run. NULL si no se pudo. */
static Tac *tac_optimizado(const ASTNode *raiz) {
    Tac *t = tac_nuevo();
    if (t == NULL || !generar_tac(t, raiz)) {
        tac_liberar(t);
        return NULL;
    }
    /* punto fijo: se repite mientras alguno de los dos pases cambie algo */
    while (plegar_constantes(t) + eliminar_codigo_muerto(t) > 0) { }
    return t;
}

int compilar(const char *ruta, const char *modo) {
    char *codigo = leer_archivo(ruta);
    if (codigo == NULL) {
        fprintf(stderr, "%s: no se pudo abrir el archivo\n", ruta);
        return 2;
    }

    size_t num_tokens = 0;
    int errores_lexicos = 0;
    bool solo_tokens = (strcmp(modo, "--tokens") == 0);
    Token *tokens = lexer_scan_all(ruta, codigo, &num_tokens, solo_tokens, &errores_lexicos);

    int resultado;
    if (solo_tokens) {
        resultado = (errores_lexicos > 0) ? 1 : 0;
    } else {
        int errores_sintaxis = 0;
        ASTNode *raiz = parse_program(ruta, tokens, num_tokens, &errores_sintaxis);

        if (strcmp(modo, "--ast") == 0) {
            /* --ast no revisa la semantica: tests/hito1/02 asigna a una
             * variable sin declarar y aun asi espera el arbol. */
            if (errores_sintaxis > 0) {
                resultado = 1;
            } else {
                ast_print(raiz);
                resultado = 0;
            }
        } else if (strcmp(modo, "--check") == 0) {
            int total = sema_check_program(ruta, raiz, errores_sintaxis);
            resultado = (total > 0) ? 1 : 0;
        } else if (strcmp(modo, "--tac") == 0 || strcmp(modo, "--asm") == 0
                   || strcmp(modo, "--run") == 0) {
            /* Los tres hacen primero la misma revision de --check: si hay
             * errores se imprimen y no se genera nada. Si no:
             * AST -> TAC -> plegar <-> codigo muerto -> y luego
             *   --tac: imprime el TAC
             *   --asm: imprime el ensamblador
             *   --run: ensamblador -> gcc -> binario ELF -> ejecutar */
            int total = sema_check_program(ruta, raiz, errores_sintaxis);
            if (total > 0) {
                resultado = 1;
            } else {
                Tac *t = tac_optimizado(raiz);
                if (t == NULL) {
                    fprintf(stderr, "%s: no se pudo generar el TAC\n", ruta);
                    resultado = 1;
                } else if (strcmp(modo, "--tac") == 0) {
                    tac_imprimir(t, stdout);
                    resultado = 0;
                } else if (strcmp(modo, "--asm") == 0) {
                    resultado = generar_asm(t, stdout) ? 0 : 1;
                } else {
                    resultado = ejecutar_binario(t);
                }
                tac_liberar(t);
            }
        } else {
            fprintf(stderr, "%s: modo %s todavia sin implementar\n", ruta, modo);
            resultado = 1;
        }
        ast_free(raiz);
    }

    lexer_free_tokens(tokens, num_tokens);
    free(codigo);
    return resultado;
}
