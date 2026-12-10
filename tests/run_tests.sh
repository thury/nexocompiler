#!/bin/sh
# Uso: tests/run_tests.sh ./nexo
#   tests/cases/ok_*.nexo   -> debe compilar y producir exactamente <caso>.py.expected
#   tests/cases/err_*.nexo  -> debe fallar con codigo 1 y stderr igual a <caso>.err.expected
BIN="${1:-./nexo}"
DIR="$(cd "$(dirname "$0")" && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
total=0
fallos=0

for f in "$DIR"/cases/ok_*.nexo; do
    caso="$(basename "$f" .nexo)"
    total=$((total + 1))
    if ! "$BIN" -o "$TMP/$caso.py" "$f" >/dev/null 2>"$TMP/$caso.err"; then
        echo "FAIL $caso (debio compilar)"; cat "$TMP/$caso.err"; fallos=$((fallos + 1)); continue
    fi
    if diff -u "$DIR/cases/$caso.py.expected" "$TMP/$caso.py" >"$TMP/$caso.diff"; then
        echo "ok   $caso"
    else
        echo "FAIL $caso (el Python generado cambio)"; cat "$TMP/$caso.diff"; fallos=$((fallos + 1))
    fi
done

for f in "$DIR"/cases/err_*.nexo; do
    caso="$(basename "$f" .nexo)"
    total=$((total + 1))
    "$BIN" -o "$TMP/$caso.py" "$f" >/dev/null 2>"$TMP/$caso.err"
    codigo=$?
    if [ "$codigo" -ne 1 ]; then
        echo "FAIL $caso (codigo de salida $codigo, se esperaba 1)"; fallos=$((fallos + 1)); continue
    fi
    if [ -e "$TMP/$caso.py" ]; then
        echo "FAIL $caso (no debio generar archivo de salida)"; fallos=$((fallos + 1)); continue
    fi
    if diff -u "$DIR/cases/$caso.err.expected" "$TMP/$caso.err" >"$TMP/$caso.diff"; then
        echo "ok   $caso"
    else
        echo "FAIL $caso (mensajes de error distintos)"; cat "$TMP/$caso.diff"; fallos=$((fallos + 1))
    fi
done

# Archivo inexistente: debe fallar limpiamente (codigo 2), sin excepcion sin capturar.
total=$((total + 1))
"$BIN" "$DIR/cases/no_existe.nexo" >/dev/null 2>&1
codigo=$?
if [ "$codigo" -eq 2 ]; then echo "ok   archivo_inexistente"; else echo "FAIL archivo_inexistente (codigo $codigo)"; fallos=$((fallos + 1)); fi

# Fin de linea Windows (\r\n): el numero de linea del error debe ser el correcto.
total=$((total + 1))
printf 'x = 1\r\ny = 2\r\nz = 3 3.\r\n' >"$TMP/crlf.nexo"
"$BIN" -o "$TMP/crlf.py" "$TMP/crlf.nexo" >/dev/null 2>"$TMP/crlf.err"
if grep -q 'linea 3:' "$TMP/crlf.err"; then echo "ok   lineas_con_crlf"; else echo "FAIL lineas_con_crlf"; cat "$TMP/crlf.err"; fallos=$((fallos + 1)); fi

echo "$((total - fallos))/$total pruebas correctas"
[ "$fallos" -eq 0 ]
