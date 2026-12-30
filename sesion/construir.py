#!/usr/bin/env python3
"""La página de web/ que recoge lo que se escribe en una sesión de Claude Code, en un solo archivo.

    python3 sesion/construir.py [salida.html]
"""
import sys
from pathlib import Path

aqui = Path(__file__).resolve().parent
sys.path.insert(0, str(aqui.parent / "herramientas"))
from pagina import construye

salida = Path(sys.argv[1] if len(sys.argv) > 1 else aqui / "demiurgo-sesion.html")
# De aquí no sale nada: solo se lee el buzón.
construye("sesion", "Demiurgo con tu sesión de Claude", "https://api.github.com https://raw.githubusercontent.com", salida)
