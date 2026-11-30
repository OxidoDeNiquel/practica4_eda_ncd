/*
 * Mini-framework de tests para la Práctica 4 de EDA.
 *
 * Solo se usa en los tests (no forma parte de la entrega), por lo que aquí sí
 * se permite la STL. Cada TEST(nombre) se registra automáticamente; main()
 * los ejecuta todos (o los que contengan el filtro pasado como argumento) y
 * devuelve 1 si alguno falla.
 */
#ifndef TESTS_FRAMEWORK_HPP
#define TESTS_FRAMEWORK_HPP

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace tf {

struct Caso {
  const char *nombre;
  void (*fn)();
};

inline std::vector<Caso> &registro() {
  static std::vector<Caso> r;
  return r;
}

struct Registrar {
  Registrar(const char *n, void (*f)()) { registro().push_back(Caso{n, f}); }
};

inline int &fallosCaso() {
  static int f = 0;
  return f;
}

inline int &comprobaciones() {
  static int c = 0;
  return c;
}

template <typename A> std::string mostrar(const A &a) {
  std::ostringstream os;
  os << a;
  return os.str();
}
inline std::string mostrar(const std::string &s) { return "\"" + s + "\""; }
inline std::string mostrar(const char *s) { return mostrar(std::string(s)); }
inline std::string mostrar(bool b) { return b ? "true" : "false"; }

inline void fallo(const char *fich, int linea, const std::string &msg) {
  ++fallosCaso();
  // Limitar el ruido: un caso con cientos de fallos no aporta más.
  if (fallosCaso() <= 8) {
    std::cout << "    FALLO " << fich << ":" << linea << ": " << msg << "\n";
  }
}

} // namespace tf

#define TEST(nombre)                                                           \
  static void nombre();                                                        \
  static tf::Registrar registrar_##nombre(#nombre, nombre);                    \
  static void nombre()

#define CHECK(cond)                                                            \
  do {                                                                         \
    ++tf::comprobaciones();                                                    \
    if (!(cond))                                                               \
      tf::fallo(__FILE__, __LINE__, "se esperaba cierto: " #cond);             \
  } while (0)

#define CHECK_EQ(obtenido, esperado)                                           \
  do {                                                                         \
    ++tf::comprobaciones();                                                    \
    const auto &o_ = (obtenido);                                               \
    const auto &e_ = (esperado);                                               \
    if (!(o_ == e_))                                                           \
      tf::fallo(__FILE__, __LINE__,                                            \
                std::string(#obtenido) + "\n        obtenido: " +              \
                    tf::mostrar(o_) + "\n        esperado: " +                 \
                    tf::mostrar(e_));                                          \
  } while (0)

// Igual que CHECK_EQ pero añadiendo contexto (p.ej. semilla y paso del fuzz).
#define CHECK_EQ_CTX(obtenido, esperado, ctx)                                  \
  do {                                                                         \
    ++tf::comprobaciones();                                                    \
    const auto &o_ = (obtenido);                                               \
    const auto &e_ = (esperado);                                               \
    if (!(o_ == e_))                                                           \
      tf::fallo(__FILE__, __LINE__,                                            \
                std::string(#obtenido) + " [" + (ctx) +                        \
                    "]\n        obtenido: " + tf::mostrar(o_) +                \
                    "\n        esperado: " + tf::mostrar(e_));                 \
  } while (0)

#define TF_MAIN()                                                              \
  int main(int argc, char **argv) {                                            \
    const char *filtro = argc > 1 ? argv[1] : "";                              \
    int ok = 0, ko = 0;                                                        \
    for (size_t i = 0; i < tf::registro().size(); ++i) {                       \
      const tf::Caso &c = tf::registro()[i];                                   \
      if (std::strstr(c.nombre, filtro) == nullptr)                            \
        continue;                                                              \
      tf::fallosCaso() = 0;                                                    \
      c.fn();                                                                  \
      if (tf::fallosCaso() == 0) {                                             \
        ++ok;                                                                  \
        std::cout << "  [ OK ] " << c.nombre << "\n";                          \
      } else {                                                                 \
        ++ko;                                                                  \
        std::cout << "  [FALLA] " << c.nombre << " (" << tf::fallosCaso()      \
                  << " comprobaciones fallidas)\n";                            \
      }                                                                        \
    }                                                                          \
    std::cout << "\n  " << ok << " casos OK, " << ko << " casos con fallos, "  \
              << tf::comprobaciones() << " comprobaciones\n";                  \
    return ko == 0 ? 0 : 1;                                                    \
  }

#endif
