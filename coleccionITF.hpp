/*
 * Asignatura: Estructuras de Datos y Algoritmos (EDA)
 * Práctica 4: Programación de TAD genérico arborescente en C++
 *
 * Autores: Carla Burdaspar, Ivan Deza y Níobe Clavería
 * NIP: 895743, 837603, 869412
 */

#ifndef COLECCIONITF_HPP
#define COLECCIONITF_HPP

#include "fecha.hpp"
#include "pila.hpp"
#include <cstddef>
#include <iostream>
#include <string>

using namespace std;

// Pre-declaración del TAD genérico coleccionITF
// Los valores del TAD representan colecciones de datos T (ITF) con
// identificadores no repetidos.
// Se requiere que el género T tenga definidas las operaciones:
//   string identificador(const T &i);
//   string tema(const T &i);
//   Fecha fecha(const T &i);
template <typename T> struct coleccionITF;

// Inicializa c como una colección de ITF vacía, sin ítems.
template <typename T> void crear(coleccionITF<T> &c);

// Devuelve verdad si y sólo si c no contiene ningún ítem.
template <typename T> bool esVacia(const coleccionITF<T> &c);

// Devuelve el número de ítems que hay en la colección c.
template <typename T> int tamanyo(const coleccionITF<T> &c);

// Si en c no hay ningún ítem con identificador igual al de i, añade el ítem i
// a la colección c y devuelve true. En caso contrario, deja c igual y devuelve
// false.
template <typename T> bool anyadir(coleccionITF<T> &c, const T &i);

// Si en c no hay ningún ítem con identificador igual al de i, deja c igual.
// En caso contrario, sustituye en c el ítem con identificador igual al de i por
// i.
template <typename T> void actualizar(coleccionITF<T> &c, const T &i);

// Borra del árbol de raíz apuntada por p el nodo con el máximo identificador
// (el situado más a la derecha) y devuelve su ítem en d. El hijo izquierdo
// del nodo borrado ocupa su lugar, por lo que se mantiene la propiedad de ABB.
// Precondición: p != nullptr.
template <typename T> void borrarMax(typename coleccionITF<T>::Nodo *&p, T &d);

// Elimina del árbol el nodo apuntado por p (p != nullptr), manteniendo la
// propiedad de ABB: si no tiene hijo izquierdo, p pasa a apuntar a su hijo
// derecho; si lo tiene, el dato del nodo se sustituye por el máximo de su
// subárbol izquierdo, que se borra de ese subárbol.
template <typename T> void borrarNodo(typename coleccionITF<T>::Nodo *&p);

// Si en el árbol de raíz apuntada por p hay un ítem con identificador ident,
// lo borra (manteniendo la propiedad de ABB) y devuelve borrado = verdad.
// En caso contrario, el árbol no se modifica y devuelve borrado = falso.
template <typename T> void borrarRec(const string &ident, typename coleccionITF<T>::Nodo *&p, bool &borrado);


// Si en c hay algún ítem con identificador igual a ident, lo borra de c.
// En caso contrario, deja c igual.
template <typename T> void borrar(const string &ident, coleccionITF<T> &c);

// Busca ident en el ABB bajando por la izquierda si es menor y por la derecha si es mayor.
template <typename T> bool esta(const string &ident, const coleccionITF<T> &c);

// Busca ident en el ABB igual que esta() y devuelve el ítem encontrado.
// Parcial: se supone que ident está en c (si no, act sería nullptr).
template <typename T> T obtenerITF(const string &ident, const coleccionITF<T> &c);

// Devuelve la cadena resultante de concatenar los identificadores de todos los
// ítems que hay en c con fecha estrictamente anterior a f, y separados entre sí
// por la cadena separador.
template <typename T> string obsoletos(const Fecha &f, const string &separador,
                 const coleccionITF<T> &c);

// Recorre en post-orden el árbol de raíz apuntada por p y añade a resultado
// (separados por separador) los identificadores de los ítems con fecha
// estrictamente anterior a f. esPrimero indica si todavía no se ha añadido
// ningún identificador (no se usa resultado == "" porque un identificador
// puede ser la cadena vacía).
template <typename T> void obsoletosRec(const Fecha &f, const string &separador,
                  typename coleccionITF<T>::Nodo *p, string &resultado,
                  bool &esPrimero);

