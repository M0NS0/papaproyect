#!/usr/bin/env python3
"""Reúne en web/datos.js lo que la página necesita: el motor compilado, la guía del
lenguaje, el papel de la IA y los universos de ejemplo. Así la página funciona igual
publicada, servida por el cerebro o abierta con doble clic."""
import base64, json, pathlib, re

raiz = pathlib.Path(__file__).resolve().parent.parent
universos = []
for f in sorted((raiz / "universos").glob("*.gen")):
    codigo = f.read_text(encoding="utf8").strip()
    nombre = re.search(r'^UNIVERSO "(.*)"', codigo, re.M).group(1)
    universos.append({"id": re.sub(r"^\d+-", "", f.stem), "nombre": nombre, "codigo": codigo})
datos = {
    "universos": universos,
    "persona": (raiz / "cerebro/demiurgo.md").read_text(encoding="utf8"),
    "guia": (raiz / "docs/GENESIS.md").read_text(encoding="utf8"),
    "motor": base64.b64encode((raiz / "web/motor.wasm").read_bytes()).decode(),
}
salida = raiz / "web/datos.js"
salida.write_text(
    "// Generado por herramientas/datos.py. No se edita a mano.\nwindow.DEMIURGO = "
    + json.dumps(datos, ensure_ascii=False, indent=1).replace("</", "<\\/")
    + ";\n",
    encoding="utf8",
)
print(f"{salida.relative_to(raiz)}: {len(universos)} universos, {salida.stat().st_size // 1024} KB")
