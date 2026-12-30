#!/usr/bin/env python3
"""Lleva un universo de la sesión de Claude Code a la placa: lo prueba en el motor, y si no tiene
ninguna queja lo deja en sesion/buzon.gen con su número y lo sube. La página lo recoge sola.

    python3 sesion/manda.py universo.gen            prueba, guarda fotos y sube
    python3 sesion/manda.py --mira universo.gen     prueba y guarda fotos, sin subir nada
    ... --sobre anterior.gen                        el archivo es un retoque de ese universo

El repositorio es público: lo que se manda lo puede leer cualquiera.
"""
import argparse, os, re, subprocess, sys, tempfile
from pathlib import Path

raiz = Path(__file__).resolve().parent.parent
BUZON = raiz / "sesion/buzon.gen"
RAMA = "claude/loving-thompson-qegbus"  # la que mira la página

p = argparse.ArgumentParser()
p.add_argument("archivo")
p.add_argument("--mira", action="store_true")
p.add_argument("--sobre")
p.add_argument("--pie", help="lo que va al final del mensaje del commit")
p.add_argument("--fotos", default=os.path.join(tempfile.gettempdir(), "demiurgo-fotos"))
p.add_argument("--segundos", nargs="+", default=["2", "10", "40", "120"])
a = p.parse_args()


def corre(*c, **k):
    r = subprocess.run([str(x) for x in c], cwd=raiz, capture_output=True, text=True, **k)
    if r.returncode:
        sys.exit(f"{' '.join(map(str, c))[:80]}\n{r.stdout}{r.stderr}")
    return r.stdout


leyes = Path(a.archivo).read_text(encoding="utf8").strip()
lineas = [l for l in leyes.split("\n") if l.strip()]
if len(lineas) > 300:
    sys.exit("Son más de 300 líneas: la página corta ahí.")
if mal := [l for l in lineas if l.lstrip().startswith("!") or len(l.encode()) > 255]:
    sys.exit("Estas líneas no llegarían a la placa:\n" + "\n".join(mal))
if not a.sobre and not re.search(r'^\s*UNIVERSO\s+"', leyes, re.M | re.I):
    sys.exit("No empieza ningún UNIVERSO. Si es un retoque, di sobre cuál con --sobre.")

fotos = Path(a.fotos)
fotos.mkdir(parents=True, exist_ok=True)
foto, fuentes = fotos / "foto", [raiz / "pruebas/foto.cpp", *sorted((raiz / "motor/src").glob("*.cpp"))]
if not foto.exists() or foto.stat().st_mtime < max(f.stat().st_mtime for f in (raiz / "motor/src").iterdir()):
    corre("g++", "-std=c++17", "-O2", *fuentes, "-o", foto)
prueba = fotos / "prueba.gen"
prueba.write_text((Path(a.sobre).read_text(encoding="utf8") + "\n" if a.sobre else "") + leyes + "\n", encoding="utf8")
dice = corre(foto, prueba, fotos / "f", 320, 240, *a.segundos)
print(dice.rstrip())
print("fotos:", *(fotos / f"f_{s}.ppm" for s in a.segundos))
if "ERROR" in dice:
    sys.exit("El motor se queja: no se manda.")
if a.mira:
    sys.exit()

if corre("git", "branch", "--show-current").strip() != RAMA:
    sys.exit(f"La página mira la rama {RAMA} y no estás en ella.")
n = int(re.match(r"# carta (\d+)", BUZON.read_text(encoding="utf8"))[1]) + 1
BUZON.write_text(f"# carta {n}\n{leyes}\n", encoding="utf8")
nombre = re.search(r'^\s*UNIVERSO\s+"(.+?)"', leyes, re.M | re.I)
corre("git", "commit", "-q", "-m", f"Carta {n}: {nombre[1] if nombre else 'un retoque'}", *(["-m", a.pie] if a.pie else []), "--", BUZON)
corre("git", "push", "-u", "origin", RAMA)
print(f"Carta {n} en el buzón.")
