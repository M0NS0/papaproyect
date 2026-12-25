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
# Los mismos universos, para la flash de la placa.
cabecera = raiz / "firmware/src/universos.h"
cabecera.write_text(
    "// Generado por herramientas/datos.py a partir de universos/. No se edita a mano.\n#pragma once\n"
    "struct DeFabrica { const char *id, *texto; };\nstatic const DeFabrica DE_FABRICA[] = {\n"
    + "".join(f'    {{"{u["id"]}", R"GEN({u["codigo"]}\n)GEN"}},\n' for u in universos)
    + "};\nconstexpr int N_DE_FABRICA = sizeof DE_FABRICA / sizeof DE_FABRICA[0];\n",
    encoding="utf8",
)

salida = raiz / "web/datos.js"
salida.write_text(
    "// Generado por herramientas/datos.py. No se edita a mano.\nwindow.DEMIURGO = "
    + json.dumps(datos, ensure_ascii=False, indent=1).replace("</", "<\\/")
    + ";\n",
    encoding="utf8",
)
print(f"{salida.relative_to(raiz)}: {len(universos)} universos, {salida.stat().st_size // 1024} KB")
