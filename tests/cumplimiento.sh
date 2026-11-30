#!/usr/bin/env bash
# ==============================================================================
# Comprobaciones estáticas de cumplimiento del enunciado (Práctica 4 de EDA).
#
# Revisa los ficheros de la ENTREGA (los *.cpp / *.hpp de la raíz, no los de
# tests/) buscando todo lo que el enunciado castiga con "no será evaluada":
#   - ficheros obligatorios presentes
#   - nada de STL (salvo string/iostream/fstream), POO, excepciones ni smart
#     pointers
#   - comentario inicial con autores y NIP en cada fichero
#   - entrada.txt / salida.txt propios y distintos de los de ejemplo
#   - zip de entrega (si existe): nombre, sin subdirectorios, sin binarios y
#     con el contenido actual de los ficheros
#
# Uso: tests/cumplimiento.sh     (devuelve 0 si todo está bien)
# ==============================================================================
set -u
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
cd "$RAIZ" || exit 2

NIPS=(837603 869412 895743)
FALLOS=0
AVISOS=0
ok()    { printf '  [ OK ] %s\n' "$1"; }
falla() { printf '  [FALLA] %s\n' "$1"; FALLOS=$((FALLOS + 1)); }
aviso() { printf '  [AVISO] %s\n' "$1"; AVISOS=$((AVISOS + 1)); }

FUENTES=(*.cpp *.hpp)

# ------------------------------------------------------------------------------
# 1. Ficheros obligatorios
# ------------------------------------------------------------------------------
for f in practica4.cpp coleccionITF.hpp anuncio.hpp anuncio.cpp fecha.hpp \
         fecha.cpp pila.hpp entrada.txt salida.txt; do
  if [ -f "$f" ]; then ok "existe $f"; else falla "falta el fichero obligatorio $f"; fi
done
if grep -q "int main" practica4.cpp 2>/dev/null; then
  ok "main() está en practica4.cpp"
else
  falla "main() debe estar en practica4.cpp"
fi
n_main=$(grep -l "int main" "${FUENTES[@]}" 2>/dev/null | wc -l)
[ "$n_main" -eq 1 ] && ok "un único main() en la entrega" \
                    || falla "hay $n_main ficheros con main() (debe haber 1)"

# ------------------------------------------------------------------------------
# 2. Restricciones de código. Se quitan comentarios y cadenas antes de buscar.
# ------------------------------------------------------------------------------
sin_comentarios() {
  # Elimina /* ... */, // ... y literales "..." (aproximación suficiente).
  perl -0777 -pe 's{/\*.*?\*/}{}gs; s{//[^\n]*}{}g; s{"(?:\\.|[^"\\])*"}{""}g' "$1"
}

STL_PROHIBIDA='<(vector|list|forward_list|map|set|unordered_map|unordered_set|queue|stack|deque|array|algorithm|memory|functional|tuple|bitset|iterator|numeric|valarray|utility|regex|thread|any|optional|variant)>'
TOKENS_PROHIBIDOS='\b(class|virtual|throw|try|catch|unique_ptr|shared_ptr|weak_ptr|auto_ptr|make_shared|make_unique|this)\b|std::(vector|list|map|set|sort|stack|queue|pair)'

for f in "${FUENTES[@]}"; do
  limpio="$(sin_comentarios "$f")"
  inc=$(printf '%s\n' "$limpio" | grep -nE "#include[[:space:]]*$STL_PROHIBIDA" || true)
  if [ -n "$inc" ]; then falla "$f incluye STL prohibida: $inc"; fi
  tok=$(printf '%s\n' "$limpio" | grep -nE "$TOKENS_PROHIBIDOS" | grep -v "template *<typename" || true)
  if [ -n "$tok" ]; then
    falla "$f usa construcciones prohibidas (POO/excepciones/smart pointers/STL):"
    printf '%s\n' "$tok" | head -5 | sed 's/^/          /'
  fi
done
[ "$FALLOS" -eq 0 ] && ok "sin STL, POO, excepciones ni smart pointers"

# ------------------------------------------------------------------------------
# 3. Comentario inicial con autores y NIP
# ------------------------------------------------------------------------------
for f in "${FUENTES[@]}"; do
  cabecera="$(head -n 20 "$f")"
  if [ "$f" = "pila.hpp" ]; then
    # Código de la asignatura: debe reconocer su autoría original.
    if printf '%s' "$cabecera" | grep -qiE "prof"; then
      ok "$f reconoce la autoría de los profesores"
    else
      falla "$f no indica que es código de los profesores"
    fi
    continue
  fi
  falta=""
  for nip in "${NIPS[@]}"; do
    printf '%s' "$cabecera" | grep -q "$nip" || falta="$falta $nip"
  done
  if [ -z "$falta" ]; then ok "$f tiene cabecera con los NIP"
  else falla "$f: faltan NIP en el comentario inicial:$falta"; fi
  case "$f" in fecha.*)
    printf '%s' "$cabecera" | grep -qiE "prof" \
      && ok "$f reconoce la autoría de los profesores" \
      || falla "$f no indica que es código de los profesores";;
  esac
