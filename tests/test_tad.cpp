/*
 * Tests unitarios y de propiedades de los TAD de la Práctica 4 de EDA:
 *   - coleccionITF<T> (ABB): cada operación, casos límite y forma exacta del
 *     árbol tras inserciones y borrados (observable con delTema = pre-orden y
 *     obsoletos = post-orden).
 *   - Genericidad: se instancia con un tipo de prueba (Item) y con anuncio.
 *   - anuncio y fecha.
 *   - Fuzz con modelo (std::map) + comprobación de invariantes de ABB.
 *
 * Compilación (desde la raíz del repositorio):
 *   g++ -std=c++11 tests/test_tad.cpp anuncio.cpp fecha.cpp -o test_tad
 */

#include "framework.hpp"

#include "../anuncio.hpp"
#include "../fecha.hpp"

#include <algorithm>
#include <chrono>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace std;

// ---------------------------------------------------------------------------
// Tipo ITF de prueba: ítem genérico con identificador, tema, fecha y un valor
// extra para detectar si se ha sustituido el dato o no.
// ---------------------------------------------------------------------------
struct Item {
  string id;
  string tem;
  Fecha f;
  int v;
};
string identificador(const Item &i) { return i.id; }
string tema(const Item &i) { return i.tem; }
Fecha fecha(const Item &i) { return i.f; }

// Parámetro formal para anuncio (igual que en practica4.cpp).
string identificador(const anuncio &e) { return suIdentificador(e); }
string tema(const anuncio &e) { return suCategoria(e); }
Fecha fecha(const anuncio &e) { return suPublicacion(e); }

#include "../coleccionITF.hpp"

typedef coleccionITF<Item> Col;

// ---------------------------------------------------------------------------
// Utilidades
// ---------------------------------------------------------------------------
static Fecha F(int a, int m, int d) {
  Fecha f;
  bool error;
  crear(d, m, a, f, error);
  return f;
}

static Item I(const string &id, const string &t = "T", Fecha f = F(2026, 1, 1),
              int v = 0) {
  Item i;
  i.id = id;
  i.tem = t;
  i.f = f;
  i.v = v;
  return i;
}

// Identificadores en el orden del iterador, separados por ','.
static string inorden(Col &c) {
  string r;
  iniciarIterador(c);
  bool primero = true;
  while (existeSiguiente(c)) {
    if (!primero) r += ",";
    r += identificador(siguiente(c));
    primero = false;
    avanza(c);
  }
  return r;
}

// Pre-orden completo (todos los ítems de los tests de forma tienen tema "T").
static string pre(const Col &c) { return delTema("T", ",", c); }

// Post-orden completo (todas las fechas de los tests son anteriores a 2100).
static string post(const Col &c) { return obsoletos(F(2100, 1, 1), ",", c); }

static void construir(Col &c, const vector<string> &ids) {
  crear(c);
  for (size_t k = 0; k < ids.size(); ++k) {
    CHECK(anyadir(c, I(ids[k])));
  }
}

/* Árbol de referencia de 10 nodos y 4 niveles:
                 50
             /        \
           30          70
          /  \        /  \
        20    40    60    80
             /  \     \
           35    45    65
*/
static const vector<string> S = {"50", "30", "70", "20", "40",
                                 "60", "80", "35", "45", "65"};

// ===========================================================================
// crear / esVacia / tamanyo
// ===========================================================================
TEST(crear_coleccion_vacia) {
  Col c;
  crear(c);
  CHECK(esVacia(c));
  CHECK_EQ(tamanyo(c), 0);
  CHECK(!esta("x", c));
  CHECK(!esta("", c));
  CHECK(!existeTema("T", c));
  CHECK_EQ(delTema("T", ":::", c), string(""));
  CHECK_EQ(obsoletos(F(2100, 1, 1), ":::", c), string(""));
  iniciarIterador(c);
  CHECK(!existeSiguiente(c));
}

TEST(operaciones_sobre_vacia_no_rompen_nada) {
  Col c;
  crear(c);
  borrar("x", c);
  purgar(F(2100, 1, 1), c);
  zanjarTema("T", c);
  actualizar(c, I("x"));
  CHECK(esVacia(c));
  CHECK_EQ(tamanyo(c), 0);
  CHECK(!esta("x", c));
  CHECK_EQ(inorden(c), string(""));
}

// ===========================================================================
// anyadir
// ===========================================================================
TEST(anyadir_basico_y_tamanyo) {
  Col c;
  crear(c);
  CHECK(anyadir(c, I("b")));
  CHECK(!esVacia(c));
  CHECK_EQ(tamanyo(c), 1);
  CHECK(anyadir(c, I("a")));
  CHECK(anyadir(c, I("c")));
  CHECK_EQ(tamanyo(c), 3);
  CHECK(esta("a", c) && esta("b", c) && esta("c", c));
  CHECK(!esta("d", c));
}

