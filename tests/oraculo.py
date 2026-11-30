#!/usr/bin/env python3
"""
Oráculo de referencia para la Práctica 4 de EDA.

Implementación independiente (escrita a partir del enunciado de las prácticas
3 y 4, no a partir del código C++) del programa de prueba completo: lee un
"entrada.txt" y produce exactamente el "salida.txt" esperado.

La colección se modela como un árbol binario de búsqueda (ABB) ordenado por
identificador, porque el enunciado de la P4 obliga a que:
  * "LC" (delTema) liste los identificadores en PRE-ORDEN del árbol.
  * "LO" (obsoletos) liste los identificadores en POST-ORDEN del árbol.
y por tanto la forma del árbol es observable en la salida.

Política de borrado (la vista en clase, operación borrarMax): un nodo con dos
hijos se sustituye por el MÁXIMO de su subárbol izquierdo. Con esta política
la forma final tras borrar un conjunto de nodos no depende del orden en que
se borren, así que purgar/zanjarTema se modelan como borrados sucesivos.

Uso:
    python3 oraculo.py entrada.txt > salida_esperada.txt
"""

import sys


class Nodo:
    __slots__ = ("clave", "dato", "izq", "der")

    def __init__(self, clave, dato):
        self.clave = clave
        self.dato = dato
        self.izq = None
        self.der = None


def _clave(s):
    # El orden lexicográfico de std::string compara bytes (char con signo o
    # sin él da igual para el orden relativo de bytes ASCII; para UTF-8 los
    # bytes >= 0x80 se comparan como unsigned char en char_traits<char>).
    return s.encode("utf-8", "surrogateescape")


class ABB:
    def __init__(self):
        self.raiz = None
        self.total = 0

    # --- búsqueda -----------------------------------------------------------
    def buscar(self, ident):
        k = _clave(ident)
        p = self.raiz
        while p is not None and p.clave != k:
            p = p.izq if k < p.clave else p.der
        return p

    # --- inserción ----------------------------------------------------------
    def anyadir(self, ident, dato):
        k = _clave(ident)
        if self.raiz is None:
            self.raiz = Nodo(k, dato)
            self.total += 1
            return True
        p = self.raiz
        while True:
            if k == p.clave:
                return False
            if k < p.clave:
                if p.izq is None:
                    p.izq = Nodo(k, dato)
                    break
                p = p.izq
            else:
                if p.der is None:
                    p.der = Nodo(k, dato)
                    break
                p = p.der
        self.total += 1
        return True

    # --- borrado ------------------------------------------------------------
    @staticmethod
    def _quitar_max(p):
        """Devuelve (nuevo subárbol, (clave, dato) del máximo)."""
        if p.der is None:
            return p.izq, (p.clave, p.dato)
        p.der, m = ABB._quitar_max(p.der)
        return p, m

    @staticmethod
    def _quitar_nodo(p):
        if p.izq is None:
            return p.der
        p.izq, (p.clave, p.dato) = ABB._quitar_max(p.izq)
        return p

    def borrar(self, ident):
        k = _clave(ident)
        padre, lado, p = None, None, self.raiz
        while p is not None and p.clave != k:
            padre, lado = p, ("izq" if k < p.clave else "der")
            p = p.izq if k < p.clave else p.der
        if p is None:
            return False
        nuevo = self._quitar_nodo(p)
        if padre is None:
            self.raiz = nuevo
        else:
            setattr(padre, lado, nuevo)
        self.total -= 1
        return True

    def borrar_si(self, pred):
        """Borra todos los ítems que cumplen pred; devuelve cuántos."""
        victimas = [n.clave for n in self.inorden() if pred(n.dato)]
        for k in victimas:
            self.borrar(k.decode("utf-8", "surrogateescape"))
        return len(victimas)

    # --- recorridos (iterativos: el árbol puede degenerar en lista) ---------
    def inorden(self):
        res, pila, p = [], [], self.raiz
        while pila or p is not None:
            while p is not None:
                pila.append(p)
                p = p.izq
            p = pila.pop()
            res.append(p)
            p = p.der
        return res

    def preorden(self):
        res, pila = [], ([self.raiz] if self.raiz else [])
        while pila:
            p = pila.pop()
            res.append(p)
            if p.der:
                pila.append(p.der)
            if p.izq:
                pila.append(p.izq)
        return res

    def postorden(self):
        res, pila = [], ([self.raiz] if self.raiz else [])
        while pila:
            p = pila.pop()
            res.append(p)
            if p.izq:
                pila.append(p.izq)
            if p.der:
                pila.append(p.der)
        res.reverse()
        return res