// Elimina de c todos los ítems con fecha estrictamente anterior a f.
template <typename T> void purgar(const Fecha &f, coleccionITF<T> &c);

// Recorre en post-orden el árbol de raíz apuntada por p y elimina de él todos
// los ítems con fecha estrictamente anterior a f. En borrados se suma el
// número de ítems eliminados.
template <typename T> void purgarRec(const Fecha &f, typename coleccionITF<T>::Nodo *&p,
                                     int &borrados);

// Devuelve verdad si y sólo si en c hay algún ítem i cuyo tema es igual a t.
template <typename T> bool existeTema(const string &t, const coleccionITF<T> &c);

// Devuelve verdad si y sólo si en el árbol de raíz apuntada por p hay algún
// ítem cuyo tema es igual a t.
template <typename T> bool existeTemaRec(const string &t, typename coleccionITF<T>::Nodo *p);

// Devuelve la cadena resultante de concatenar los identificadores de todos los
// ítems que hay en c con tema igual a t, separados entre sí por la cadena
// separador.
template <typename T> string delTema(const string &t, const string &separador,
               const coleccionITF<T> &c);

// Recorre el ABB en preorden y concatena los identificadores
// de los ítems cuyo tema coincide con t.
template <typename T> void delTemaAux(const string &t, const string &separador,
              typename coleccionITF<T>::Nodo *p, string &resultado, bool &esPrimero);

// Elimina de c todos los ítems i cuyo tema es igual a t.
template <typename T> void zanjarTema(const string &t, coleccionITF<T> &c);

// Recorre en post-orden el árbol de raíz apuntada por p y elimina de él todos
// los ítems cuyo tema es igual a t. En borrados se suma el número de ítems
// eliminados.
template <typename T> void zanjarTemaRec(const string &t, typename coleccionITF<T>::Nodo *&p,
                                         int &borrados);

// Las siguientes operaciones constituyen un iterador que permite visitar los
// elementos de la colección de forma que siempre se visiten antes los elementos
// con identificador anterior (lexicográficamente menor) a los que se visitarán
// más tarde:

// Inicializa el iterador para recorrer los ítems de la colección c, de forma
// que el siguiente ítem a visitar sea el que tiene el identificador
// (lexicográficamente) menor.
template <typename T> void iniciarIterador(coleccionITF<T> &c);

// Devuelve verdad si queda algún ítem por visitar con el iterador de la
// colección c, devuelve falso si ya se ha visitado el último ítem.
template <typename T> bool existeSiguiente(const coleccionITF<T> &c);

// Devuelve el siguiente ítem a visitar con el iterador de la colección c.
// Parcial: la operación no está definida si no quedan ítems por visitar
// (no existeSiguiente(c)).
template <typename T> T siguiente(const coleccionITF<T> &c);

// Prepara el iterador de la colección c para que se pueda visitar el siguiente
// ítem, entendiendo por siguiente aquel ítem con (lexicográficamente) menor
// identificador de los todavía no visitados.
// Parcial: la operación no está definida si no quedan ítems por visitar
// (no existeSiguiente(c)).
template <typename T> void avanza(coleccionITF<T> &c);

