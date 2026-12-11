# Guion de la demo final (Hito 4): Lenguajito

Duración: **5 minutos**. La guía pide tres programas: **uno anidado, uno con errores y uno con la optimización visible**. Al final se muestra que el binario es un ELF de verdad y que `make test` pasa.

**Antes de empezar** (en Colab o Codespaces, que son Linux):

```bash
cd proyecto_integrador
make
```

En Colab cada comando lleva `!` adelante (por ejemplo `!./lenguajito ...`) y antes se hace `%cd proyecto_integrador`.

Cada quien explica su parte, así nadie habla de lo que no hizo. En la demo cualquiera puede ser cuestionado sobre cualquier archivo, así que todos repasamos la tabla de la sección 3 del Plan del Hito 4.

| Tiempo | Parte | Quién habla |
|---|---|---|
| 0:00 – 0:30 | Apertura | María |
| 0:30 – 2:00 | 1. Programa anidado | José Manuel y Héctor |
| 2:00 – 3:00 | 2. Programas con errores | Oscar |
| 3:00 – 4:00 | 3. Optimización visible | Oscar y María |
| 4:00 – 4:40 | 4. Es un ELF de verdad | Jordi |
| 4:40 – 5:00 | Cierre: `make test` | Jordi |

---

## 0. Apertura (30 s) · María

"Lenguajito ya es un compilador completo. `--asm` y `--run` hacen primero la revisión de `--check`; si hay errores, salen con 1 sin generar nada. Si no, siguen esta línea:"

```text
AST -> TAC -> plegar <-> código muerto -> ensamblador x86-64 -> gcc -> binario ELF -> ejecutar
```

"Desde el Hito 4, `--run` ya no interpreta: ejecuta el binario que genera nuestro compilador."

---

## 1. Programa anidado (1 min 30 s) · José Manuel y Héctor

Programa (`tests/validos/08_anidado.lj`):

```c
int i = 1;
while (i <= 3) {
    int j = 1;
    while (j <= i) {
        print(i * j);
        j = j + 1;
    }
    i = i + 1;
}
```

**Ejecutarlo con el binario:**

```bash
./lenguajito tests/validos/08_anidado.lj --run
```

Salida (6 números, igual que `08_anidado.out`):

```text
1
2
4
3
6
9
```

**Ver el ensamblador de los dos while:**

```bash
./lenguajito tests/validos/08_anidado.lj --asm
```

Lo que hay que señalar en la salida:

```text
    subq $64, %rsp      <- 7 ranuras (i, j y 5 temporales) x 8 = 56, redondeado a 64
.L1:                    <- inicio del while de afuera
    ...
    je .L2              <- si i <= 3 es falso, sale del de afuera
.L3:                    <- inicio del while de adentro
    ...
    je .L4              <- si j <= i es falso, sale del de adentro
    ...
    jmp .L3             <- regresa al de adentro
.L4:
    ...
    jmp .L1             <- regresa al de afuera
.L2:
```

Qué decir:
- **José Manuel (marco):** "Cada variable y cada temporal del TAC tiene su ranura de 8 bytes en la pila: la primera es `-8(%rbp)`, la segunda `-16(%rbp)`... Aquí son 7 ranuras, 56 bytes, y el `subq` se redondea a **64** para que la pila quede alineada a 16 antes de llamar a `printf`."
- **Héctor (control):** "Las etiquetas `L1` a `L4` del TAC salen con punto (`.L1`) porque en ensamblador una etiqueta que empieza con `.L` es local. `ifFalso` se vuelve `cmpl $0` + `je`, y `goto` se vuelve `jmp`. El `print` llama a `printf` con el formato `%d\n` en `%rdi` y el valor en `%esi`."

---

## 2. Programas con errores (1 min) · Oscar

**a) Error al compilar** (`tests/invalidos/02_redeclaracion.lj`):

```c
int x = 1;
int x = 2;
```

```bash
./lenguajito tests/invalidos/02_redeclaracion.lj --run
```

```text
tests/invalidos/02_redeclaracion.lj:2:1: error E02: redeclaración en el mismo ámbito de 'x'
```

Sale con **1** y **no se genera ningún binario**: `--run` hace primero la revisión de `--check`.

**b) Error al ejecutar** (`tests/propias/run6.lj`): el divisor es una variable, así que `--check` no lo puede ver.

```c
int a = 10;
int b = 0;
print(a);
print(a / b);
print(5);
```

```bash
./lenguajito tests/propias/run6.lj --run; echo "codigo de salida: $?"
```

