#!/usr/bin/env python3
"""Convierte fuente.txt en motor/src/fuente.h (columnas de 8 bits, ancho proporcional)."""
import pathlib, sys

aqui = pathlib.Path(__file__).parent
glifos = {}
lineas = [l.rstrip("\n") for l in open(aqui / "fuente.txt", encoding="utf8")]
i = 0
while i < len(lineas):
    l = lineas[i]
    if l.startswith("#") and not set(l) <= set("#. "):
        i += 1
        continue
    if not l.startswith(">"):
        i += 1
        continue
    chars = l[1:]
    filas = lineas[i + 1 : i + 9]
    for f in filas:
        assert len(f) == 6 * len(chars) - 1, (chars, len(f), 6 * len(chars) - 1, f)
        assert set(f) <= set("#. "), f
    for k, ch in enumerate(chars):
        cols = [sum(1 << y for y in range(8) if filas[y][k * 6 + x] == "#") for x in range(5)]
        assert ch not in glifos, ch
        glifos[ch] = cols
    i += 9

orden = sorted(glifos, key=ord)
faltan = [c for c in map(chr, range(33, 127)) if c not in glifos]
assert not faltan, faltan

sal = []
sal.append("// Generado por herramientas/fuente.py a partir de fuente.txt. No editar a mano.")
sal.append("#pragma once")
sal.append('#include "base.h"')
sal.append("")
sal.append("namespace demiurgo {")
sal.append("struct Glifo {")
sal.append("  u16 codigo;  // Unicode")
sal.append("  u8 ancho;    // columnas útiles")
sal.append("  u8 col[5];   // bit 0 = fila superior")
sal.append("};")
sal.append("static const Glifo FUENTE[] = {")
for ch in orden:
    c = glifos[ch]
    usados = [x for x in range(5) if c[x]]
    a, b = min(usados), max(usados)
    if ch.isdigit():  # cifras de ancho fijo: los relojes no bailan
        a, b = 0, 4
    cols = c[a : b + 1]
    cols += [0] * (5 - len(cols))
    nombre = ch if ch not in "\\" else "barra invertida"
    sal.append("    {0x%04X, %d, {%s}},  // %s" % (ord(ch), b - a + 1, ", ".join("0x%02X" % v for v in cols), nombre))
sal.append("};")
sal.append("constexpr int N_GLIFOS = sizeof(FUENTE) / sizeof(FUENTE[0]);")
sal.append("}  // namespace demiurgo")
(aqui / "../motor/src/fuente.h").write_text("\n".join(sal) + "\n", encoding="utf8")
print(len(orden), "glifos")