// Declaración del TAD genérico coleccionITF
template <typename T> struct coleccionITF {
  friend void crear<T>(coleccionITF<T> &c);
  friend bool esVacia<T>(const coleccionITF<T> &c);
  friend int tamanyo<T>(const coleccionITF<T> &c);
  friend bool anyadir<T>(coleccionITF<T> &c, const T &i);
  friend void actualizar<T>(coleccionITF<T> &c, const T &i);
  friend void borrar<T>(const string &ident, coleccionITF<T> &c);
  friend bool esta<T>(const string &ident, const coleccionITF<T> &c);
  friend T obtenerITF<T>(const string &ident, const coleccionITF<T> &c);
  friend string obsoletos<T>(const Fecha &f, const string &separador,
                             const coleccionITF<T> &c);
  friend void purgar<T>(const Fecha &f, coleccionITF<T> &c);
  friend bool existeTema<T>(const string &t, const coleccionITF<T> &c);
  friend string delTema<T>(const string &t, const string &separador,
                           const coleccionITF<T> &c);
  friend void zanjarTema<T>(const string &t, coleccionITF<T> &c);
  friend void iniciarIterador<T>(coleccionITF<T> &c);
  friend bool existeSiguiente<T>(const coleccionITF<T> &c);
  friend T siguiente<T>(const coleccionITF<T> &c);
  friend void avanza<T>(coleccionITF<T> &c);

private:
  // Representación: árbol binario de búsqueda (ABB) en memoria dinámica,
  // ordenado por identificador y sin identificadores repetidos.
  struct Nodo {
    T dato;         // Ítem almacenado en el nodo
    Nodo *izq;      // Subárbol izquierdo: ítems con identificador menor que el de dato
    Nodo *der;      // Subárbol derecho: ítems con identificador mayor que el de dato
  };

  template <typename U> friend void borrarMax(typename coleccionITF<U>::Nodo *&p, U &d);
  template <typename U> friend void borrarRec(const string &ident, typename coleccionITF<U>::Nodo *&p, bool &borrado);
  template <typename U> friend void obsoletosRec(const Fecha &f, const string &separador,
                                                 typename coleccionITF<U>::Nodo *p, string &resultado,
                                                 bool &esPrimero);
  template <typename U> friend void delTemaAux(const string &t, const string &separador,
                                                typename coleccionITF<U>::Nodo *p, string &resultado, 
                                                bool &esPrimero);
  template <typename U> friend void borrarNodo(typename coleccionITF<U>::Nodo *&p);
  template <typename U> friend void purgarRec(const Fecha &f, typename coleccionITF<U>::Nodo *&p,
                                              int &borrados);
  template <typename U> friend bool existeTemaRec(const string &t, typename coleccionITF<U>::Nodo *p);
  template <typename U> friend void zanjarTemaRec(const string &t, typename coleccionITF<U>::Nodo *&p,
                                                  int &borrados);


  Nodo *raiz;       // Puntero a la raíz del ABB (nullptr si la colección está vacía)
  Pila<Nodo*> iter; // Pila del iterador: nodos pendientes de visitar en el
                    // recorrido in-orden (la cima es el siguiente a visitar)
  int total;        // Número total de ítems almacenados en la colección
};

// Implementación de las operaciones del TAD genérico coleccionITF

template <typename T> void crear(coleccionITF<T> &c) { 
  c.raiz = nullptr;           // Árbol vacío
  crearVacia(c.iter);         // Inicialización pila
  c.total = 0;                // Sin elementos
}

template <typename T> bool anyadir(coleccionITF<T> &c, const T &i) {
  string idNuevo = identificador(i);

  // Búsqueda desde la raíz
  typename coleccionITF<T>::Nodo *actual = c.raiz;  

  // Puntero para guardar el padre del nodo actual
  typename coleccionITF<T>::Nodo *padre = nullptr;

  // Posición en la que insertar el nuevo ítem
  while (actual != nullptr) {

    /* Si ya existe un ítem con ese identificador,
      no se inserta y se devuelve false. */
    if (identificador(actual->dato) == idNuevo) {
      return false;
    }

    // Guardamos el nodo actual 
    padre = actual;

    // Si el identificador es menor bajamos izq.
    if (idNuevo < identificador(actual->dato)) {
      actual = actual->izq;
    }
    // Si es mayor bajamos dcha.
    else {
      actual = actual->der;
    }
  }

  // Posición libre encontrada
  // Reservamos memoria para el nuevo nodo
  typename coleccionITF<T>::Nodo *nuevoNodo =
      new typename coleccionITF<T>::Nodo;

  // Inicializamos los campos del nuevo nodo
  nuevoNodo->dato = i;
  nuevoNodo->izq = nullptr;
  nuevoNodo->der = nullptr;

  // Árbol vacío
  if (padre == nullptr) {
    c.raiz = nuevoNodo;
  }
  // Insertamos como hijo izqdo
  else if (idNuevo < identificador(padre->dato)) {
    padre->izq = nuevoNodo;
  }
  // Insertamos como hijo dcho
  else {
    padre->der = nuevoNodo;
  }

  // Incrementamos núm. de ítems
  c.total++;

  return true;
}