```text
10
error en ejecucion: division entre cero
codigo de salida: 1
```

(El `10` y el mensaje pueden salir en otro orden, porque el error va por `stderr` y el `print` por `stdout`.)

Qué decir:
- "En ensamblador, la división revisa el divisor **antes** de `idivl`: si vale 0 salta a la rutina `.Ldiv_cero`, que escribe el error y sale con 1. Por eso el `print(5)` nunca se ejecuta."
- "El otro caso que truena en el procesador es `-2147483648 / -1`; lo resolvemos con `negl` y da `-2147483648`, igual que el plegado (prueba `run7`)."
- "El mensaje ya no dice línea y columna: el binario ya no conoce el código fuente."

---

## 3. Optimización visible (1 min) · Oscar y María

Programa (`tests/tac/01_folding.lj`):

```c
print(2 * 3 + 4);
```

**El TAC ya optimizado:**

```bash
./lenguajito tests/tac/01_folding.lj --tac
```

```text
print 10
```

**El ensamblador:**

```bash
./lenguajito tests/tac/01_folding.lj --asm
```

La parte de `main`:

```text
main:
    pushq %rbp
    movq %rsp, %rbp
    leaq .Lfmt(%rip), %rdi
    movl $10, %esi
    movl $0, %eax
    call printf@PLT
    movl $0, %eax
    leave
    ret
```

Qué decir:
- **Oscar:** "Al generar el TAC salen `_t0 = 2 * 3`, `_t1 = _t0 + 4` y `print _t1`. El plegado calcula `_t0 = 6`, lo propaga y `_t1 = 10`; el print queda `print 10`."
- **María:** "Luego el código muerto quita `_t0` y `_t1`, porque ya nadie los lee. Por eso en el ensamblador **no hay ninguna suma ni multiplicación**: solo `movl $10, %esi` antes del `printf`. Y como no quedan variables, no hay `subq`."

---

## 4. Es un ELF de verdad (40 s) · Jordi

```bash
./lenguajito tests/validos/08_anidado.lj --asm > x.s
gcc x.s -o x
file x
./x; echo "codigo de salida: $?"
```

```text
x: ELF 64-bit LSB pie executable, x86-64, version 1 (SYSV), dynamically linked, ...
1
2
4
3
6
9
codigo de salida: 0
```

(También sirve `readelf -h x`: dice `Class: ELF64` y `Machine: Advanced Micro Devices X86-64`.)

Qué decir:
- "Esto es lo mismo que hace `--run` por dentro (`enlace.c`): escribe el ensamblador en un temporal con `mkstemp`, llama a `gcc -x assembler`, ejecuta el binario, lee el código de salida con `WEXITSTATUS` y borra los dos archivos. No deja nada en `/tmp`."
- "Por eso todo se prueba en Linux: en Windows, `gcc` usa otra convención de llamadas y no genera un ELF."

---

## 5. Cierre (20 s) · Jordi

```bash
make test
```

```text
todos: 20/20 pruebas superadas
```

"Pasan las 20 pruebas del curso: las 4 del Hito 1 con `--ast`, los 9 programas válidos con `--run` (ya con el binario), los 5 inválidos con `--check`, la de plegado con `--tac` y la de `--asm`. El proyecto se cierra con el tag `v1.0-hito4`."

---

## Repaso para todos

En la demo cualquiera puede ser cuestionado sobre cualquier parte. Preguntas probables:

| Pregunta | Respuesta corta |
|---|---|
| ¿Por qué `movl` y no `movq`? | Un `int` de Lenguajito es de 32 bits; así `2147483647 + 1` da la vuelta a `-2147483648`, igual que el plegado. |
| ¿Para qué sirve `movzbl` después de `setl`? | `setl` solo prende `%al`; `movzbl` limpia el resto de `%eax` para que quede exactamente 1 o 0. |
| ¿Por qué el `subq` es múltiplo de 16? | La pila tiene que estar alineada a 16 antes de `call printf`. |
| ¿Por qué `movl $0, %eax` antes de `printf`? | Le dice a `printf` que no hay argumentos en registros `xmm`. |
| ¿Qué hace `cltd`? | Extiende el signo de `%eax` a `%edx` antes de `idivl`. |
| ¿Dónde vive cada variable? | En su ranura: la k-ésima en `-8*(k+1)(%rbp)`. |
| ¿Por qué `--run` ya no usa `interprete.c`? | La guía pide ejecutar el binario generado; el intérprete se queda como lo del Hito 2. |