done

# ------------------------------------------------------------------------------
# 4. Todo compila con exactamente la orden del enunciado y en C++11 estricto
# ------------------------------------------------------------------------------
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
cp "${FUENTES[@]}" "$TMP/"
if (cd "$TMP" && g++ -std=c++11 *.cpp -o a.out 2> err.txt); then
  ok "compila con: g++ -std=c++11 *.cpp"
else
  falla "NO compila con: g++ -std=c++11 *.cpp"; sed 's/^/          /' "$TMP/err.txt" | head -20
fi
if (cd "$TMP" && g++ -std=c++11 -pedantic-errors -Wall -Wextra -fsyntax-only *.cpp 2> w.txt) \
   && [ ! -s "$TMP/w.txt" ]; then
  ok "sin avisos con -Wall -Wextra -pedantic-errors (nada posterior a C++11)"
else
  aviso "avisos con -Wall -Wextra -pedantic-errors:"; sed 's/^/          /' "$TMP/w.txt" | head -20
fi

# ------------------------------------------------------------------------------
# 5. Ficheros de prueba propios
# ------------------------------------------------------------------------------
if [ -f pruebas/entrada.txt ] && [ -f entrada.txt ]; then
  if cmp -s entrada.txt pruebas/entrada.txt; then
    falla "entrada.txt es idéntico al de ejemplo (debe ser significativamente diferente)"
  else
    total=$(grep -c '' entrada.txt)
    comunes=$(grep -Fxf pruebas/entrada.txt entrada.txt | grep -cvE '^(A|C|O|E|EC|B|BC|P|LO|LC|LT) *$')
    ok "entrada.txt es distinto del de ejemplo ($comunes de $total líneas de datos coinciden)"
    [ "$comunes" -gt $((total / 3)) ] && aviso "entrada.txt se parece mucho al de ejemplo"
  fi
fi
if [ -f salida.txt ] && [ -f pruebas/salida.txt ] && cmp -s salida.txt pruebas/salida.txt; then
  falla "salida.txt es idéntico al de ejemplo"
fi
if [ -f entrada.txt ] && LC_ALL=C grep -q $'\r' entrada.txt; then
  aviso "entrada.txt tiene finales de línea CRLF (Windows); en lab000 conviene LF"
fi

# ------------------------------------------------------------------------------
# 6. Zip de entrega (solo si existe alguno)
# ------------------------------------------------------------------------------
shopt -s nullglob
zips=(practica4_*.zip)
if [ ${#zips[@]} -eq 0 ]; then
  aviso "no hay zip de entrega en la raíz (no se comprueba)"
fi
for z in "${zips[@]}"; do
  if [[ "$z" =~ ^practica4_([0-9]{6,7})(_([0-9]{6,7}))?(_([0-9]{6,7}))?\.zip$ ]]; then
    nips=("${BASH_REMATCH[1]}" "${BASH_REMATCH[3]}" "${BASH_REMATCH[5]}")
    orden=1; prev=0
    for n in "${nips[@]}"; do
      [ -z "$n" ] && continue
      [ "$n" -le "$prev" ] && orden=0
      prev=$n
    done
    [ $orden -eq 1 ] && ok "$z: nombre correcto con NIP1<NIP2<NIP3" \
                     || falla "$z: los NIP del nombre deben ir en orden creciente"
    for nip in "${NIPS[@]}"; do
      [[ "$z" == *"$nip"* ]] || falla "$z: falta el NIP $nip en el nombre"
    done
  else
    falla "$z: el nombre no sigue el formato practica4_NIP1_NIP2_NIP3.zip"
  fi
  lista=$(unzip -Z1 "$z")
  if printf '%s\n' "$lista" | grep -q '/'; then
    falla "$z contiene subdirectorios"
  else
    ok "$z no tiene subdirectorios"
  fi
  raros=$(printf '%s\n' "$lista" | grep -vE '\.(cpp|hpp|h|txt)$' || true)
  [ -n "$raros" ] && falla "$z contiene ficheros que no son código ni .txt: $(echo $raros)"
  for f in "${FUENTES[@]}" entrada.txt salida.txt; do
    if ! printf '%s\n' "$lista" | grep -qx "$f"; then
      falla "$z no contiene $f"
    elif ! unzip -p "$z" "$f" | cmp -s - "$f"; then
      falla "$z tiene una versión ANTIGUA de $f (regenera el zip)"
    fi
  done
  printf '%s\n' "$lista" | grep -qx README.md && falla "$z incluye README.md"
  if (mkdir -p "$TMP/zip" && cd "$TMP/zip" && unzip -q "$RAIZ/$z" \
      && g++ -std=c++11 *.cpp -o prog 2>/dev/null && cp salida.txt esperada.txt \
      && ./prog && cmp -s salida.txt esperada.txt); then
    ok "$z: compila y su salida.txt coincide con la que genera el programa"
  else
    falla "$z: no compila o su salida.txt no coincide con la del programa"
  fi
done

echo
echo "  Cumplimiento: $FALLOS fallos, $AVISOS avisos"
[ "$FALLOS" -eq 0 ]
