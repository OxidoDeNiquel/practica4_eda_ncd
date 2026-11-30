/*
 * Asignatura: Estructuras de Datos y Algoritmos (EDA)
 * Práctica 4: Programación de TAD genérico arborescente en C++
 *
 * Autores: Carla Burdaspar, Ivan Deza y Níobe Clavería
 * NIP: 895743, 837603, 869412
 */

#include "anuncio.hpp"

// Implementación del parámetro formal ITF para coleccionITF<anuncio>
// Devuelve el identificador único del anuncio e.
string identificador(const anuncio &e) { return suIdentificador(e); }
// Devuelve el tema (categoría) del anuncio e.
string tema(const anuncio &e) { return suCategoria(e); }
// Devuelve la fecha asociada al anuncio e (fecha de publicación).
Fecha fecha(const anuncio &e) { return suPublicacion(e); }

#include "coleccionITF.hpp"
#include "fecha.hpp"
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

// Lee una línea del fichero de entrada y elimina un posible '\r' final (CRLF).
bool leerLinea(ifstream &f, string &s) {
  if (!getline(f, s)) {
    return false;
  }
  if (!s.empty() && s.back() == '\r') {
    s.pop_back();
  }
  return true;
}

// Convierte una cadena con formato "aaaa-mm-dd" en un dato de tipo Fecha.
Fecha cadenaAFecha(const string &s) {
  int a = stoi(s.substr(0, 4));
  int m = stoi(s.substr(5, 2));
  int d = stoi(s.substr(8, 2));
  Fecha f;
  bool error;
  crear(d, m, a, f, error);
  return f;
}

// Convierte un dato de tipo Fecha en una cadena con formato "aaaa-mm-dd".
string fechaACadena(const Fecha &f) {
  string sd = to_string(dia(f));
  string sm = to_string(mes(f));
  string sa = to_string(anyo(f));
  if (sd.size() < 2) sd = "0" + sd;
  if (sm.size() < 2) sm = "0" + sm;
  return sa + "-" + sm + "-" + sd;
}

// Códigos de las instrucciones admitidas en el fichero entrada.txt.
enum Orden {
  ORD_A, ORD_C, ORD_O, ORD_E, ORD_EC,
  ORD_B, ORD_BC, ORD_P, ORD_LO, ORD_LC, ORD_LT, ORD_DESCONOCIDA
};

// Traduce la cadena de instrucción leída del fichero a su valor enum Orden.
Orden codificarOrden(const string &inst) {
  if (inst == "A") return ORD_A;
  if (inst == "C") return ORD_C;
  if (inst == "O") return ORD_O;
  if (inst == "E") return ORD_E;
  if (inst == "EC") return ORD_EC;
  if (inst == "B") return ORD_B;
  if (inst == "BC") return ORD_BC;
  if (inst == "P") return ORD_P;
  if (inst == "LO") return ORD_LO;
  if (inst == "LC") return ORD_LC;
  if (inst == "LT") return ORD_LT;
  return ORD_DESCONOCIDA;
}

