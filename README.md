# practica4_eda_ncd

## Tests

```bash
bash tests/run_tests.sh          # batería completa (FUZZ=N para más entradas aleatorias)
python3 tests/mutantes.py        # comprueba que los tests detectan fallos introducidos a propósito
bash tests/cumplimiento.sh       # solo las comprobaciones del enunciado (STL, cabeceras, zip...)
```

| Fichero | Qué comprueba |
|---|---|
| `tests/cumplimiento.sh` | Ficheros obligatorios, sin STL/POO/excepciones, cabeceras con NIP, compila con `g++ -std=c++11 *.cpp` sin avisos, pruebas propias distintas de las de ejemplo, zip bien formado y al día |
| `tests/test_tad.cpp` | Cada operación de `coleccionITF` (forma exacta del árbol tras inserciones y borrados vista con `delTema`=pre-orden y `obsoletos`=post-orden), iterador, `anuncio`, `fecha`, fuzz contra `std::map` con invariantes de ABB y rendimiento |
| `tests/oraculo.py` | Implementación de referencia independiente del programa completo (validada contra la salida oficial del enunciado) |
| `tests/generador.py` | Entradas aleatorias reproducibles por semilla (colisiones, árboles degenerados, CRLF, mayúsculas, fechas en el límite...) |
| `tests/casos/` | Casos de referencia extremo a extremo; cada uno se ejecuta también con CRLF, sin salto final y con espacios tras la orden |
| `tests/mutantes.py` | Introduce 25 fallos típicos y exige que la batería los detecte todos |

El CI (`.github/workflows/ci.yml`) ejecuta todo en cada push con gcc 7, 9, 11, 13 y la última versión, con clang, con sanitizers y con valgrind.
