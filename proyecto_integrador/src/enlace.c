#define _POSIX_C_SOURCE 200809L   /* mkstemp, fdopen y WEXITSTATUS son de POSIX */
/* enlace.c - Hito 4 (Jordi): --run ejecuta el binario de verdad.
 *
 * TAC -> generar_asm escribe el .s en un temporal -> gcc lo ensambla y
 * enlaza -> se ejecuta el ELF -> se borran los dos archivos y se regresa
 * el codigo del programa (0 bien, 1 division entre cero).
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#include "codegen.h"

int ejecutar_binario(const Tac *t) {
    /* mkstemp cambia las X por letras al azar y crea el archivo sin chocar
     * con otro que ya exista. */
    char ruta_s[] = "/tmp/lenguajito_XXXXXX";
    char ruta_bin[sizeof ruta_s + 4];

    int fd = mkstemp(ruta_s);
    if (fd < 0) {
        perror("error: no se pudo crear el archivo temporal");
        return 1;
    }
    snprintf(ruta_bin, sizeof ruta_bin, "%s.bin", ruta_s);

    FILE *f = fdopen(fd, "w");
    if (f == NULL) {
        perror("error: no se pudo abrir el archivo temporal");
        close(fd);
        remove(ruta_s);
        return 1;
    }

    int ok = generar_asm(t, f);
    if (fclose(f) != 0) ok = 0;

    int resultado = 1;
    if (!ok) {
        fprintf(stderr, "error: no se pudo generar el ensamblador\n");
    } else {
        /* El temporal no termina en .s, por eso se le dice a gcc que es
         * ensamblador con -x assembler. */
        char cmd[128];
        snprintf(cmd, sizeof cmd, "gcc -x assembler %s -o %s", ruta_s, ruta_bin);
        int estado = system(cmd);
        if (estado == -1 || !WIFEXITED(estado) || WEXITSTATUS(estado) != 0) {
            fprintf(stderr, "error: gcc no pudo ensamblar ni enlazar el programa\n");
        } else {
            /* Lo que el compilador tenga en su buffer tiene que salir antes
             * que lo que imprima el programa. */
            fflush(stdout);
            estado = system(ruta_bin);
            /* system() regresa el estado del proceso, no el codigo directo. */
            if (estado != -1 && WIFEXITED(estado) && WEXITSTATUS(estado) == 0) {
                resultado = 0;
            }
        }
    }

    /* Se borran aunque algo haya fallado: no deben quedar en /tmp. */
    remove(ruta_s);
    remove(ruta_bin);
    return resultado;
}
