#!/usr/bin/env python3
"""
Pruebas de mutación: comprueban que la batería de tests DETECTA fallos.

Para cada mutante se copia el código de la entrega a un directorio temporal,
se introduce un único fallo típico (p.ej. "<=" en vez de "<", recorrido en el
orden equivocado, olvidar decrementar el tamaño...) y se ejecutan:
  - los tests unitarios (tests/test_tad.cpp)
  - los casos de referencia extremo a extremo
  - un fuzz corto contra el oráculo
Un mutante debe ser "matado" (algún test falla). Si alguno sobrevive, los
tests tienen un hueco y el script termina con código 1.

Uso: python3 tests/mutantes.py [filtro]
"""

import glob
import os
import resource
import shutil
import subprocess
import sys
import tempfile

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
T = os.path.join(RAIZ, "tests")
CXX = os.environ.get("CXX", "g++")
SEMILLAS_FUZZ = int(os.environ.get("FUZZ_MUTANTES", "40"))

# (nombre, fichero, texto original, texto mutado)
MUTANTES = [
    ("obsoletos no estricto (<=)", "coleccionITF.hpp",
     "if(anterior(fecha(p->dato), f)){", "if(!posterior(fecha(p->dato), f)){"),
    ("obsoletos: separador con resultado!=\"\" (fallo original)", "coleccionITF.hpp",
     "if(!esPrimero){", "if(resultado!=\"\"){"),
    ("obsoletos en in-orden en vez de post-orden", "coleccionITF.hpp",
     "    obsoletosRec<T>(f, separador, p->der, resultado, esPrimero);\n\n    if(anterior(fecha(p->dato), f)){\n      // Separador solo entre identificadores, nunca delante del primero\n      if(!esPrimero){\n        resultado += separador;\n      }\n      resultado += identificador(p->dato);\n      esPrimero = false;\n    }",
     "    if(anterior(fecha(p->dato), f)){\n      if(!esPrimero){\n        resultado += separador;\n      }\n      resultado += identificador(p->dato);\n      esPrimero = false;\n    }\n    obsoletosRec<T>(f, separador, p->der, resultado, esPrimero);"),
    ("delTema en in-orden en vez de pre-orden", "coleccionITF.hpp",
     "    // IZQUIERDA: recorremos el subárbol izquierdo.\n    delTemaAux<T>(t, separador, p->izq, resultado, esPrimero);",
     "    // IZQUIERDA: recorremos el subárbol izquierdo.\n    (void)0;"),
    ("delTema recorre derecha antes que izquierda", "coleccionITF.hpp",
     "    delTemaAux<T>(t, separador, p->izq, resultado, esPrimero);\n\n    // DERECHA: recorremos el subárbol derecho.\n    delTemaAux<T>(t, separador, p->der, resultado, esPrimero);",
     "    delTemaAux<T>(t, separador, p->der, resultado, esPrimero);\n\n    // DERECHA: recorremos el subárbol derecho.\n    delTemaAux<T>(t, separador, p->izq, resultado, esPrimero);"),
    ("borrar no decrementa el tamaño", "coleccionITF.hpp",
     "  if(borrado){\n    c.total--;", "  if(borrado){\n    ;"),
    ("purgar no actualiza el tamaño", "coleccionITF.hpp",
     "  purgarRec<T>(f, c.raiz, borrados);\n  c.total -= borrados;",
     "  purgarRec<T>(f, c.raiz, borrados);"),
    ("purgar no estricto (<=)", "coleccionITF.hpp",
     "    if (anterior(fecha(p->dato), f)) {\n      borrarNodo<T>(p);",
     "    if (!posterior(fecha(p->dato), f)) {\n      borrarNodo<T>(p);"),
    ("zanjarTema no actualiza el tamaño", "coleccionITF.hpp",
     "  zanjarTemaRec<T>(t, c.raiz, borrados);\n  c.total -= borrados;",
     "  zanjarTemaRec<T>(t, c.raiz, borrados);"),
    ("zanjarTema no baja por la derecha", "coleccionITF.hpp",
     "    zanjarTemaRec<T>(t, p->der, borrados);", "    (void)0;"),
    ("borrarMax pierde el subárbol izquierdo del máximo", "coleccionITF.hpp",
     "    p=p->izq;\n    delete aux;", "    p=nullptr;\n    delete aux;"),
    ("borrado por sucesor en vez de por máximo izquierdo", "coleccionITF.hpp",
     "  if (p->izq == nullptr) {\n    // Sin hijo izquierdo: el hijo derecho ocupa su lugar\n    aux = p;\n    p = p->der;\n    delete aux;\n  } else {\n    // Con hijo izquierdo: se sustituye por el máximo de ese subárbol\n    borrarMax<T>(p->izq, p->dato);\n  }",
     "  if (p->der == nullptr) {\n    aux = p;\n    p = p->izq;\n    delete aux;\n  } else {\n    typename coleccionITF<T>::Nodo **q = &p->der;\n    while ((*q)->izq != nullptr) q = &(*q)->izq;\n    aux = *q;\n    p->dato = aux->dato;\n    *q = aux->der;\n    delete aux;\n  }"),
    ("anyadir admite repetidos", "coleccionITF.hpp",
     "    if (identificador(actual->dato) == idNuevo) {\n      return false;",
     "    if (false) {\n      return false;"),
    ("anyadir no incrementa el tamaño", "coleccionITF.hpp",
     "  c.total++;", "  ;"),
    ("actualizar no sustituye", "coleccionITF.hpp",
     "    act->dato = i;", "    (void)i;"),
    ("existeTema solo mira el subárbol izquierdo", "coleccionITF.hpp",
     " || existeTemaRec<T>(t, p->der);", ";"),
    ("iterador: avanza no baja por la izquierda", "coleccionITF.hpp",
     "    apilar(c.iter, aux);\n    aux=aux->izq;", "    apilar(c.iter, aux);\n    aux=aux->der;"),
    ("iniciarIterador no vacía la pila anterior", "coleccionITF.hpp",
     "  liberar(c.iter);", "  ;"),
    ("esta baja al lado equivocado", "coleccionITF.hpp",
     "  while(act!=nullptr && identificador(act->dato) != ident){\n    if(ident<identificador(act->dato)){\n      act=act->izq;\n    }else{\n      act=act->der;\n    }\n  }\n\n  return (act!=nullptr);",
     "  while(act!=nullptr && identificador(act->dato) != ident){\n    if(ident>identificador(act->dato)){\n      act=act->izq;\n    }else{\n      act=act->der;\n    }\n  }\n\n  return (act!=nullptr);"),
    ("main: falta el espacio tras 'ANTERIORES A:'", "practica4.cpp",
     '"ANTERIORES A: "', '"ANTERIORES A:"'),
    ("main: no elimina el \\r de CRLF", "practica4.cpp",
     "  if (!s.empty() && s.back() == '\\r') {\n    s.pop_back();\n  }",
     "  if (false) {\n    s.pop_back();\n  }"),
    ("main: no tolera espacios tras la orden", "practica4.cpp",
     "    while (!instruccion.empty() && instruccion.back() == ' ')",
     "    while (false)"),
    ("main: C usa anyadir en vez de comprobar esta", "practica4.cpp",
     "        if (esta(id, col)) {\n          anuncio a;\n          crearAnuncio(a, id, titulo, descripcion, categoria, fPubli, fFin);\n          actualizar(col, a);",
     "        if (true) {\n          anuncio a;\n          crearAnuncio(a, id, titulo, descripcion, categoria, fPubli, fFin);\n          actualizar(col, a);"),
    ("main: orden de campos de LT cambiado", "practica4.cpp",
     '" -de-> " << suCategoria(a)\n              << " ;;; " << suTitulo(a)',
     '" -de-> " << suTitulo(a)\n              << " ;;; " << suCategoria(a)'),
    ("main: BC compara con <= en vez de <", "practica4.cpp",
     "        zanjarTema(categoria, col);\n\n        if (tamanyo(col) < tamAntes) {",
     "        zanjarTema(categoria, col);\n\n        if (tamanyo(col) <= tamAntes) {"),
]