template <typename T> void actualizar(coleccionITF<T> &c, const T &i) {
  typename coleccionITF<T>::Nodo *act = c.raiz;
  string idBuscado = identificador(i);

  // Búsqueda en el ABB: izquierda si es menor, derecha si es mayor
  while (act != nullptr && identificador(act->dato) != idBuscado) {
    if (idBuscado < identificador(act->dato)) {
      act = act->izq;
    } else {
      act = act->der;
    }
  }

  // Sustituir el dato si se ha encontrado el identificador buscado
  if (act != nullptr) {
    act->dato = i;
  }
}

template <typename T> void borrarMax(typename coleccionITF<T>::Nodo *&p, T &d){
  typename coleccionITF<T>::Nodo *aux;
  if(p->der == nullptr){
    d=p->dato;
    aux=p;
    p=p->izq;
    delete aux;
  }else{
    borrarMax<T>(p->der, d);
  }
}

template <typename T> void borrarRec(const string &ident, typename coleccionITF<T>::Nodo *&p, bool &borrado){
  if(p==nullptr){
    borrado=false;
  }else{
    if(ident < identificador(p->dato)){
      borrarRec<T>(ident, p->izq, borrado);
    }else if(ident > identificador(p->dato)){
      borrarRec<T>(ident, p->der, borrado);
    }else{
      // Encontrado: se elimina el nodo conservando la propiedad de ABB
      borrarNodo<T>(p);
      borrado=true;
    }
  }
}

template <typename T> void borrar(const string &ident, coleccionITF<T> &c) {
  bool borrado;
  borrarRec<T>(ident, c.raiz, borrado);
  if(borrado){
    c.total--;
  }
}

template <typename T> bool esta(const string &ident, const coleccionITF<T> &c) {
  typename coleccionITF<T>::Nodo *act = c.raiz;

  while(act!=nullptr && identificador(act->dato) != ident){
    if(ident<identificador(act->dato)){
      act=act->izq;
    }else{
      act=act->der;
    }
  }

  return (act!=nullptr);
}

template <typename T> T obtenerITF(const string &ident, const coleccionITF<T> &c) {
  typename coleccionITF<T>::Nodo *act = c.raiz;

  while(act!=nullptr && identificador(act->dato) != ident){
    if(ident<identificador(act->dato)){
      act=act->izq;
    }else{
      act=act->der;
    }
  }

  return act->dato;
}

template <typename T> string obsoletos(const Fecha &f, const string &separador,
                 const coleccionITF<T> &c) {
  string resultado = "";
  bool esPrimero = true;
  obsoletosRec<T>(f, separador, c.raiz, resultado, esPrimero);
  return resultado;
}

template <typename T>
void obsoletosRec(const Fecha &f, const string &separador,
                  typename coleccionITF<T>::Nodo *p, string &resultado,
                  bool &esPrimero){
  if(p!=nullptr){
    // Post-orden: subárbol izquierdo, subárbol derecho y, por último, la raíz
    obsoletosRec<T>(f, separador, p->izq, resultado, esPrimero);
    obsoletosRec<T>(f, separador, p->der, resultado, esPrimero);

    if(anterior(fecha(p->dato), f)){
      // Separador solo entre identificadores, nunca delante del primero
      if(!esPrimero){
        resultado += separador;
      }
      resultado += identificador(p->dato);
      esPrimero = false;
    }
  }
}

template <typename T> void borrarNodo(typename coleccionITF<T>::Nodo *&p) {
  typename coleccionITF<T>::Nodo *aux;
  if (p->izq == nullptr) {
    // Sin hijo izquierdo: el hijo derecho ocupa su lugar
    aux = p;
    p = p->der;
    delete aux;
  } else {
    // Con hijo izquierdo: se sustituye por el máximo de ese subárbol
    borrarMax<T>(p->izq, p->dato);
  }
}

template <typename T> void purgar(const Fecha &f, coleccionITF<T> &c) {
  int borrados = 0;
  purgarRec<T>(f, c.raiz, borrados);
  c.total -= borrados;
}