TEST(anyadir_repetido_devuelve_false_y_no_modifica) {
  Col c;
  crear(c);
  CHECK(anyadir(c, I("x", "T1", F(2026, 1, 1), 1)));
  CHECK(!anyadir(c, I("x", "T2", F(2027, 1, 1), 2)));
  CHECK_EQ(tamanyo(c), 1);
  Item r = obtenerITF("x", c);
  CHECK_EQ(r.v, 1);
  CHECK_EQ(r.tem, string("T1"));
  CHECK(!existeTema("T2", c));
}

TEST(anyadir_repetido_en_arbol_profundo) {
  Col c;
  construir(c, S);
  for (size_t k = 0; k < S.size(); ++k) {
    CHECK(!anyadir(c, I(S[k], "OTRO")));
  }
  CHECK_EQ(tamanyo(c), 10);
  CHECK_EQ(pre(c), string("50,30,20,40,35,45,70,60,65,80"));
  CHECK(!existeTema("OTRO", c));
}

TEST(identificadores_sensibles_a_mayusculas) {
  Col c;
  crear(c);
  CHECK(anyadir(c, I("ID20")));
  CHECK(anyadir(c, I("iD20")));
  CHECK(anyadir(c, I("id20")));
  CHECK_EQ(tamanyo(c), 3);
  CHECK(!esta("Id20", c));
  CHECK(!esta("ID20 ", c));
  CHECK(!esta(" ID20", c));
}

TEST(orden_lexicografico_no_numerico) {
  Col c;
  crear(c);
  const char *ids[] = {"ID9", "ID10", "ID100", "a", "Z", "", "ID 5", "ID05"};
  for (const char *s : ids) CHECK(anyadir(c, I(s)));
  // Orden de bytes de std::string: ' ' < '0' < '9' < 'Z' < 'a'.
  CHECK_EQ(inorden(c), string(",ID 5,ID05,ID10,ID100,ID9,Z,a"));
}

// ===========================================================================
// Forma del árbol: pre-orden (delTema) y post-orden (obsoletos)
// ===========================================================================
TEST(forma_tras_inserciones) {
  Col c;
  construir(c, S);
  CHECK_EQ(pre(c), string("50,30,20,40,35,45,70,60,65,80"));
  CHECK_EQ(post(c), string("20,35,45,40,30,65,60,80,70,50"));
  CHECK_EQ(inorden(c), string("20,30,35,40,45,50,60,65,70,80"));
}

TEST(forma_degenerada_ascendente_y_descendente) {
  Col a, d;
  construir(a, {"1", "2", "3", "4", "5"});
  CHECK_EQ(pre(a), string("1,2,3,4,5"));
  CHECK_EQ(post(a), string("5,4,3,2,1"));
  construir(d, {"5", "4", "3", "2", "1"});
  CHECK_EQ(pre(d), string("5,4,3,2,1"));
  CHECK_EQ(post(d), string("1,2,3,4,5"));
  CHECK_EQ(inorden(a), inorden(d));
}

TEST(forma_zigzag) {
  Col c;
  construir(c, {"1", "9", "2", "8", "3", "7"});
  CHECK_EQ(pre(c), string("1,9,2,8,3,7"));
  CHECK_EQ(post(c), string("7,3,8,2,9,1"));
}

// ===========================================================================
// borrar: todos los casos de un ABB
// ===========================================================================
TEST(borrar_hoja) {
  Col c;
  construir(c, S);
  borrar("20", c);
  CHECK_EQ(tamanyo(c), 9);
  CHECK(!esta("20", c));
  CHECK_EQ(pre(c), string("50,30,40,35,45,70,60,65,80"));
}

TEST(borrar_nodo_solo_hijo_derecho) {
  Col c;
  construir(c, S);
  borrar("60", c); // 60 solo tiene hijo derecho (65)
  CHECK_EQ(pre(c), string("50,30,20,40,35,45,70,65,80"));
  CHECK_EQ(tamanyo(c), 9);
}

TEST(borrar_nodo_solo_hijo_izquierdo) {
  Col c;
  construir(c, {"50", "30", "20", "25"});
  // 30 solo tiene hijo izquierdo (20, que tiene hijo derecho 25): sube el
  // máximo de ese subárbol, 25.
  borrar("30", c);
  CHECK_EQ(pre(c), string("50,25,20"));
  CHECK_EQ(tamanyo(c), 3);
  Col d;
  construir(d, {"50", "30", "20", "10"});
  borrar("30", d); // aquí el máximo del subárbol izquierdo es el propio 20
  CHECK_EQ(pre(d), string("50,20,10"));
}