def _limitar_memoria():
    # Un mutante puede disparar el consumo de memoria (p.ej. una pila de
    # iterador que crece sin fin): se limita para no tumbar la máquina/runner.
    lim = 1024 * 1024 * 1024
    resource.setrlimit(resource.RLIMIT_AS, (lim, lim))


def ejecutar(cmd, cwd, timeout=300, limitar=False):
    try:
        r = subprocess.run(cmd, cwd=cwd, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=timeout,
                           preexec_fn=_limitar_memoria if limitar else None)
        return r.returncode
    except subprocess.TimeoutExpired:
        return -999


def preparar_casos(dest):
    """Entradas y salidas esperadas (referencia + fuzz), calculadas una vez."""
    casos = []
    if os.path.exists(os.path.join(RAIZ, "pruebas", "entrada.txt")):
        casos.append((os.path.join(RAIZ, "pruebas", "entrada.txt"),
                      os.path.join(RAIZ, "pruebas", "salida.txt")))
    casos.append((os.path.join(RAIZ, "entrada.txt"), os.path.join(RAIZ, "salida.txt")))
    for d in sorted(glob.glob(os.path.join(T, "casos", "*"))):
        casos.append((os.path.join(d, "entrada.txt"), os.path.join(d, "salida.txt")))
    sys.path.insert(0, T)
    import generador
    import oraculo
    for s in range(1, SEMILLAS_FUZZ + 1):
        ent = generador.generar(s)
        e = os.path.join(dest, "fz%d.in" % s)
        o = os.path.join(dest, "fz%d.out" % s)
        open(e, "wb").write(ent)
        open(o, "wb").write(oraculo.ejecutar(ent))
        casos.append((e, o))
    return casos


