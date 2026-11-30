#!/usr/bin/env python3
"""
Generador de ficheros "entrada.txt" aleatorios (pero reproducibles por
semilla) para la Práctica 4 de EDA.

Cada semilla elige un "perfil" distinto para cubrir situaciones que suelen
romper implementaciones de ABB:
  - pocos identificadores  -> muchas colisiones (NO INTRODUCIDO, re-altas)
  - inserción ordenada     -> árbol degenerado (lista) a izquierda o derecha
  - borrados masivos       -> raíces con dos hijos, árbol que se vacía
  - fechas en rango corto  -> fechas iguales al límite (estrictamente anterior)
  - categorías parecidas   -> sensibilidad a mayúsculas y espacios
  - CRLF y espacios finales en la orden

Uso:
    python3 generador.py SEMILLA > entrada.txt
"""

import random
import sys

CATEGORIAS = ["En venta", "en venta", "En venta ", "Compra", "Alquiler",
              "Intercambio", "Disponible gratis", "Servicios", "Ñandú & Cía"]
PALABRAS = ["maleta", "silla", "bici", "mesa", "piso", "libro", "móvil",
            "guitarra", "sofá", "patinete", "lámpara", "bebé", "C++", "EDA",
            ":::", ";;;", "-de->", "---", "[x]", "(y)", "100%", "ñ"]


def ident(r, perfil, i=None):
    if perfil == "ordenado_asc" and i is not None:
        return "ID%05d" % i
    if perfil == "ordenado_desc" and i is not None:
        return "ID%05d" % (99999 - i)
    pool = r.choice([
        lambda: "ID%d" % r.randint(0, perfil_tam[perfil]),
        lambda: "id%d" % r.randint(0, 9),          # minúsculas: distintos
        lambda: "ID%02d" % r.randint(0, 20),        # ID05 != ID5
        lambda: r.choice(["A", "B", "Z", "a", "b", "z", "AA", "Ab", "aB"]),
        lambda: "ID %d" % r.randint(0, 5),          # con espacio
        lambda: "Anuncio-%s" % r.choice("XYZxyz"),
    ])
    return pool()


perfil_tam = {"colisiones": 8, "mixto": 40, "grande": 400,
              "ordenado_asc": 40, "ordenado_desc": 40, "vaciado": 25}


def fecha(r, perfil):
    if perfil == "colisiones" or r.random() < 0.3:
        # Rango estrecho: abundan fechas iguales a la de corte.
        return "2026-%02d-%02d" % (r.randint(9, 10), r.choice([1, 15, 28]))
    a = r.randint(2024, 2027)
    m = r.randint(1, 12)
    d = r.randint(1, 28 if m == 2 else 30)
    if r.random() < 0.05:
        a, m, d = 2024, 2, 29          # bisiesto válido
    return "%04d-%02d-%02d" % (a, m, d)


def texto(r, n_max=6):
    return " ".join(r.choice(PALABRAS) for _ in range(r.randint(1, n_max)))


def orden(r, nombre):
    # A veces la instrucción lleva espacios al final (como "A " del ejemplo).
    return nombre + (" " * r.randint(1, 2) if r.random() < 0.1 else "")


def generar(semilla):
    r = random.Random(semilla)
    perfil = r.choice(list(perfil_tam))
    lineas = []
    n_ops = r.randint(20, 400 if perfil != "grande" else 1500)
    contador = 0
    ids_vistos = []

    pesos = {"A": 30, "C": 6, "O": 6, "E": 6, "EC": 5, "B": 10, "BC": 5,
             "P": 5, "LO": 8, "LC": 8, "LT": 6}
    if perfil == "vaciado":
        pesos.update({"B": 25, "BC": 10, "P": 10})
    if perfil.startswith("ordenado"):
        pesos.update({"A": 60})
    ops = [k for k, v in pesos.items() for _ in range(v)]

    for _ in range(n_ops):
        op = r.choice(ops)
        if op in ("A", "C"):
            if op == "A":
                contador += 1
                i = ident(r, perfil, contador)
            else:
                i = r.choice(ids_vistos) if ids_vistos and r.random() < 0.8 else ident(r, perfil)
            ids_vistos.append(i)
            lineas += [orden(r, op), i, texto(r, 3), texto(r),
                       r.choice(CATEGORIAS), fecha(r, perfil), fecha(r, perfil)]
        elif op in ("O", "E", "B"):
            i = r.choice(ids_vistos) if ids_vistos and r.random() < 0.7 else ident(r, perfil)
            lineas += [orden(r, op), i]
        elif op in ("EC", "BC", "LC"):
            lineas += [orden(r, op), r.choice(CATEGORIAS)]
        elif op in ("P", "LO"):
            lineas += [orden(r, op), fecha(r, perfil)]
        else:
            lineas.append(orden(r, "LT"))
    lineas.append("LT")

    fin = "\r\n" if r.random() < 0.15 else "\n"
    contenido = fin.join(lineas)
    if r.random() < 0.9:          # a veces sin salto de línea final
        contenido += fin
    return contenido.encode("utf-8")


if __name__ == "__main__":
    sys.stdout.buffer.write(generar(int(sys.argv[1])))
