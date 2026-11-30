#!/usr/bin/env bash
# ==============================================================================
# Batería completa de tests de la Práctica 4 de EDA.
#
#   1. Cumplimiento del enunciado (tests/cumplimiento.sh)
#   2. Tests unitarios y de propiedades del TAD (tests/test_tad.cpp), normal y
#      con AddressSanitizer + UndefinedBehaviorSanitizer
#   3. Casos de referencia extremo a extremo (entrada.txt -> salida.txt):
#      ejemplo del enunciado, pruebas propias y tests/casos/*, cada uno también
#      con finales CRLF, sin salto de línea final y con espacios tras la orden
#   4. Fuzz extremo a extremo: entradas aleatorias comparadas con el oráculo
#      independiente en Python (tests/oraculo.py)
#   5. Valgrind (si está instalado)
#
# Variables de entorno:
#   FUZZ=N        número de entradas aleatorias (por defecto 300)
#   SEMILLA0=S    primera semilla del fuzz (por defecto 1)
#   CXX=...       compilador (por defecto g++)
#   SIN_SANITIZERS=1  no compila con sanitizers (p.ej. compiladores antiguos)
#
# Uso: tests/run_tests.sh      (devuelve 0 si todo pasa)
# ==============================================================================
set -u
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
T="$RAIZ/tests"
B="$T/build"
CXX="${CXX:-g++}"
FUZZ="${FUZZ:-300}"
SEMILLA0="${SEMILLA0:-1}"
export ASAN_OPTIONS="detect_leaks=0:abort_on_error=1"
export UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1"

rm -rf "$B"
mkdir -p "$B/fallos"
SECCIONES_KO=()

titulo() { printf '\n\033[1m== %s ==\033[0m\n' "$1"; }
resultado() { # $1 nombre, $2 código
  if [ "$2" -eq 0 ]; then printf '  -> \033[32mOK\033[0m\n'
  else printf '  -> \033[31mFALLA\033[0m\n'; SECCIONES_KO+=("$1"); fi
}

hay_python() { command -v python3 > /dev/null; }

# ------------------------------------------------------------------------------
titulo "1. Cumplimiento del enunciado"
bash "$T/cumplimiento.sh"
resultado "cumplimiento" $?