TEST(borrar_nodo_interno_dos_hijos) {
  Col c;
  construir(c, S);
  borrar("70", c); // se sustituye por el máximo del subárbol izquierdo: 65
  CHECK_EQ(pre(c), string("50,30,20,40,35,45,65,60,80"));
  CHECK_EQ(post(c), string("20,35,45,40,30,60,80,65,50"));
  CHECK_EQ(tamanyo(c), 9);
}

TEST(borrar_raiz_dos_hijos) {
  Col c;
  construir(c, S);
  borrar("50", c); // máximo del subárbol izquierdo: 45
  CHECK_EQ(pre(c), string("45,30,20,40,35,70,60,65,80"));
  CHECK_EQ(inorden(c), string("20,30,35,40,45,60,65,70,80"));
}

TEST(borrar_cuando_el_maximo_izquierdo_tiene_hijo_izquierdo) {
  Col c;
  construir(c, {"50", "30", "70", "20", "40", "35"});
  borrar("50", c); // sube 40 y su hijo 35 ocupa su lugar
  CHECK_EQ(pre(c), string("40,30,20,35,70"));
  CHECK_EQ(post(c), string("20,35,30,70,40"));
}

TEST(borrar_raiz_sin_hijo_izquierdo) {
  Col c;
  construir(c, {"10", "20", "30"});
  borrar("10", c);
  CHECK_EQ(pre(c), string("20,30"));
}

TEST(borrar_unico_nodo_y_reutilizar) {
  Col c;
  construir(c, {"x"});
  borrar("x", c);
  CHECK(esVacia(c));
  CHECK_EQ(tamanyo(c), 0);
  CHECK_EQ(inorden(c), string(""));
  CHECK(anyadir(c, I("x")));
  CHECK(anyadir(c, I("y")));
  CHECK_EQ(pre(c), string("x,y"));
  CHECK_EQ(tamanyo(c), 2);
}

TEST(borrar_inexistente_no_modifica) {
  Col c;
  construir(c, S);
  borrar("55", c);
  borrar("", c);
  borrar("5", c);
  borrar("500", c);
  CHECK_EQ(tamanyo(c), 10);
  CHECK_EQ(pre(c), string("50,30,20,40,35,45,70,60,65,80"));
}

TEST(borrar_dos_veces_el_mismo) {
  Col c;
  construir(c, S);
  borrar("40", c);
  borrar("40", c);
  CHECK_EQ(tamanyo(c), 9);
}

TEST(borrar_todos_en_varios_ordenes) {
  vector<string> ord = S;
  mt19937 g(7);
  for (int vuelta = 0; vuelta < 50; ++vuelta) {
    Col c;
    construir(c, S);
    shuffle(ord.begin(), ord.end(), g);
    for (size_t k = 0; k < ord.size(); ++k) {
      borrar(ord[k], c);
      CHECK_EQ(tamanyo(c), (int)(S.size() - k - 1));
      CHECK(!esta(ord[k], c));
      for (size_t j = k + 1; j < ord.size(); ++j) CHECK(esta(ord[j], c));
    }
    CHECK(esVacia(c));
  }
}

// ===========================================================================
// esta / obtenerITF / actualizar
// ===========================================================================
TEST(obtenerITF_devuelve_el_dato_correcto) {
  Col c;
  crear(c);
  for (int k = 0; k < 10; ++k) anyadir(c, I(S[k], "T", F(2026, 1, 1), k));
  for (int k = 0; k < 10; ++k) CHECK_EQ(obtenerITF(S[k], c).v, k);
}

TEST(obtenerITF_devuelve_copia) {
  Col c;
  crear(c);
  anyadir(c, I("x", "T", F(2026, 1, 1), 1));
  Item r = obtenerITF("x", c);
  r.v = 99;
  CHECK_EQ(obtenerITF("x", c).v, 1);
}

TEST(actualizar_existente_sustituye_todo_el_dato) {
  Col c;
  construir(c, S);
  actualizar(c, I("40", "NUEVO", F(2020, 5, 5), 7));
  Item r = obtenerITF("40", c);
  CHECK_EQ(r.v, 7);
  CHECK_EQ(r.tem, string("NUEVO"));
  CHECK(iguales(r.f, F(2020, 5, 5)));
  CHECK_EQ(tamanyo(c), 10);
  CHECK(existeTema("NUEVO", c));
  CHECK_EQ(delTema("NUEVO", ",", c), string("40"));
  CHECK_EQ(obsoletos(F(2021, 1, 1), ",", c), string("40"));
  // La forma no cambia.
  CHECK_EQ(post(c), string("20,35,45,40,30,65,60,80,70,50"));
}

