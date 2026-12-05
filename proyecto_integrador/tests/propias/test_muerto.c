/* Pruebas propias de Hector: codigo muerto. Compilar con tac.c y muerto.c */
#include <stdio.h>
#include <string.h>
#include "tac.h"

static int fallas = 0;

static void cop(Tac *t, const char *r, const char *a) {
    Cuadruplo q = {0}; q.tipo = TAC_COPIA;
    strcpy(q.res, r); strcpy(q.a, a); tac_agregar(t, q);
}
static void bin(Tac *t, const char *r, const char *a, const char *op, const char *b) {
    Cuadruplo q = {0}; q.tipo = TAC_BINARIA;
    strcpy(q.res, r); strcpy(q.a, a); strcpy(q.op, op); strcpy(q.b, b); tac_agregar(t, q);
}
static void neg(Tac *t, const char *r, const char *a) {
    Cuadruplo q = {0}; q.tipo = TAC_NEG;
    strcpy(q.res, r); strcpy(q.a, a); tac_agregar(t, q);
}
static void print_(Tac *t, const char *a) {
    Cuadruplo q = {0}; q.tipo = TAC_PRINT; strcpy(q.a, a); tac_agregar(t, q);
}
static void ifno(Tac *t, const char *a, const char *l) {
    Cuadruplo q = {0}; q.tipo = TAC_IFFALSO;
    strcpy(q.a, a); strcpy(q.res, l); tac_agregar(t, q);
}
static void gotoL(Tac *t, const char *l) {
    Cuadruplo q = {0}; q.tipo = TAC_GOTO; strcpy(q.res, l); tac_agregar(t, q);
}
static void etiq(Tac *t, const char *l) {
    Cuadruplo q = {0}; q.tipo = TAC_ETIQUETA; strcpy(q.res, l); tac_agregar(t, q);
}

/* Compara la salida de tac_imprimir con lo esperado (lineas separadas por \n). */
static int quitados;  /* lo que devolvio eliminar_codigo_muerto en la ultima verificacion */

static void verificar(const char *nombre, Tac *t, const char *esperado) {
    char buf[4096] = {0};
    quitados = eliminar_codigo_muerto(t);
    FILE *f = tmpfile();
    tac_imprimir(t, f);
    rewind(f);
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    buf[n] = '\0';
    fclose(f);
    if (strcmp(buf, esperado) == 0) {
        printf("ok    %s\n", nombre);
    } else {
        printf("FALLA %s\n--- esperado:\n%s--- obtenido:\n%s", nombre, esperado, buf);
        fallas++;
    }
}

int main(void) {
    /* 1. Ejemplo del documento: print(2 * 3 + 4) ya plegado */
    {
        Tac *t = tac_nuevo();
        cop(t, "_t0", "6"); cop(t, "_t1", "10"); print_(t, "10");
        verificar("print(2*3+4) plegado -> print 10", t, "print 10\n");
        if (quitados != 2) { printf("FALLA cuenta: %d != 2\n", quitados); fallas++; }
        tac_liberar(t);
    }
    /* 2. Cadena de temporales muertos: _t0 solo lo lee _t1, que nadie lee */
    {
        Tac *t = tac_nuevo();
        bin(t, "_t0", "x", "+", "1");
        bin(t, "_t1", "_t0", "*", "2");
        cop(t, "y", "5");
        verificar("cadena de temporales muertos", t, "y = 5\n");
        tac_liberar(t);
    }
    /* 3. Temporal usado por print no se quita */
    {
        Tac *t = tac_nuevo();
        bin(t, "_t0", "x", "+", "1");
        print_(t, "_t0");
        verificar("temporal usado por print se conserva", t,
                  "_t0 = x + 1\nprint _t0\n");
        tac_liberar(t);
    }
    /* 4. Trampa del texto: ifFalso antes de un goto NO hace inalcanzable nada */
    {
        Tac *t = tac_nuevo();
        bin(t, "_t0", "x", "<", "3");
        ifno(t, "_t0", "L1");
        print_(t, "1");
        gotoL(t, "L2");
        etiq(t, "L1");
        print_(t, "0");
        etiq(t, "L2");
        verificar("ifFalso no se toma por goto", t,
                  "_t0 = x < 3\nifFalso _t0 goto L1\nprint 1\ngoto L2\nL1:\nprint 0\nL2:\n");
        tac_liberar(t);
    }
    /* 5. Inalcanzable despues de goto hasta la siguiente etiqueta */
    {
        Tac *t = tac_nuevo();
        gotoL(t, "L1");
        print_(t, "1");
        bin(t, "_t0", "2", "+", "2");
        ifno(t, "_t0", "L2");
        etiq(t, "L1");
        print_(t, "2");
        verificar("codigo despues de goto se quita", t,
                  "goto L1\nL1:\nprint 2\n");
        tac_liberar(t);
    }
    /* 6. Nunca se quitan print, asignaciones a variables, etiquetas ni saltos */
    {
        Tac *t = tac_nuevo();
        cop(t, "x", "1");
        neg(t, "y", "x");
        etiq(t, "L1");
        gotoL(t, "L1");
        verificar("variables, etiquetas y saltos sin lectores se conservan", t,
                  "x = 1\ny = -x\nL1:\ngoto L1\n");
        tac_liberar(t);
    }
    /* 7. Programa sin nada muerto: no cambia nada y cuenta 0 */
    {
        Tac *t = tac_nuevo();
        cop(t, "x", "5");
        print_(t, "x");
        verificar("sin codigo muerto no cambia", t, "x = 5\nprint x\n");
        if (quitados != 0) { printf("FALLA cuenta: %d != 0\n", quitados); fallas++; }
        tac_liberar(t);
    }
    printf(fallas ? "\n%d FALLA(S)\n" : "\nTodas las pruebas pasaron\n", fallas);
    return fallas ? 1 : 0;
}