template <typename T> void purgarRec(const Fecha &f, typename coleccionITF<T>::Nodo *&p,
                                     int &borrados) {
  if (p != nullptr) {
    // Primero se purgan los subárboles; así, si el nodo actual se sustituye
    // por el máximo de su subárbol izquierdo, ese dato ya ha sido comprobado.
    purgarRec<T>(f, p->izq, borrados);
    purgarRec<T>(f, p->der, borrados);

    if (anterior(fecha(p->dato), f)) {
      borrarNodo<T>(p);
      borrados++;
    }
  }
}

template <typename T> void zanjarTema(const string &t, coleccionITF<T> &c) {
  int borrados = 0;
  zanjarTemaRec<T>(t, c.raiz, borrados);
  c.total -= borrados;
}

template <typename T> void zanjarTemaRec(const string &t, typename coleccionITF<T>::Nodo *&p,
                                         int &borrados) {
  if (p != nullptr) {
    // Post-orden: subárboles primero (ver purgarRec)
    zanjarTemaRec<T>(t, p->izq, borrados);
    zanjarTemaRec<T>(t, p->der, borrados);

    if (tema(p->dato) == t) {
      borrarNodo<T>(p);
      borrados++;
    }
  }
}

template <typename T> bool existeTema(const string &t, const coleccionITF<T> &c) {
  return existeTemaRec<T>(t, c.raiz);
}

template <typename T> bool existeTemaRec(const string &t, typename coleccionITF<T>::Nodo *p) {
  if (p == nullptr) {
    return false;
  }
  // Se detiene en cuanto encuentra un ítem con el tema buscado
  return tema(p->dato) == t || existeTemaRec<T>(t, p->izq) || existeTemaRec<T>(t, p->der);
}

template <typename T>
string delTema(const string &t, const string &separador,
               const coleccionITF<T> &c) {

  string resultado = "";
  bool esPrimero = true;

  // Iniciamos el recorrido en preorden desde la raíz.
  delTemaAux<T>(t, separador, c.raiz, resultado, esPrimero);

  return resultado;
}

template <typename T> void delTemaAux(const string &t, const string &separador,
                    typename coleccionITF<T>::Nodo *p,
                    string &resultado, bool &esPrimero) {

  if (p != nullptr) {

    // RAÍZ: comprobamos si coincide el tema.
    if (tema(p->dato) == t) {

      // Añadimos separador si no es el primer ítem.
      if (!esPrimero) {
        resultado += separador;
      }

      // Concatenamos el identificador.
      resultado += identificador(p->dato);
      esPrimero = false;
    }

    // IZQUIERDA: recorremos el subárbol izquierdo.
    delTemaAux<T>(t, separador, p->izq, resultado, esPrimero);

    // DERECHA: recorremos el subárbol derecho.
    delTemaAux<T>(t, separador, p->der, resultado, esPrimero);
  }
}

template <typename T> bool esVacia(const coleccionITF<T> &c) {
  return c.total == 0;
}

template <typename T> int tamanyo(const coleccionITF<T> &c) { return c.total; }


template <typename T> void iniciarIterador(coleccionITF<T> &c) {
  liberar(c.iter);                                // Vaciamos pila

  typename coleccionITF<T>::Nodo *actual = c.raiz;    // Comenzamos desde la raíz

  while (actual != nullptr) {                         // Rama izq. del ABB

    apilar(c.iter, actual);                       // Guardamos nodo actual

    actual = actual->izq;                             // Avanzamos
  }
}

template <typename T> bool existeSiguiente(const coleccionITF<T> &c) {
  return !esVacia(c.iter);
}

template <typename T> T siguiente(const coleccionITF<T> &c) {
  typename coleccionITF<T>::Nodo *aux;
  bool error;

  cima(c.iter, aux, error);

  return aux->dato;
}

template <typename T> void avanza(coleccionITF<T> &c) {
  typename coleccionITF<T>::Nodo *aux;
  bool error;

  cima(c.iter, aux, error);
  desapilar(c.iter);
  aux=aux->der;

  while(aux!=nullptr){
    apilar(c.iter, aux);
    aux=aux->izq;
  }
}

#endif
