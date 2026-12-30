#!/usr/bin/env python3
"""La página de web/ con Gemini dentro, en un solo archivo.

    python3 gemini/construir.py [salida.html]
"""
import sys
from pathlib import Path

aqui = Path(__file__).resolve().parent
sys.path.insert(0, str(aqui.parent / "herramientas"))
from pagina import construye

salida = Path(sys.argv[1] if len(sys.argv) > 1 else aqui / "demiurgo-gemini.html")
# La clave no puede salir más que hacia Google, ni aunque algo de la página quisiera.
construye("gemini", "Demiurgo con Gemini", "https://generativelanguage.googleapis.com", salida)