TEST(actualizar_inexistente_no_hace_nada) {
  Col c;
  construir(c, S);
  actualizar(c, I("55", "NUEVO"));
  actualizar(c, I("4", "NUEVO"));
  CHECK_EQ(tamanyo(c), 10);
  CHECK(!esta("55", c));
  CHECK(!existeTema("NUEVO", c));
}

TEST(actualizar_raiz_y_hojas) {
  Col c;
  construir(c, S);
  actualizar(c, I("50", "T", F(2026, 1, 1), 1));
  actualizar(c, I("20", "T", F(2026, 1, 1), 2));
  actualizar(c, I("80", "T", F(2026, 1, 1), 3));
  CHECK_EQ(obtenerITF("50", c).v, 1);
  CHECK_EQ(obtenerITF("20", c).v, 2);
  CHECK_EQ(obtenerITF("80", c).v, 3);
}

// ===========================================================================
// obsoletos
// ===========================================================================
static void construirFechado(Col &c) {
  // Cada ítem de S con fecha 2026-01-(id/5): 50->10, 30->6, 20->4, ...
  crear(c);
  for (size_t k = 0; k < S.size(); ++k) {
    int d = atoi(S[k].c_str()) / 5;
    anyadir(c, I(S[k], "T", F(2026, 1, d)));
  }
}

TEST(obsoletos_es_estrictamente_anterior) {
  Col c;
  construirFechado(c);
  // 2026-01-07: estrictamente anteriores 20(4),30(6),35(7)? -> 35 es día 7: NO
  CHECK_EQ(obsoletos(F(2026, 1, 7), ",", c), string("20,30"));
  CHECK_EQ(obsoletos(F(2026, 1, 8), ",", c), string("20,35,30"));
  CHECK_EQ(obsoletos(F(2026, 1, 4), ",", c), string(""));
  CHECK_EQ(obsoletos(F(2025, 12, 31), ",", c), string(""));
}

TEST(obsoletos_en_post_orden) {
  Col c;
  construirFechado(c);
  CHECK_EQ(obsoletos(F(2026, 2, 1), ":::", c),
           string("20:::35:::45:::40:::30:::65:::60:::80:::70:::50"));
  // Solo los de día >= 12 (60,65,70,80) quedan fuera con corte día 12.
  CHECK_EQ(obsoletos(F(2026, 1, 12), ":::", c),
           string("20:::35:::45:::40:::30:::50"));
}

TEST(obsoletos_compara_mes_y_anyo) {
  Col c;
  crear(c);
  anyadir(c, I("a", "T", F(2025, 12, 31)));
  anyadir(c, I("b", "T", F(2026, 1, 1)));
  anyadir(c, I("c", "T", F(2026, 2, 1)));
  anyadir(c, I("d", "T", F(2027, 1, 1)));
  CHECK_EQ(obsoletos(F(2026, 1, 1), ",", c), string("a"));
  CHECK_EQ(obsoletos(F(2026, 1, 31), ",", c), string("b,a"));
  CHECK_EQ(obsoletos(F(2026, 12, 31), ",", c), string("c,b,a"));
}

TEST(obsoletos_separadores) {
  Col c;
  construir(c, {"b", "a", "c"});
  CHECK_EQ(obsoletos(F(2100, 1, 1), "", c), string("acb"));
  CHECK_EQ(obsoletos(F(2100, 1, 1), " - ", c), string("a - c - b"));
  CHECK_EQ(obsoletos(F(2100, 1, 1), ":::", c), string("a:::c:::b"));
  construir(c, {"solo"});
  CHECK_EQ(obsoletos(F(2100, 1, 1), ":::", c), string("solo"));
}

TEST(obsoletos_con_identificador_vacio) {
  // El primer identificador concatenado es la cadena vacía: el separador
  // debe aparecer igualmente entre él y el siguiente.
  Col c;
  construir(c, {"B", ""});
  CHECK_EQ(post(c), string(",B"));
  CHECK_EQ(pre(c), string("B,"));
}

// ===========================================================================
// existeTema / delTema
// ===========================================================================
static void construirTemas(Col &c) {
  // Temas: A en 50,70,20,80,35,65 ; B en 30,40,60,45
  crear(c);
  const char *t[] = {"A", "B", "A", "A", "B", "B", "A", "A", "B", "A"};
  for (size_t k = 0; k < S.size(); ++k) anyadir(c, I(S[k], t[k]));
}

TEST(existeTema_basico) {
  Col c;
  construirTemas(c);
  CHECK(existeTema("A", c));
  CHECK(existeTema("B", c));
  CHECK(!existeTema("a", c));
  CHECK(!existeTema("A ", c));
  CHECK(!existeTema("", c));
  CHECK(!existeTema("C", c));
}

