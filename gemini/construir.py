#!/usr/bin/env python3
"""Junta en un solo archivo la página de web/, el cerebro de cerebro/ y Gemini: funciona con doble
clic en Chrome o Edge, sin instalar nada.

    python3 gemini/construir.py [salida.html]
"""
import re, sys
from pathlib import Path

aqui = Path(__file__).resolve().parent
raiz = aqui.parent
salida = Path(sys.argv[1] if len(sys.argv) > 1 else aqui / "demiurgo-gemini.html")
lee = lambda r: (raiz / r).read_text(encoding="utf8")

# Un archivo abierto con doble clic no puede importar otros: cada módulo pasa a ser una función que
# devuelve lo que exportaba, y se ponen en orden, primero los que no necesitan a nadie.
hechos, orden = {}, []


def modulo(ruta):
    ruta = ruta.resolve()
    if ruta in hechos:
        return hechos[ruta]
    nombre = hechos[ruta] = "M_" + ruta.stem
    codigo = ruta.read_text(encoding="utf8")
    codigo = re.sub(
        r"^import (\{[^}]*\}) from '(\.[^']+)';$",
        lambda m: f"const {m[1]} = {modulo(ruta.parent / m[2])};",
        codigo,
        flags=re.M,
    )
    da = re.findall(r"^export (?:async )?(?:class|function|const) (\w+)", codigo, re.M)
    codigo = re.sub(r"^export ", "", codigo, flags=re.M)
    assert not re.search(r"^(import|export)\b", codigo, re.M), f"{ruta.name}: no sé juntar eso"
    orden.append(f"const {nombre} = (() => {{\n{codigo}\nreturn {{ {', '.join(da)} }};\n}})();")
    return nombre


modulo(aqui / "pagina.mjs")
cerebro = "\n".join(orden)
assert not re.search(r"</script|<!--", cerebro, re.I)

# La clave no puede salir más que hacia Google, ni aunque algo de la página quisiera.
CSP = (
    "default-src 'none'; script-src 'unsafe-inline' 'wasm-unsafe-eval'; worker-src blob:; "
    "connect-src https://generativelanguage.googleapis.com; img-src data: blob:; media-src blob:; "
    "style-src 'unsafe-inline' https://fonts.googleapis.com; font-src https://fonts.gstatic.com; form-action 'none'; base-uri 'none'"
)
cambios = [
    ('<meta charset="utf-8">\n<title>Demiurgo, universos de píxeles</title>', f'<meta charset="utf-8">\n<meta http-equiv="Content-Security-Policy" content="{CSP}">\n<title>Demiurgo con Gemini</title>'),
    ("<main>\n", "<main>\n" + lee("gemini/panel.html")),
    ('<script src="datos.js"></script>', f"<script>\n{lee('web/datos.js')}</script>\n<script>\n{{\n{cerebro}\n}}\n</script>"),
]
pagina = lee("web/index.html")
pagina = re.sub(r'<meta name="claude:search"[^>]*>\n|  <nav>.*</nav>\n', "", pagina)
for viejo, nuevo in cambios:
    assert pagina.count(viejo) == 1, viejo[:60]
    pagina = pagina.replace(viejo, nuevo)
salida.write_text(pagina, encoding="utf8")
print(f"{salida}: {salida.stat().st_size // 1024} KB")
