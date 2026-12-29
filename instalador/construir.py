#!/usr/bin/env python3
"""Mete el programa de la placa en una página que la graba desde Chrome o Edge: un solo archivo,
que funciona con doble clic y sin internet.

    pio run -d firmware -e cyd
    python3 instalador/construir.py firmware/.pio/build/cyd [salida.html]
"""
import base64, gzip, hashlib, html, json, os, re, sys
from pathlib import Path

aqui = Path(__file__).resolve().parent
hecho = Path(sys.argv[1] if len(sys.argv) > 1 else aqui.parent / "firmware/.pio/build/cyd")
salida = Path(sys.argv[2] if len(sys.argv) > 2 else aqui / "demiurgo-instalador.html")
nucleo = Path(os.environ.get("PLATFORMIO_CORE_DIR") or Path.home() / ".platformio")

b64 = lambda b: base64.b64encode(b).decode()
apretado = lambda b: b64(gzip.compress(b, 9, mtime=0))

# Las cuatro piezas van cada una a su sitio: entre medias quedan los ajustes, que así sobreviven.
piezas = {
    0x1000: hecho / "bootloader.bin",
    0x8000: hecho / "partitions.bin",
    0xE000: nucleo / "packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin",
    0x10000: hecho / "firmware.bin",
}
version = hashlib.sha256(piezas[0x10000].read_bytes()).hexdigest()[:8]
guion = '<script type="text/plain" %s>%s</script>'
carga = [guion % (f'data-sitio="{sitio}"', apretado(p.read_bytes())) for sitio, p in piezas.items()]

# El motor y los universos, para que la pantalla de la página haga lo mismo que la placa.
datos = (aqui.parent / "web/datos.js").read_text(encoding="utf8")
datos = json.loads(datos[datos.index("{") : datos.rindex("}") + 1])

# La biblioteca es un módulo, y un archivo abierto con doble clic no puede importar otro: sus
# nombres se dejan en window.esptool.
[biblioteca] = aqui.glob("esptool-js-*.js")
codigo, cuantos = re.subn(
    r"export\{([^}]*)\};\s*$",
    lambda m: "window.esptool={%s};" % ",".join("%s:%s" % tuple(n.split(" as ")[::-1]) for n in m[1].split(",")),
    biblioteca.read_text(encoding="utf8"),
)
assert cuantos == 1 and not re.search(r"</script|<!--", codigo, re.I), "la biblioteca ya no es como era"

cambios = {
    "CARTA": "data:image/png;base64," + b64((aqui / "carta.png").read_bytes()),
    "CARGA": f'<div id="carga" data-version="{version}" hidden>\n' + "\n".join(carga) + "\n</div>\n" + guion % ('id="motor"', apretado(base64.b64decode(datos["motor"]))),
    "UNIVERSOS": json.dumps({u["id"]: u["codigo"] for u in datos["universos"]}, ensure_ascii=False).replace("</", "<\\/"),
    "ESPTOOL": codigo,
    "ESPTOOL_VERSION": biblioteca.stem.removeprefix("esptool-js-"),
    "LICENCIAS": html.escape((aqui / "LICENCIAS.txt").read_text(encoding="utf8"), quote=False),
}
pagina = re.sub(r"%([A-Z_]+)%", lambda m: cambios[m[1]], (aqui / "plantilla.html").read_text(encoding="utf8"))
salida.write_text(pagina, encoding="utf8")
print(f"{salida}: programa {version}, {salida.stat().st_size // 1024} KB")