# ------------------------------------------------------------------------------
titulo "2. Compilación"
FUENTES=("$RAIZ"/*.cpp)
compilar() { # $1 salida, resto: flags
  local out="$1"; shift
  "$CXX" -std=c++11 "$@" "${FUENTES[@]}" -o "$out" 2> "$out.err"
}
rc=0
compilar "$B/practica4" -O1 || { cat "$B/practica4.err"; rc=1; }
echo "  programa: $CXX -std=c++11 *.cpp"
SAN_FLAGS=(-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer)
if [ -z "${SIN_SANITIZERS:-}" ]; then
  if compilar "$B/practica4_san" "${SAN_FLAGS[@]}"; then
    echo "  programa con ASan+UBSan"
  else
    echo "  (sin sanitizers: el compilador no los admite)"; SIN_SANITIZERS=1
  fi
fi
PROG_FUZZ="$B/practica4"
[ -z "${SIN_SANITIZERS:-}" ] && PROG_FUZZ="$B/practica4_san"
resultado "compilación" $rc
[ $rc -ne 0 ] && { echo "No compila: se aborta."; exit 1; }

# ------------------------------------------------------------------------------
titulo "3. Tests unitarios del TAD"
rc=0
"$CXX" -std=c++11 -O1 "$T/test_tad.cpp" "$RAIZ/anuncio.cpp" "$RAIZ/fecha.cpp" \
  -o "$B/test_tad" && "$B/test_tad" || rc=1
if [ -z "${SIN_SANITIZERS:-}" ]; then
  echo "  --- de nuevo con ASan + UBSan ---"
  "$CXX" -std=c++11 "${SAN_FLAGS[@]}" "$T/test_tad.cpp" "$RAIZ/anuncio.cpp" \
    "$RAIZ/fecha.cpp" -o "$B/test_tad_san" && "$B/test_tad_san" | tail -n 1 || rc=1
fi
resultado "unitarios" $rc

# ------------------------------------------------------------------------------
# Ejecuta el programa $1 con la entrada $2 y compara con $3. $4 = nombre.
ejecutar_caso() {
  local prog="$1" ent="$2" esp="$3" nombre="$4"
  local d; d="$(mktemp -d "$B/caso.XXXX")"
  cp "$ent" "$d/entrada.txt"
  if ! (cd "$d" && timeout 60 "$prog" > stdout.txt 2> stderr.txt); then
    printf '  [FALLA] %s: el programa terminó con error\n' "$nombre"
    sed 's/^/          /' "$d/stderr.txt" | head -15
    cp "$ent" "$B/fallos/$(echo "$nombre" | tr ' /' '__').entrada.txt"
    return 1
  fi
  if ! cmp -s "$d/salida.txt" "$esp"; then
    printf '  [FALLA] %s: salida distinta de la esperada\n' "$nombre"
    diff "$esp" "$d/salida.txt" | head -12 | sed 's/^/          /'
    cp "$ent" "$B/fallos/$(echo "$nombre" | tr ' /' '__').entrada.txt"
    return 1
  fi
  rm -rf "$d"
  return 0
}

titulo "4. Casos de referencia (extremo a extremo)"
rc=0; n=0
declare -a CASOS=()
[ -f "$RAIZ/pruebas/entrada.txt" ] && CASOS+=("ejemplo_enunciado|$RAIZ/pruebas/entrada.txt|$RAIZ/pruebas/salida.txt")
CASOS+=("pruebas_propias|$RAIZ/entrada.txt|$RAIZ/salida.txt")
for dir in "$T"/casos/*/; do
  CASOS+=("$(basename "$dir")|$dir/entrada.txt|$dir/salida.txt")
done
for c in "${CASOS[@]}"; do
  IFS='|' read -r nombre ent esp <<< "$c"
  # Variantes de formato que el programa debe tolerar con idéntica salida.
  sed 's/$/\r/' "$ent" > "$B/v_crlf.txt"
  printf '%s' "$(cat "$ent")" > "$B/v_sinfin.txt"
  sed -E 's/^(A|C|O|E|EC|B|BC|P|LO|LC|LT)$/\1  /' "$ent" > "$B/v_espacios.txt"
  for v in "original|$ent" "CRLF|$B/v_crlf.txt" "sin salto final|$B/v_sinfin.txt" \
           "espacios tras la orden|$B/v_espacios.txt"; do
    IFS='|' read -r vn vf <<< "$v"
    # "espacios" puede tocar líneas de datos que coinciden con una orden: en
    # ese caso solo se aplica al original para no cambiar los datos.
    if [ "$vn" = "espacios tras la orden" ] && [[ "$nombre" =~ ^(datos_trampa|forma_arbol)$ ]]; then continue; fi
    n=$((n + 1))
    ejecutar_caso "$PROG_FUZZ" "$vf" "$esp" "$nombre ($vn)" || rc=1
  done
  # El caso de referencia también debe cuadrar con el oráculo independiente.
  if hay_python && ! python3 "$T/oraculo.py" "$ent" | cmp -s - "$esp"; then
    printf '  [FALLA] %s: el oráculo discrepa de la salida esperada\n' "$nombre"; rc=1
  fi
done
echo "  $n ejecuciones de ${#CASOS[@]} casos"
resultado "casos de referencia" $rc

# ------------------------------------------------------------------------------
titulo "5. Fuzz extremo a extremo contra el oráculo ($FUZZ entradas)"
rc=0
if ! hay_python; then
  echo "  (python3 no disponible: se omite)"
else
  malos=0
  for ((s = SEMILLA0; s < SEMILLA0 + FUZZ; s++)); do
    python3 "$T/generador.py" "$s" > "$B/fz_entrada.txt"
    python3 "$T/oraculo.py" "$B/fz_entrada.txt" > "$B/fz_esperada.txt"
    if ! ejecutar_caso "$PROG_FUZZ" "$B/fz_entrada.txt" "$B/fz_esperada.txt" "semilla $s"; then
      malos=$((malos + 1)); rc=1
      echo "          reproducir: python3 tests/generador.py $s > entrada.txt"
      [ $malos -ge 5 ] && { echo "  demasiados fallos, se para el fuzz"; break; }
    fi
  done
  echo "  semillas $SEMILLA0..$((SEMILLA0 + FUZZ - 1)): $malos con fallos"
fi
resultado "fuzz" $rc

# ------------------------------------------------------------------------------
titulo "6. Valgrind"
if command -v valgrind > /dev/null; then
  rc=0
  for c in "${CASOS[@]:0:3}"; do
    IFS='|' read -r nombre ent esp <<< "$c"
    d="$(mktemp -d "$B/vg.XXXX")"; cp "$ent" "$d/entrada.txt"
    if (cd "$d" && valgrind -q --error-exitcode=9 --leak-check=no "$B/practica4" 2> vg.txt); then
      echo "  [ OK ] $nombre sin errores de memoria"
    else
      echo "  [FALLA] $nombre:"; head -20 "$d/vg.txt"; rc=1
    fi
  done
  resultado "valgrind" $rc
else
  echo "  (valgrind no instalado: se omite)"
fi

# ------------------------------------------------------------------------------
titulo "RESUMEN"
if [ ${#SECCIONES_KO[@]} -eq 0 ]; then
  printf '  \033[32mTODO OK\033[0m\n'
  exit 0
fi
printf '  \033[31mFallan: %s\033[0m\n' "${SECCIONES_KO[*]}"
[ -n "$(ls -A "$B/fallos")" ] && echo "  Entradas que fallan guardadas en tests/build/fallos/"
exit 1