def mata(dir_mut, casos):
    """Devuelve el motivo por el que el mutante queda detectado, o None."""
    if ejecutar([CXX, "-std=c++11", "-O1"] + glob.glob(os.path.join(dir_mut, "*.cpp"))
                + ["-o", "prog"], dir_mut) != 0:
        return "no compila"
    if ejecutar([CXX, "-std=c++11", "-O1", "tests/test_tad.cpp", "anuncio.cpp",
                 "fecha.cpp", "-o", "test_tad"], dir_mut) != 0:
        return "los tests unitarios no compilan"
    rc = ejecutar(["./test_tad"], dir_mut, timeout=60, limitar=True)
    if rc == -999:
        return "tests unitarios (se cuelga: superado el tiempo límite)"
    if rc != 0:
        return "tests unitarios"
    run = os.path.join(dir_mut, "run")
    os.makedirs(run, exist_ok=True)
    for ent, esp in casos:
        shutil.copy(ent, os.path.join(run, "entrada.txt"))
        if ejecutar([os.path.join(dir_mut, "prog")], run, timeout=20, limitar=True) != 0:
            return "el programa falla con " + os.path.basename(os.path.dirname(ent) or ent)
        if open(os.path.join(run, "salida.txt"), "rb").read() != open(esp, "rb").read():
            nombre = os.path.relpath(ent, RAIZ) if ent.startswith(RAIZ) else os.path.basename(ent)
            return "salida distinta en " + nombre
    return None


def main():
    filtro = sys.argv[1] if len(sys.argv) > 1 else ""
    base = tempfile.mkdtemp(prefix="mutantes_")
    vivos = []
    try:
        casos = preparar_casos(base)
        # Sanidad: el código original debe pasarlo todo.
        orig = os.path.join(base, "original")
        os.makedirs(os.path.join(orig, "tests"))
        for f in glob.glob(os.path.join(RAIZ, "*.?pp")):
            shutil.copy(f, orig)
        for f in ("test_tad.cpp", "framework.hpp"):
            shutil.copy(os.path.join(T, f), os.path.join(orig, "tests"))
        motivo = mata(orig, casos)
        if motivo:
            print("El código ORIGINAL no pasa los tests (%s): se aborta." % motivo)
            return 2
        print("  código original: pasa todos los tests\n", flush=True)
        for i, (nombre, fich, a, b) in enumerate(MUTANTES):
            if filtro not in nombre:
                continue
            d = os.path.join(base, "m%02d" % i)
            shutil.copytree(orig, d, ignore=shutil.ignore_patterns("prog", "test_tad", "run"))
            ruta = os.path.join(d, fich)
            src = open(ruta, encoding="utf-8").read()
            if src.count(a) != 1:
                print("  [ERROR ] %-58s el texto a mutar no aparece 1 vez (¿cambió el código?)" % nombre)
                vivos.append(nombre)
                continue
            open(ruta, "w", encoding="utf-8").write(src.replace(a, b))
            motivo = mata(d, casos)
            if motivo:
                print("  [MUERTO] %-58s detectado por: %s" % (nombre, motivo), flush=True)
            else:
                print("  [VIVO  ] %-58s ¡NINGÚN TEST LO DETECTA!" % nombre)
                vivos.append(nombre)
    finally:
        shutil.rmtree(base, ignore_errors=True)
    total = len([m for m in MUTANTES if filtro in m[0]])
    print("\n  %d/%d mutantes detectados" % (total - len(vivos), total))
    return 1 if vivos else 0


if __name__ == "__main__":
    sys.exit(main())