TEST(existeTema_encuentra_en_cualquier_posicion) {
  for (size_t k = 0; k < S.size(); ++k) {
    Col c;
    crear(c);
    for (size_t j = 0; j < S.size(); ++j) anyadir(c, I(S[j], j == k ? "X" : "T"));
    CHECK(existeTema("X", c));
  }
}

TEST(delTema_en_pre_orden) {
  Col c;
  construirTemas(c);
  CHECK_EQ(delTema("A", ":::", c), string("50:::20:::35:::70:::65:::80"));
  CHECK_EQ(delTema("B", ":::", c), string("30:::40:::45:::60"));
  CHECK_EQ(delTema("b", ":::", c), string(""));
  CHECK_EQ(delTema("B", "", c), string("30404560"));
}

// ===========================================================================
// zanjarTema
// ===========================================================================
TEST(zanjarTema_borra_solo_ese_tema_y_reestructura) {
  Col c;
  construirTemas(c);
  zanjarTema("B", c);
  CHECK_EQ(tamanyo(c), 6);
  CHECK(!existeTema("B", c));
  CHECK_EQ(delTema("A", ",", c), string("50,20,35,70,65,80"));
  CHECK_EQ(inorden(c), string("20,35,50,65,70,80"));
}

TEST(zanjarTema_incluye_raiz) {
  Col c;
  construirTemas(c);
  zanjarTema("A", c);
  CHECK_EQ(tamanyo(c), 4);
  CHECK_EQ(delTema("B", ",", c), string("45,30,40,60"));
  CHECK_EQ(inorden(c), string("30,40,45,60"));
}

TEST(zanjarTema_inexistente_y_mayusculas) {
  Col c;
  construirTemas(c);
  zanjarTema("a", c);
  zanjarTema("C", c);
  CHECK_EQ(tamanyo(c), 10);
}

TEST(zanjarTema_todo) {
  Col c;
  construir(c, S);
  zanjarTema("T", c);
  CHECK(esVacia(c));
  CHECK_EQ(tamanyo(c), 0);
  CHECK_EQ(inorden(c), string(""));
  CHECK(anyadir(c, I("nuevo")));
  CHECK_EQ(tamanyo(c), 1);
}

// ===========================================================================
// purgar
// ===========================================================================
TEST(purgar_reestructura_igual_que_borrar_uno_a_uno) {
  // purgar {50, 30, 65} debe dejar el mismo árbol que borrarlos uno a uno.
  Col c, ref;
  crear(c);
  construir(ref, S);
  for (size_t k = 0; k < S.size(); ++k) {
    bool viejo = S[k] == "50" || S[k] == "30" || S[k] == "65";
    anyadir(c, I(S[k], "T", viejo ? F(2020, 1, 1) : F(2026, 1, 1)));
  }
  purgar(F(2021, 1, 1), c);
  borrar("50", ref);
  borrar("30", ref);
  borrar("65", ref);
  CHECK_EQ(tamanyo(c), 7);
  CHECK_EQ(pre(c), pre(ref));
  CHECK_EQ(pre(c), string("45,20,40,35,70,60,80"));
}

TEST(purgar_es_estrictamente_anterior) {
  Col c;
  construirFechado(c);
  purgar(F(2026, 1, 7), c); // borra 20 (día 4) y 30 (día 6); 35 (día 7) no
  CHECK_EQ(tamanyo(c), 8);
  CHECK(esta("35", c));
  CHECK(!esta("20", c) && !esta("30", c));
  CHECK_EQ(inorden(c), string("35,40,45,50,60,65,70,80"));
}

TEST(purgar_nada_y_todo) {
  Col c;
  construirFechado(c);
  purgar(F(2000, 1, 1), c);
  CHECK_EQ(tamanyo(c), 10);
  purgar(F(2100, 1, 1), c);
  CHECK(esVacia(c));
  CHECK_EQ(post(c), string(""));
}

// ===========================================================================
// Iterador
// ===========================================================================
TEST(iterador_recorre_en_orden_y_cuenta_todos) {
  Col c;
  construir(c, S);
  int n = 0;
  string ant;
  iniciarIterador(c);
  while (existeSiguiente(c)) {
    string id = identificador(siguiente(c));
    if (n > 0) CHECK(ant < id);
    ant = id;
    ++n;
    avanza(c);
  }
  CHECK_EQ(n, tamanyo(c));
}

TEST(iterador_siguiente_no_avanza) {
  Col c;
  construir(c, {"b", "a"});
  iniciarIterador(c);
  CHECK_EQ(identificador(siguiente(c)), string("a"));
  CHECK_EQ(identificador(siguiente(c)), string("a"));
  avanza(c);
  CHECK_EQ(identificador(siguiente(c)), string("b"));
  avanza(c);
  CHECK(!existeSiguiente(c));
}

