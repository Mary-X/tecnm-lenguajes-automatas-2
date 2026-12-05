# Guion de la demo: --tac con dos programas

## 0. Apertura (15 s)
"--tac hace primero la revisión de --check. Si hay errores sale con 1. Si no, genera el TAC, pliega constantes, quita código muerto e imprime."

## 1. Programa 1: while (tests/propias/04_while.lj)
Comando (desde `proyecto_integrador/`): `./lenguajito tests/propias/04_while.lj --tac`

Salida:
```
i = 0
L1:
_t0 = i < 3
ifFalso _t0 goto L2
print i
_t1 = i + 1
i = _t1
goto L1
L2:
```
Qué decir:
- L1 es el inicio del ciclo y L2 la salida: en un while se pide primero la del inicio.
- `_t0` guarda la comparación y `ifFalso` salta a L2 cuando vale 0.
- `i = i + 1` pasa por un temporal (`_t1`) y luego se copia a `i`.
- El `goto L1` al final regresa a evaluar la condición.
- Aquí el plegado no cambia nada porque `i` es variable y cambia dentro del ciclo.

## 2. Programa 2: plegado y código muerto (tests/tac/01_folding.lj)
Comando: `./lenguajito tests/tac/01_folding.lj --tac`

Salida: `print 10`

Qué decir:
- Al generar sale `_t0 = 2 * 3`, `_t1 = _t0 + 4`, `print _t1`.
- Plegado: `_t0 = 6`, y al propagar `_t1 = 10`; el print queda `print 10`.
- Código muerto: `_t0` y `_t1` ya nadie las lee y se quitan.
- Las cuentas dan la vuelta como un int de 32 bits, igual que en --run (`2147483647 + 1` queda `-2147483648`); lo único que no se pliega es una división entre cero, porque en --run es un error.

## 3. Cierre (15 s)
"Corremos `make test-hito3` y pasa: **Hito 3: 15/15 pruebas superadas**." (mostrar el resultado en la terminal)

## Repaso para todos (punto 10 de la guía)
Cualquiera puede explicar cualquier archivo: repasar la sección 3 del Plan del Hito 3 (formato, reglas de temporales, etiquetas y shadowing).
