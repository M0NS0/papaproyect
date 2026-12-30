"""Junta en un solo archivo la página de web/ con otro cerebro dentro: funciona con doble clic en
Chrome o Edge, sin instalar nada. Lo usan gemini/construir.py y sesion/construir.py.
"""
import re
from pathlib import Path

raiz = Path(__file__).resolve().parent.parent
lee = lambda r: (raiz / r).read_text(encoding="utf8")


# Un archivo abierto con doble clic no puede importar otros: cada módulo pasa a ser una función que
# devuelve lo que exportaba, y se ponen en orden, primero los que no necesitan a nadie.
def junta(ruta, hechos, orden):
    ruta = ruta.resolve()
    if ruta in hechos:
        return hechos[ruta]
    nombre = hechos[ruta] = "M_" + ruta.stem
    codigo = ruta.read_text(encoding="utf8")
    codigo = re.sub(
        r"^import (\{[^}]*\}) from '(\.[^']+)';$",
        lambda m: f"const {m[1]} = {junta(ruta.parent / m[2], hechos, orden)};",
        codigo,
        flags=re.M,
    )
    da = re.findall(r"^export (?:async )?(?:class|function|const) (\w+)", codigo, re.M)
    codigo = re.sub(r"^export ", "", codigo, flags=re.M)
    assert not re.search(r"^(import|export)\b", codigo, re.M), f"{ruta.name}: no sé juntar eso"
    orden.append(f"const {nombre} = (() => {{\n{codigo}\nreturn {{ {', '.join(da)} }};\n}})();")
    return nombre


def construye(carpeta, titulo, conecta, salida):
    """conecta: los únicos sitios de internet, tipografías aparte, con los que podrá hablar la página."""
    orden = []
    junta(raiz / carpeta / "pagina.mjs", {}, orden)
    cerebro = "\n".join(orden)
    assert not re.search(r"</script|<!--", cerebro, re.I)
    csp = (
        "default-src 'none'; script-src 'unsafe-inline' 'wasm-unsafe-eval'; worker-src blob:; "
        f"connect-src {conecta}; img-src data: blob:; media-src blob:; "
        "style-src 'unsafe-inline' https://fonts.googleapis.com; font-src https://fonts.gstatic.com; form-action 'none'; base-uri 'none'"
    )
    panel = lee(f"{carpeta}/panel.html").replace("/*ENCHUFES*/", lee("web/enchufes.css").rstrip())
    cambios = [
        ('<meta charset="utf-8">\n<title>Demiurgo, universos de píxeles</title>', f'<meta charset="utf-8">\n<meta http-equiv="Content-Security-Policy" content="{csp}">\n<title>{titulo}</title>'),
        ("<main>\n", "<main>\n" + panel),
        ('<script src="datos.js"></script>', f"<script>\n{lee('web/datos.js')}</script>\n<script>\n{{\n{cerebro}\n}}\n</script>"),
    ]
    pagina = re.sub(r'<meta name="claude:search"[^>]*>\n|  <nav>.*</nav>\n', "", lee("web/index.html"))
    for viejo, nuevo in cambios:
        assert pagina.count(viejo) == 1, viejo[:60]
        pagina = pagina.replace(viejo, nuevo)
    salida.write_text(pagina, encoding="utf8")
    print(f"{salida}: {salida.stat().st_size // 1024} KB")