TEST(iterador_reiniciar_a_mitad) {
  Col c;
  construir(c, S);
  iniciarIterador(c);
  avanza(c);
  avanza(c);
  avanza(c);
  CHECK_EQ(identificador(siguiente(c)), string("40"));
  iniciarIterador(c); // debe volver a empezar (y vaciar la pila anterior)
  CHECK_EQ(identificador(siguiente(c)), string("20"));
  CHECK_EQ(inorden(c), string("20,30,35,40,45,50,60,65,70,80"));
}

TEST(iterador_reiniciar_tras_modificar) {
  Col c;
  construir(c, S);
  CHECK_EQ(inorden(c), string("20,30,35,40,45,50,60,65,70,80"));
  borrar("50", c);
  anyadir(c, I("55"));
  CHECK_EQ(inorden(c), string("20,30,35,40,45,55,60,65,70,80"));
  zanjarTema("T", c);
  CHECK_EQ(inorden(c), string(""));
}

TEST(iterador_un_elemento) {
  Col c;
  construir(c, {"x"});
  iniciarIterador(c);
  CHECK(existeSiguiente(c));
  CHECK_EQ(identificador(siguiente(c)), string("x"));
  avanza(c);
  CHECK(!existeSiguiente(c));
}

TEST(iterador_arboles_degenerados) {
  vector<string> asc, desc;
  for (int k = 0; k < 300; ++k) {
    char b[16];
    snprintf(b, sizeof b, "%04d", k);
    asc.push_back(b);
  }
  desc.assign(asc.rbegin(), asc.rend());
  string esperado;
  for (size_t k = 0; k < asc.size(); ++k) esperado += (k ? "," : "") + asc[k];
  Col a, d;
  construir(a, asc);
  construir(d, desc);
  CHECK_EQ(inorden(a), esperado);
  CHECK_EQ(inorden(d), esperado);
}

TEST(iterador_devuelve_copia) {
  Col c;
  crear(c);
  anyadir(c, I("x", "T", F(2026, 1, 1), 1));
  iniciarIterador(c);
  Item r = siguiente(c);
  r.v = 42;
  CHECK_EQ(obtenerITF("x", c).v, 1);
}

// ===========================================================================
// Genericidad: coleccionITF<anuncio>
// ===========================================================================
static anuncio A(const string &id, const string &cat, Fecha p) {
  anuncio a;
  crearAnuncio(a, id, "tit " + id, "desc " + id, cat, p, F(2027, 1, 1));
  return a;
}

TEST(coleccion_de_anuncios) {
  coleccionITF<anuncio> c;
  crear(c);
  CHECK(anyadir(c, A("ID2", "Venta", F(2026, 3, 1))));
  CHECK(anyadir(c, A("ID1", "Compra", F(2026, 1, 1))));
  CHECK(anyadir(c, A("ID3", "Venta", F(2026, 2, 1))));
  CHECK(!anyadir(c, A("ID1", "Otra", F(2026, 1, 1))));
  CHECK_EQ(tamanyo(c), 3);
  CHECK_EQ(suTitulo(obtenerITF("ID3", c)), string("tit ID3"));
  CHECK_EQ(delTema("Venta", ":::", c), string("ID2:::ID3"));
  CHECK_EQ(obsoletos(F(2026, 2, 15), ":::", c), string("ID1:::ID3"));
  actualizar(c, A("ID1", "Venta", F(2026, 1, 1)));
  CHECK_EQ(suCategoria(obtenerITF("ID1", c)), string("Venta"));
  zanjarTema("Venta", c);
  CHECK(esVacia(c));
}

// ===========================================================================
// TAD anuncio
// ===========================================================================
TEST(anuncio_crear_y_consultar) {
  anuncio a;
  crearAnuncio(a, "ID", "Tit", "Desc", "Cat", F(2026, 1, 2), F(2026, 3, 4));
  CHECK_EQ(suIdentificador(a), string("ID"));
  CHECK_EQ(suTitulo(a), string("Tit"));
  CHECK_EQ(suDescripcion(a), string("Desc"));
  CHECK_EQ(suCategoria(a), string("Cat"));
  CHECK(iguales(suPublicacion(a), F(2026, 1, 2)));
  CHECK(iguales(suFinalizacion(a), F(2026, 3, 4)));
}

TEST(anuncio_cambiar_devuelve_copia_modificada) {
  anuncio a, b;
  crearAnuncio(a, "ID", "Tit", "Desc", "Cat", F(2026, 1, 2), F(2026, 3, 4));
  b = cambiarTitulo(a, "T2");
  CHECK_EQ(suTitulo(b), string("T2"));
  CHECK_EQ(suTitulo(a), string("Tit"));
  CHECK_EQ(suIdentificador(b), string("ID"));
  CHECK_EQ(suDescripcion(b), string("Desc"));
  b = cambiarDescripcion(a, "D2");
  CHECK_EQ(suDescripcion(b), string("D2"));
  CHECK_EQ(suTitulo(b), string("Tit"));
  b = cambiarCategoria(a, "C2");
  CHECK_EQ(suCategoria(b), string("C2"));
  CHECK_EQ(suCategoria(a), string("Cat"));
  CHECK(iguales(suPublicacion(b), F(2026, 1, 2)));
  CHECK(iguales(suFinalizacion(b), F(2026, 3, 4)));
}