// Programa de prueba: lee órdenes sobre una colección de anuncios desde
// "entrada.txt" y escribe los resultados en "salida.txt".
int main() {
  ifstream f("entrada.txt");
  ofstream sal("salida.txt");

  if (!f.is_open() || !sal.is_open()) {
    return 1;
  }

  coleccionITF<anuncio> col;
  crear(col);

  string instruccion;

  while (leerLinea(f, instruccion)) {
    while (!instruccion.empty() && instruccion.back() == ' ')
      instruccion.pop_back();

    switch (codificarOrden(instruccion)) {
      case ORD_A: {
        // Añadir un nuevo anuncio a la colección
        string id, titulo, descripcion, categoria, strPubli, strFin;
        leerLinea(f, id);
        leerLinea(f, titulo);
        leerLinea(f, descripcion);
        leerLinea(f, categoria);
        leerLinea(f, strPubli);
        leerLinea(f, strFin);

        Fecha fPubli = cadenaAFecha(strPubli);
        Fecha fFin = cadenaAFecha(strFin);

        anuncio a;
        crearAnuncio(a, id, titulo, descripcion, categoria, fPubli, fFin);
        if (anyadir(col, a)) {
          sal << "INTRODUCIDO: " << id << ":::" << titulo << ":::" << categoria
              << ":::" << descripcion << ":::" << strPubli << ":::" << strFin << endl;
        } else {
          sal << "NO INTRODUCIDO: " << id << ":::" << titulo << ":::" << categoria
              << ":::" << descripcion << ":::" << strPubli << ":::" << strFin << endl;
        }
        break;
      }

      case ORD_C: {
        // Cambiar los datos de un anuncio existente en la colección
        string id, titulo, descripcion, categoria, strPubli, strFin;
        leerLinea(f, id);
        leerLinea(f, titulo);
        leerLinea(f, descripcion);
        leerLinea(f, categoria);
        leerLinea(f, strPubli);
        leerLinea(f, strFin);

        Fecha fPubli = cadenaAFecha(strPubli);
        Fecha fFin = cadenaAFecha(strFin);

        if (esta(id, col)) {
          anuncio a;
          crearAnuncio(a, id, titulo, descripcion, categoria, fPubli, fFin);
          actualizar(col, a);

          sal << "CAMBIADO: " << id << ":::" << titulo << ":::" << categoria
              << ":::" << descripcion << ":::" << strPubli << ":::" << strFin << endl;
        } else {
          sal << "NO CAMBIADO: " << id << endl;
        }

        break;
      }

      case ORD_O: {
        // Obtener toda la información del anuncio con identificador id
        string id;
        leerLinea(f, id);

        if (esta(id, col)) {
          anuncio a = obtenerITF(id, col);
          sal << "LOCALIZADO: " << suIdentificador(a)
              << ":::" << suTitulo(a)
              << ":::" << suCategoria(a)
              << ":::" << suDescripcion(a)
              << ":::" << fechaACadena(suPublicacion(a))
              << ":::" << fechaACadena(suFinalizacion(a))
              << endl;
        } else {
          sal << "NO LOCALIZADO: " << id << endl;
        }

        break;
      }

      case ORD_E: {
        // Comprobar si existe algún anuncio con identificador id
        string id;
        leerLinea(f, id);

        if (esta(id, col)) {
          sal << "EXISTENTE: " << id << endl;
        } else {
          sal << "DESCONOCIDO: " << id << endl;
        }

        break;
      }

      case ORD_EC: {
        // Comprobar si existe algún anuncio con la categoría dada
        string categoria;
        leerLinea(f, categoria);

        if (existeTema(categoria, col)) {
          sal << "CATEGORIA CONOCIDA: " << categoria << endl;
        } else {
          sal << "CATEGORIA DESCONOCIDA: " << categoria << endl;
        }
        break;
      }

      case ORD_B: {
        // Borrar el anuncio con identificador id
        string id;
        leerLinea(f, id);

        if (esta(id, col)) {
          borrar(id, col);
          sal << "BORRADO: " << id << endl;
        } else {
          sal << "NO BORRADO: " << id << endl;
        }
        break;
      }

      case ORD_BC: {
        // Borrar todos los anuncios de una categoría dada
        string categoria;
        leerLinea(f, categoria);

        int tamAntes = tamanyo(col);
        zanjarTema(categoria, col);

        if (tamanyo(col) < tamAntes) {
          sal << "ELIMINADOS: " << categoria << endl;
        } else {
          sal << "NO ELIMINADOS: " << categoria << endl;
        }
        break;
      }

      case ORD_P: {
        // Purgar todos los anuncios con publicación estrictamente anterior a fLimite
        string strFecha;
        leerLinea(f, strFecha);
        Fecha fLimite = cadenaAFecha(strFecha);

        int tamAntes = tamanyo(col);
        purgar(fLimite, col);

        if (tamanyo(col) < tamAntes) {
          sal << "PURGADOS: " << strFecha << endl;
        } else {
          sal << "NO PURGADOS: " << strFecha << endl;
        }
        break;
      }

      case ORD_LO: {
        // Listar identificadores de anuncios con publicación anterior a fLimite
        string strFecha;
        leerLinea(f, strFecha);
        Fecha fLimite = cadenaAFecha(strFecha);

        sal << "ANTERIORES A: " << strFecha << " --- "
            << obsoletos(fLimite, ":::", col) << " --- " << endl;
        break;
      }

      case ORD_LC: {
        // Listar identificadores de anuncios de la categoría dada
        string categoria;
        leerLinea(f, categoria);

        sal << "DE CATEGORIA: " << categoria << " --- "
            << delTema(categoria, ":::", col) << " --- " << endl;
        break;
      }

      case ORD_LT: {
        // Listar todos los anuncios de la colección usando el iterador
        sal << "-----LISTADO: " << tamanyo(col) << endl;

        // Colocamos el iterador en el primer nodo
        iniciarIterador(col);

        // Mientras queden anuncios...
        while (existeSiguiente(col)) {
          // a = anuncio actual
          anuncio a = siguiente(col);

          // Escribimos los datos del anuncio
          sal << "[ " << suIdentificador(a)
              << " -de-> " << suCategoria(a)
              << " ;;; " << suTitulo(a)
              << " ] (" << fechaACadena(suPublicacion(a))
              << ") --- " << suDescripcion(a)
              << " --- (" << fechaACadena(suFinalizacion(a))
              << ")" << endl;

          // Siguiente anuncio...
          avanza(col);
        }

        // Final de listado
        sal << "-----" << endl;

        break;
      }

      default:
        break;
    }
  }

  f.close();
  sal.close();
  return 0;
}