def fecha_tupla(s):
    return (int(s[0:4]), int(s[5:7]), int(s[8:10]))


def fecha_cadena(t):
    return "%d-%02d-%02d" % t


def leer_lineas(contenido):
    """Emula std::getline + eliminación de '\\r' final."""
    lineas = contenido.split(b"\n")
    if lineas and lineas[-1] == b"":
        lineas.pop()
    res = []
    for l in lineas:
        if l.endswith(b"\r"):
            l = l[:-1]
        res.append(l.decode("utf-8", "surrogateescape"))
    return res


def ejecutar(contenido):
    lineas = leer_lineas(contenido)
    pos = 0

    def sig():
        nonlocal pos
        if pos < len(lineas):
            pos += 1
            return lineas[pos - 1]
        return ""

    col = ABB()
    out = []
    SEP = ":::"

    while pos < len(lineas):
        ins = sig().rstrip(" ")
        if ins in ("A", "C"):
            ident, tit, desc, cat, pub, fin = (sig() for _ in range(6))
            datos = SEP.join([ident, tit, cat, desc, pub, fin])
            # El anuncio almacena fechas, no cadenas: se normalizan al listar.
            anuncio = {"id": ident, "tit": tit, "desc": desc, "cat": cat,
                       "pub": fecha_tupla(pub), "fin": fecha_tupla(fin)}
            if ins == "A":
                ok = col.anyadir(ident, anuncio)
                out.append(("INTRODUCIDO: " if ok else "NO INTRODUCIDO: ") + datos)
            else:
                n = col.buscar(ident)
                if n is not None:
                    n.dato = anuncio
                    out.append("CAMBIADO: " + datos)
                else:
                    out.append("NO CAMBIADO: " + ident)
        elif ins == "O":
            ident = sig()
            n = col.buscar(ident)
            if n is None:
                out.append("NO LOCALIZADO: " + ident)
            else:
                a = n.dato
                out.append("LOCALIZADO: " + SEP.join(
                    [a["id"], a["tit"], a["cat"], a["desc"],
                     fecha_cadena(a["pub"]), fecha_cadena(a["fin"])]))
        elif ins == "E":
            ident = sig()
            out.append(("EXISTENTE: " if col.buscar(ident) else "DESCONOCIDO: ") + ident)
        elif ins == "EC":
            cat = sig()
            hay = any(n.dato["cat"] == cat for n in col.inorden())
            out.append(("CATEGORIA CONOCIDA: " if hay else "CATEGORIA DESCONOCIDA: ") + cat)
        elif ins == "B":
            ident = sig()
            out.append(("BORRADO: " if col.borrar(ident) else "NO BORRADO: ") + ident)
        elif ins == "BC":
            cat = sig()
            n = col.borrar_si(lambda a: a["cat"] == cat)
            out.append(("ELIMINADOS: " if n else "NO ELIMINADOS: ") + cat)
        elif ins == "P":
            f = sig()
            ft = fecha_tupla(f)
            n = col.borrar_si(lambda a: a["pub"] < ft)
            out.append(("PURGADOS: " if n else "NO PURGADOS: ") + f)
        elif ins == "LO":
            f = sig()
            ft = fecha_tupla(f)
            ids = [n.dato["id"] for n in col.postorden() if n.dato["pub"] < ft]
            out.append("ANTERIORES A: " + f + " --- " + SEP.join(ids) + " --- ")
        elif ins == "LC":
            cat = sig()
            ids = [n.dato["id"] for n in col.preorden() if n.dato["cat"] == cat]
            out.append("DE CATEGORIA: " + cat + " --- " + SEP.join(ids) + " --- ")
        elif ins == "LT":
            out.append("-----LISTADO: %d" % col.total)
            for n in col.inorden():
                a = n.dato
                out.append("[ %s -de-> %s ;;; %s ] (%s) --- %s --- (%s)" % (
                    a["id"], a["cat"], a["tit"], fecha_cadena(a["pub"]),
                    a["desc"], fecha_cadena(a["fin"])))
            out.append("-----")
        # Cualquier otra línea (vacía, desconocida) se ignora.
    return "".join(l + "\n" for l in out).encode("utf-8", "surrogateescape")


def main():
    if len(sys.argv) != 2:
        sys.stderr.write("uso: oraculo.py entrada.txt\n")
        return 2
    with open(sys.argv[1], "rb") as f:
        sys.stdout.buffer.write(ejecutar(f.read()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