TEST(anuncio_campos_con_espacios_y_simbolos) {
  anuncio a;
  string raro = "  :::  ;;; -de-> --- [ ] ( ) ñ á  ";
  crearAnuncio(a, raro, raro, raro, raro, F(2026, 1, 2), F(2026, 3, 4));
  CHECK_EQ(suIdentificador(a), raro);
  CHECK_EQ(suCategoria(a), raro);
}

// ===========================================================================
// TAD fecha (código de la asignatura: solo lo que usa la práctica)
// ===========================================================================
TEST(fecha_comparaciones) {
  CHECK(anterior(F(2026, 1, 1), F(2026, 1, 2)));
  CHECK(!anterior(F(2026, 1, 2), F(2026, 1, 2)));
  CHECK(!anterior(F(2026, 1, 3), F(2026, 1, 2)));
  CHECK(anterior(F(2025, 12, 31), F(2026, 1, 1)));
  CHECK(anterior(F(2026, 1, 31), F(2026, 2, 1)));
  CHECK(posterior(F(2027, 1, 1), F(2026, 12, 31)));
  CHECK(iguales(F(2026, 5, 5), F(2026, 5, 5)));
}

TEST(fecha_validez) {
  Fecha f;
  bool err;
  crear(29, 2, 2024, f, err);
  CHECK(!err);
  crear(29, 2, 2026, f, err);
  CHECK(err);
  crear(31, 4, 2026, f, err);
  CHECK(err);
  crear(1, 1, 1582, f, err);
  CHECK(err);
  crear(29, 2, 2000, f, err);
  CHECK(!err);
  crear(29, 2, 1900, f, err);
  CHECK(err);
}

// ===========================================================================
// Fuzz con modelo: std::map como referencia de contenido y comprobación de
// que pre-orden y post-orden corresponden a un ABB válido y al MISMO árbol.
// ===========================================================================

// Reconstruye un ABB a partir de su post-orden. Devuelve false si la
// secuencia no es el post-orden de ningún ABB. Rellena 'preorden'.
static bool postAPre(const vector<string> &po, size_t &i, const string *min,
                     const string *max, vector<string> &preorden) {
  // Se procesa de derecha a izquierda: raíz, subárbol derecho, izquierdo.
  if (i == 0) return true;
  const string &k = po[i - 1];
  if ((min && !(*min < k)) || (max && !(k < *max))) return true;
  --i;
  vector<string> der, izq;
  if (!postAPre(po, i, &k, max, der)) return false;
  if (!postAPre(po, i, min, &k, izq)) return false;
  preorden.push_back(k);
  preorden.insert(preorden.end(), izq.begin(), izq.end());
  preorden.insert(preorden.end(), der.begin(), der.end());
  return true;
}

static vector<string> trocear(const string &s, char sep) {
  vector<string> r;
  if (s.empty()) return r;
  string cur;
  for (char ch : s) {
    if (ch == sep) {
      r.push_back(cur);
      cur.clear();
    } else {
      cur += ch;
    }
  }
  r.push_back(cur);
  return r;
}

TEST(fuzz_modelo_e_invariantes_ABB) {
  const char *temas[] = {"A", "B", "C", "a"};
  const int SEMILLAS = 60;
  for (int semilla = 1; semilla <= SEMILLAS; ++semilla) {
    mt19937 g(semilla);
    int rango = (semilla % 3 == 0) ? 15 : (semilla % 3 == 1 ? 60 : 400);
    bool ordenado = semilla % 7 == 0;
    Col c;
    crear(c);
    map<string, Item> m;
    int secuencia = 0;
    for (int paso = 0; paso < 400; ++paso) {
      string ctx = "semilla " + to_string(semilla) + " paso " + to_string(paso);
      char b[16];
      int n = ordenado ? secuencia++ : (int)(g() % rango);
      snprintf(b, sizeof b, "K%03d", n);
      string id = b;
      Item it = I(id, temas[g() % 4], F(2026, 1 + g() % 12, 1 + g() % 28),
                  (int)(g() % 1000));
      int op = g() % 100;
      if (op < 40) {
        bool esperado = m.find(id) == m.end();
        CHECK_EQ_CTX(anyadir(c, it), esperado, ctx);
        if (esperado) m[id] = it;
      } else if (op < 50) {
        actualizar(c, it);
        if (m.count(id)) m[id] = it;
      } else if (op < 68) {
        borrar(id, c);
        m.erase(id);
      } else if (op < 71) {
        string t = temas[g() % 4];
        zanjarTema(t, c);
        for (auto p = m.begin(); p != m.end();)
          p = p->second.tem == t ? m.erase(p) : next(p);
      } else if (op < 74) {
        Fecha f = F(2026, 1 + g() % 12, 1 + g() % 28);
        purgar(f, c);
        for (auto p = m.begin(); p != m.end();)
          p = anterior(p->second.f, f) ? m.erase(p) : next(p);
      } else {
        CHECK_EQ_CTX(esta(id, c), m.count(id) == 1, ctx);
        if (m.count(id)) CHECK_EQ_CTX(obtenerITF(id, c).v, m[id].v, ctx);
      }
      CHECK_EQ_CTX(tamanyo(c), (int)m.size(), ctx);
      CHECK_EQ_CTX(esVacia(c), m.empty(), ctx);

      if (paso % 10 != 9) continue;

      // Contenido y orden del iterador.
      string esperadoIn;
      for (auto &p : m) esperadoIn += (esperadoIn.empty() ? "" : ",") + p.first;
      CHECK_EQ_CTX(inorden(c), esperadoIn, ctx);

      // Post-orden completo => debe ser un ABB válido con las mismas claves.
      vector<string> po = trocear(obsoletos(F(2100, 1, 1), ",", c), ',');
      vector<string> preRec;
      size_t i = po.size();
      bool valido = postAPre(po, i, nullptr, nullptr, preRec) && i == 0 &&
                    preRec.size() == po.size();
      CHECK_EQ_CTX(valido, true, ctx + " (post-orden no es de un ABB)");
      vector<string> ordPo = po;
      sort(ordPo.begin(), ordPo.end());
      vector<string> claves;
      for (auto &p : m) claves.push_back(p.first);
      CHECK_EQ_CTX(ordPo == claves, true, ctx + " (claves del post-orden)");
      if (!valido) continue;

      // Cada delTema debe ser el pre-orden del MISMO árbol filtrado por tema.
      for (const char *t : temas) {
        string esp;
        for (auto &k : preRec)
          if (m[k].tem == t) esp += (esp.empty() ? "" : ",") + k;
        CHECK_EQ_CTX(delTema(t, ",", c), esp, ctx + " delTema " + t);
        bool hay = false;
        for (auto &p : m) hay = hay || p.second.tem == t;
        CHECK_EQ_CTX(existeTema(t, c), hay, ctx);
      }
      // obsoletos con una fecha intermedia = post-orden filtrado.
      Fecha f = F(2026, 1 + g() % 12, 1 + g() % 28);
      string esp;
      for (auto &k : po)
        if (anterior(m[k].f, f)) esp += (esp.empty() ? "" : ",") + k;
      CHECK_EQ_CTX(obsoletos(f, ",", c), esp, ctx + " obsoletos");
    }
  }
}

// ===========================================================================
// Rendimiento / profundidad: árbol degenerado grande y árbol aleatorio grande
// ===========================================================================
TEST(rendimiento_arbol_degenerado_5000) {
  Col c;
  crear(c);
  const int N = 5000;
  for (int k = 0; k < N; ++k) {
    char b[16];
    snprintf(b, sizeof b, "%06d", k);
    CHECK(anyadir(c, I(b)));
  }
  CHECK_EQ(tamanyo(c), N);
  CHECK(esta("004999", c));
  CHECK_EQ((int)trocear(pre(c), ',').size(), N);
  CHECK_EQ((int)trocear(post(c), ',').size(), N);
  int n = 0;
  iniciarIterador(c);
  while (existeSiguiente(c)) {
    ++n;
    avanza(c);
  }
  CHECK_EQ(n, N);
  purgar(F(2100, 1, 1), c);
  CHECK(esVacia(c));
}

TEST(rendimiento_arbol_aleatorio_100000) {
  auto t0 = chrono::steady_clock::now();
  Col c;
  crear(c);
  mt19937 g(123);
  set<string> m;
  for (int k = 0; k < 100000; ++k) {
    string id = "K" + to_string(g() % 1000000);
    CHECK_EQ(anyadir(c, I(id)), m.insert(id).second);
  }
  for (int k = 0; k < 50000; ++k) {
    string id = "K" + to_string(g() % 1000000);
    CHECK_EQ(esta(id, c), m.count(id) == 1);
  }
  zanjarTema("T", c);
  CHECK(esVacia(c));
  double s = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
  // Con un ABB aleatorio esto tarda décimas de segundo; con una estructura
  // lineal tardaría minutos.
  CHECK(s < 20.0);
}

TF_MAIN()
