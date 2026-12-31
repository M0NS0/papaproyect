#!/usr/bin/env python3
"""Arranca el firmware en el emulador QEMU de Espressif y le habla por el puerto serie.

    pio run -d firmware -e emulador
    QEMU=/ruta/a/qemu-system-xtensa python3 pruebas/placa.py [carpeta del build]

Comprueba lo que no se puede probar en un PC: que cabe en la memoria del ESP32, que arranca,
que las tareas conviven, que la conversación por líneas funciona, que reconoce y orienta la
pantalla y que se puede configurar desde el móvil. No mide velocidad (el emulador no es exacto)
ni prueba los cables ni la radio: QEMU no tiene pantalla ni WiFi, y en su lugar el firmware habla
con una pantalla de mentira (firmware/src/pantalla_emulada.h) y una tarjeta de red (red_emulada.h).

El emulador tiene tres manías que le pasan con cualquier programa, hasta con uno vacío. Es más
lento que la placa y el perro guardián saltaría sin motivo: va desactivado. A veces se cae al
despertar el segundo núcleo, antes de que empiece el programa, y al reiniciarse por su cuenta se le
suele parar el reloj: en los dos casos se apaga y se vuelve a encender. Una caída después es un fallo.
"""
import base64, http.client, os, random, re, select, shutil, socket, struct, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
from urllib.parse import urlencode

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = sys.argv[1] if len(sys.argv) > 1 else RAIZ + "/firmware/.pio/build/emulador"
QEMU = os.environ.get("QEMU") or shutil.which("qemu-system-xtensa")
NUCLEO = os.environ.get("PLATFORMIO_CORE_DIR") or os.path.expanduser("~/.platformio")
ARRANQUE = NUCLEO + "/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"

NOMBRE = "mo-1"  # lo que queda de «mío-1» al limpiarlo para la flash
RED, CLAVE = 'Casa "Cía" & <2G>', 'c%o+n tr=a&ñ"\\1'  # lo peor que cabe en un formulario


def puerto_libre():
    """Fuera del rango que el sistema reparte a las conexiones de salida, para que nadie se lo quede."""
    while True:
        puerto = random.randrange(10000, 30000)
        with socket.socket() as s:
            try:
                s.bind(("127.0.0.1", puerto))
                return puerto
            except OSError:
                pass


class Placa:
    def __init__(self, flash, chip=0, pantalla=0):
        puerto, self.web, self.dns = puerto_libre(), puerto_libre(), puerto_libre()
        self.fusibles = tempfile.NamedTemporaryFile(suffix=".bin")  # el modelo del chip, y qué pantalla se finge
        self.fusibles.write(struct.pack("<31I", *(chip << 9 if k == 3 else pantalla if k == 23 else 0 for k in range(31))))
        self.fusibles.flush()
        self.orden = [QEMU, "-nographic", "-machine", "esp32", "-monitor", "none", "-global", "driver=timer.esp32.timg,property=wdt_disable,value=true",
                      "-nic", f"user,model=open_eth,hostfwd=tcp:127.0.0.1:{self.web}-:80,hostfwd=udp:127.0.0.1:{self.dns}-:53",
                      "-drive", f"file={self.fusibles.name},if=none,format=raw,id=fusibles", "-global", "driver=nvram.esp32.efuse,property=drive,value=fusibles",
                      "-drive", f"file={flash},if=mtd,format=raw", "-serial", f"tcp:127.0.0.1:{puerto},server=on,wait=on"]
        datos = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(QEMU))), "share/qemu")
        if os.path.isdir(datos):
            self.orden += ["-L", datos]
        self.puerto, self.lineas, self.leidas, self.caidas = puerto, [], 0, 0
        self.enciende()
        self.hasta("^I ESP32", 60)
        self.leidas = self.ecos = 0

    def enciende(self):
        self.desde, self.resto = len(self.lineas), b""
        self.p = subprocess.Popen(self.orden, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for _ in range(100):
            try:
                self.s = socket.create_connection(("127.0.0.1", self.puerto), 1)
                return
            except OSError:
                time.sleep(0.1)
        raise SystemExit("QEMU no consigue arrancar")

    def apaga(self):
        self.p.kill()
        self.p.wait()
        self.s.close()

    def cierra(self):
        self.apaga()
        self.fusibles.close()

    def di(self, *lineas):
        for l in lineas:
            self.s.sendall(l.encode() + b"\n")
            time.sleep(0.02)

    def di_despacio(self, *lineas):
        """Para lo largo: como hacen las páginas, cada dos líneas espera a que la placa las recoja."""
        for k in range(0, len(lineas), 2):
            self.ecos += 1
            self.di(*lineas[k:k + 2], f"!eco {self.ecos}")
            self.hasta(rf"^O {self.ecos}$", 20)

    def lee(self, espera):
        if select.select([self.s], [], [], espera)[0]:
            self.resto += self.s.recv(65536)
            *enteras, self.resto = self.resto.split(b"\n")
            for l in enteras:
                l = l.decode("utf8", "replace").strip("\r")
                self.lineas.append(l)
                se_cae = re.search(r"Guru Meditation|assert failed|abort\(\)|Stack canary|CORRUPT HEAP", l)
                if se_cae:
                    self.caidas += 1
                    if self.caidas > 9 or any(x.startswith("I ") for x in self.lineas[self.desde:]):
                        raise AssertionError(l)
                if se_cae or "SW_CPU_RESET" in l:
                    self.apaga()
                    return self.enciende()

    def hasta(self, patron, segundos=15):
        """Espera una línea que case con el patrón y devuelve lo encontrado."""
        fin = time.time() + segundos
        while True:
            while self.leidas < len(self.lineas):
                m = re.search(patron, self.lineas[self.leidas])
                self.leidas += 1
                if m:
                    return m
            if time.time() > fin:
                raise AssertionError(f"no llega /{patron}/; lo último: {[l for l in self.lineas if l[:2] not in ('S ', 'f ')][-8:] + self.lineas[-1:]}")
            self.lee(0.1)


def imagen():
    f = bytearray(b"\xff" * (4 << 20))
    for sitio, ruta in ((0x1000, BUILD + "/bootloader.bin"), (0x8000, BUILD + "/partitions.bin"),
                        (0xE000, ARRANQUE), (0x10000, BUILD + "/firmware.bin")):
        d = open(ruta, "rb").read()
        f[sitio:sitio + len(d)] = d
    t = tempfile.NamedTemporaryFile(suffix=".bin", delete=False)
    t.write(f)
    t.close()
    return t.name


def bien(que):
    print("  bien ", que, flush=True)


def foto(p):
    p.di("!foto")
    w, h = map(int, p.hasta(r"^F (\d+) (\d+)$").groups())
    filas = {}
    while True:
        m = p.hasta(r"^(?:f (\d+) (\S+)|F fin)$", 30)
        if m.group(1) is None:
            break
        d = m.group(2)
        crudo = base64.b64decode(d + "=" * (-len(d) % 4))
        assert len(crudo) == w * 2, (m.group(1), len(crudo))
        filas[int(m.group(1))] = crudo
    assert sorted(filas) == list(range(h)), f"faltan filas: {len(filas)} de {h}"
    px = [crudo[2 * x] << 8 | crudo[2 * x + 1] for y in range(h) for crudo in [filas[y]] for x in range(w)]
    if os.environ.get("FOTO"):
        with open(os.environ["FOTO"], "wb") as f:
            f.write(b"P6 %d %d 255\n" % (w, h) + b"".join(bytes(((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31)) for v in px))
    return w, h, px


NEGRO, BLANCO, ROJO, VERDE, AZUL, AMARILLO = (0, 0, 0), (248, 252, 248), (248, 0, 0), (0, 252, 0), (0, 0, 248), (248, 252, 0)


def cristal(p):
    """Lo que se vería en el cristal de la pantalla de mentira: 30x40 muestras, una de cada 8 píxeles."""
    p.di("!cristal")
    m = p.hasta(r"^M despierta=(\d) encendida=(\d) prisas=(\d)$").groups()
    assert m == ("1", "1", "0"), f"mal encendida: {m}"
    filas = [p.hasta(rf"^m {y} (\w{{120}})$").group(1) for y in range(40)]
    return [[(v >> 11 << 3, (v >> 5 & 63) << 2, (v & 31) << 3) for v in (int(f[x:x + 4], 16) for x in range(0, 120, 4))] for f in filas]


def centro(c, color):
    s = [(x, y) for y in range(40) for x in range(30) if c[y][x] == color]
    return s and (sum(x for x, _ in s) / len(s), sum(y for _, y in s) / len(s))


def carta(p, colores=(ROJO, VERDE, AZUL)):
    """Espera a que se vea la carta de ajuste, y dice hacia dónde quedan en el cristal su arriba y su derecha."""
    for _ in range(40):
        c = cristal(p)
        rojo, verde, azul = (centro(c, k) for k in colores)
        if rojo and verde and azul and abs(rojo[0] - azul[0]) + abs(rojo[1] - azul[1]) > 15:
            hacia = lambda x, y: ((x > 2) - (x < -2), (y > 2) - (y < -2))
            return hacia(verde[0] - 14.5, verde[1] - 19.5), hacia(azul[0] - rojo[0], azul[1] - rojo[1])
        time.sleep(0.1)
    raise AssertionError("no se ve la carta de ajuste con esos colores")


ARRIBA, DERECHA = (1, 0), (0, 1)  # en el cristal, que es vertical, cuando la placa está apaisada
D0WD, D0WDR2 = 1, 7               # modelos de chip


def reconoce(que):
    def parte(p):
        m = p.hasta(r"^I (ESP32\S*), revisión \S+, 4 MB; pantalla (.+); giro 1, colores 0, táctil sin calibrar$", 20)
        assert m.group(2) == que, m.group(2)
        p.di("!carta 90")
        assert carta(p) == (ARRIBA, DERECHA), carta(p)
        bien(f"en un {m.group(1)}, pantalla {que}: la enciende, derecha y con sus colores")
    return parte


def boton(p):
    """«¿Se ve raro? Pulsa BOOT»: sin ordenador."""
    p.hasta(r"^H id=", 20)
    def pulsa(ms):
        p.di(f"!boton {ms}")
        time.sleep(ms / 1000 + 0.3)
    pulsa(250)
    carta(p)
    pulsa(250)
    carta(p, ((0, 252, 248), (248, 0, 248), AMARILLO))
    pulsa(250)
    carta(p, (AZUL, VERDE, ROJO))
    pulsa(1400)
    for _ in range(20):
        if carta(p, (AZUL, VERDE, ROJO)) == ((-1, 0), (0, -1)):
            break
        time.sleep(0.1)
    else:
        raise AssertionError("no da la vuelta")
    bien("con el botón saca la carta de ajuste, y cambia los colores y la postura")


def recuerda(p):
    m = p.hasta(r"^I ESP32.*; giro (\d), colores (\d), ", 20)
    assert m.groups() == ("3", "2"), m.groups()
    p.di("!colores 0", "!gira", "!carta 90")
    assert carta(p) == ((-1, 0), (0, 1)), "en espejo, la derecha queda al otro lado"
    p.di("!gira", "!gira")
    p.hasta(r"^I ESP32.*; giro 1, colores 0, ")
    time.sleep(0.5)
    assert carta(p) == (ARRIBA, DERECHA)
    bien("lo recuerda al volver a encenderse, y sabe verse en espejo")


def flecha(p, vistas):
    for _ in range(60):
        c = cristal(p)
        for x, y in ((0, 0), (0, 319), (239, 0), (239, 319)):
            if (x, y) not in vistas and any(c[abs(y // 8 - j)][abs(x // 8 - i)] == BLANCO for j in range(3) for i in range(3)):
                return x, y
        time.sleep(0.1)
    raise AssertionError("no aparece la flecha")


def calibra(p):
    p.hasta(r"^H id=", 20)
    p.di("!calibra")
    vistas = []
    for _ in range(4):
        vistas.append(flecha(p, vistas))
        p.di("!toca %d %d 800" % vistas[-1])
    p.di("!carta 90")
    carta(p)
    for x, y in ((67, 68), (179, 260)):  # justo donde mira la miniatura
        p.di(f"!toca {x} {y} 400")
        time.sleep(0.3)
        assert cristal(p)[y // 8][x // 8] == AMARILLO, f"el dedo no cae en {x},{y}, sino en {centro(cristal(p), AMARILLO)}"
    bien("calibra el dedo tocando las cuatro flechas, y luego acierta")
    p.di("!estado")
    pilas = [int(x) for x in re.findall(r"\d+", p.hasta(r"pilas (.+)").group(1))]
    assert min(pilas) > 700, f"alguna pila va justa: {pilas}"
    p.hasta(r"táctil calibrado$")


def otro_panel(p):
    p.hasta(r"^H id=", 20)
    p.di("!panel")
    p.hasta(r"pantalla ST7789 a la fuerza, contesta 000000 y 006100;", 20)
    bien("y si se equivoca de pantalla, se le puede mandar la otra")


def conversa(p):
    m = p.hasta(r"^H id=(\S+) w=(\d+) h=(\d+) v=2", 20)
    bien(f"arranca y se presenta: {m.group(2)}x{m.group(3)}")
    p.hasta(r"^C (\S+)", 25)
    bien("tras la entradilla elige un universo ella sola")
    p.hasta(r"^U (.+)")
    assert not any(l == "U" or l.startswith("U sin nombre") for l in p.lineas), "la entradilla se anuncia"

    p.di("!hola")
    p.hasta(r"^H id=")
    p.hasta(r"^S t=\d+ calor=-?\d+ cambio=\d+ quieto=\d+ vivos=\d+ sala=\d+ m=\S+ s=\S* u=.+")
    bien("a quien saluda le cuenta sus signos cada dos segundos")

    p.di("!atento 1", 'UNIVERSO "Prueba de placa"', "CIELO #101830 #203050", "ELEMENTO sal polvo #fff #ccd", "PINTA sal rect 0 85 100 100",
         "PINTA agua rect 0 40 100 84", "CRIATURA pez 12")
    p.hasta(r"^U Prueba de placa$")
    m = p.hasta(r"^S .*m=\S*sal:(\d+)\S* s=pez:(\d+) u=Prueba de placa", 20)
    bien(f"cumple Génesis: {m.group(1)} % de sal y {m.group(2)} peces")

    p.di("ELEMENTO raro nosequé #zzz", "VUELA algo")
    p.hasta(r"^E .*noseque")
    p.hasta(r"^E .*vuela")
    bien("devuelve los errores a quien los comete")

    p.di('PREGUNTA "¿Sigue ahí?" "Sí" "No"')
    time.sleep(2.5)
    p.lee(0)
    respuesta = None
    for y in range(120, 232, 6):  # los botones están abajo: se prueba con el dedo hasta dar con uno
        p.di(f"!dedo 90 {y} 1", f"!dedo 90 {y} 0")
        try:
            respuesta = p.hasta(r"^R ([^|]+)\|(.+)$", 0.5)
            break
        except AssertionError:
            pass
    assert respuesta and respuesta.group(1) in ("Sí", "No") and respuesta.group(2) == "¿Sigue ahí?", respuesta
    bien("pregunta, y el dedo contesta")

    w, h, px = foto(p)
    assert len(set(px)) > 40, "la foto no tiene colores"
    bien(f"manda una foto de {w}x{h} con {len(set(px))} colores")

    p.di("!estado")
    m = p.hasta(r"memoria libre (\d+), mayor hueco (\d+), mínimo histórico (\d+); pilas? (.+)")
    libre, minimo = int(m.group(1)), int(m.group(3))
    pilas = [int(x) for x in re.findall(r"\d+", m.group(4))]
    # Con el portal abierto. En la placa, la radio pide otros 29 KB y su código ocupa 20.
    assert minimo > 60000, f"queda poca memoria: {minimo}"
    assert min(pilas) > 700, f"alguna pila va justa: {pilas}"
    bien(f"memoria libre {libre}, mínimo {minimo}; margen de las pilas {pilas}")


def guarda(p):
    p.hasta(r"^H id=", 20)
    p.di("!atento 1", "!guarda mío-1", 'UNIVERSO "Guardado"', "PINTA arena rect 0 80 100 100", "!fin")
    p.hasta(r"^I guardado$", 20)
    p.di("!lista")
    p.hasta(rf"^I guardado: {NOMBRE}$")
    p.di(f"!carga {NOMBRE}")
    p.hasta(r"^U Guardado$")
    p.di("!leyes")
    p.hasta(r'^L UNIVERSO "Guardado"')
    p.hasta(r"^L PINTA arena rect 0 80 100 100")
    p.hasta(r"^L$")
    # Uno de los más largos que caben vuelve entero, y el que no cabe se rechaza.
    largo = [f"# {k:02} " + "x" * 190 for k in range(30)]
    p.di_despacio("!guarda largo", *largo)
    p.di("!fin")
    p.hasta(r"^I guardado$", 20)
    p.di("!carga largo", "!leyes")
    for l in largo:
        p.hasta(f"^L {l}$")
    p.di_despacio("!guarda enorme", *largo, largo[0])
    p.di("!fin")
    p.hasta(r"^I no se ha guardado$")
    bien("guarda un universo, lo carga y cuenta sus leyes")
    # Los que no caben de una vez en la cola del motor entran por partes, y mientras tanto le hablan.
    for id in ("largo", "dali"):
        p.di(f"!carga {id}")
        p.hasta(f"^C {id}$")
        antes = len(p.lineas)
        p.di(*[f'DI "{k}"' for k in range(60)], "!estado")
        p.hasta(r"^I memoria libre", 30)
        assert not (mal := [l for l in p.lineas[antes:] if l.startswith("E ")]), mal
    bien("lo que le dicen mientras carga un universo largo no le parte las leyes")
    for _ in range(40):  # más de una ronda entera
        p.di("!carga dali", "!siguiente")
        p.hasta(r"^C dali$")
        assert (otro := p.hasta(r"^C (\S+)").group(1)) != "dali", "el siguiente es el mismo"
    bien("el siguiente universo nunca es el que ya está puesto")


def tras_apagon(p):
    p.hasta(r"^H id=", 20)
    p.di(f"!carga {NOMBRE}")
    p.hasta(r"^U Guardado$", 20)
    p.di(f"!borra {NOMBRE}")
    p.hasta(r"^I olvidado$")
    p.di(f"!carga {NOMBRE}")
    p.hasta(r"^I no tengo ese universo")
    bien("lo guardado sobrevive a un apagón y se puede borrar")


def pide(p, metodo, ruta, casa="10.0.2.15", **campos):
    c = http.client.HTTPConnection("127.0.0.1", p.web, timeout=10)
    c.request(metodo, ruta, urlencode(campos) or None, {"Host": casa, "Content-Type": "application/x-www-form-urlencoded"})
    r = c.getresponse()
    return r.status, r.getheader("Location"), r.read().decode()


def pregunta_dns(p, nombre, tipo=1):
    q = b"\x12\x34\1\0\0\1" + bytes(6) + b"".join(bytes([len(x)]) + x.encode() for x in nombre.split(".")) + struct.pack(">BHH", 0, tipo, 1)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.settimeout(8)
        s.sendto(q, ("127.0.0.1", p.dns))
        return s.recv(512)


def portal(p):
    """Quien estrena la placa la configura desde el móvil."""
    if "portal" in p.hasta(r"^I (portal abierto: WiFi Demiurgo, clave \d{8}|busca la WiFi) ?", 25).group(1):
        r = pregunta_dns(p, "connectivitycheck.gstatic.com")
        assert r[:2] == b"\x12\x34" and r[-4:] == bytes([10, 0, 2, 15]), r
        assert pregunta_dns(p, "captive.apple.com", 28)[6:8] == b"\0\0", "contesta mal a las preguntas IPv6"
        for casa, ruta in (("connectivitycheck.gstatic.com", "/generate_204"), ("captive.apple.com", "/hotspot-detect.html")):
            assert pide(p, "GET", ruta, casa)[:2] == (302, "http://10.0.2.15/"), casa
        bien("sin WiFi abre su portal, y el móvil salta a él")
        estado, _, pagina = pide(p, "GET", "/")
        assert estado == 200 and pagina.endswith("</script>"), pagina[-200:]
        assert '<option value="Casa &quot;Cía&quot; &amp; &lt;2G>">' in pagina, "las redes no salen bien escritas"
        bien("la página llega entera, con las redes que ha visto")
        assert "Hecho" in pide(p, "POST", "/guarda", red=RED, clave=CLAVE, cerebro="", zona="60")[2]
        p.leidas = len(p.lineas)
        p.hasta(r"^I busca la WiFi", 25)
    l = p.lineas[p.leidas - 1]
    assert l == f"I busca la WiFi «{RED}» con la clave «{CLAVE}»", l
    p.hasta(rf"^I conectada a {re.escape(RED)} como 10\.0\.2\.15$")
    bien("se reinicia y usa la red y la clave tal como se escribieron")


vecino = {}


def vive(p):
    """Quien vive dentro se imagina dónde está al encenderla, y hace su vida."""
    p.hasta(r"^H id=", 20)
    p.hasta(r"^C alguien$", 25)
    p.di("!hola")
    vecino["nombre"] = p.hasta(r"^V nombre=(\S+) animo=\d+ confianza=\d+ ", 20).group(1)
    m = p.hasta(r"^V .* clase=(\S+) mundo=(\S+)", 40)
    p.hasta(r"^V .* gesto=\S+", 90)
    p.di("IDEA volcan volcan")
    p.hasta(r"^V .* mundos=([2-9]|1\d)", 90)
    p.di("IDEA vete vete vete")
    p.hasta(r"^V .* esta=no", 90)
    p.di("!estado")
    mundo = m.group(2)
    m = p.hasta(r"^I memoria libre (\d+),.* pilas (\d+)", 20)
    assert int(m.group(2)) > 1200, m.group(0)
    assert not any(l.startswith("E ") for l in p.lineas), [l for l in p.lineas if l.startswith("E ")]
    bien(f"en casa vive {vecino['nombre']}: se ha imaginado {mundo}, lo cambia, empieza otro y se va un rato (le sobran {m.group(2)} bytes de pila)")


def sigue_vivo(p):
    p.hasta(r"^H id=", 20)
    p.hasta(r"^C alguien$", 25)
    p.di("!hola")
    m = p.hasta(r"^V nombre=(\S+) .* obras=(\d+)", 20)
    assert m.group(1) == vecino["nombre"], (m.group(1), vecino)
    bien("tras un apagón sigue siendo el mismo")


def router(p):
    """Se va la luz: el router tarda en volver."""
    p.hasta(r"^I conectada a ", 25)
    p.di("!router 0")
    p.hasta(r"^I portal abierto")
    p.di("!router 1")
    p.hasta(r"^I conectada a ")
    p.hasta(r"^I portal cerrado$")
    try:
        pide(p, "GET", "/")
        raise AssertionError("el portal sigue contestando")
    except (OSError, http.client.HTTPException):
        pass
    bien("si la WiFi desaparece abre el portal, y lo cierra cuando vuelve")


def sin_corriente(p):
    """Un cable flojo: la radio la ha tumbado dos veces seguidas."""
    p.hasta(r"^I sin WiFi: al encenderla me falta corriente$", 20)
    p.hasta(r"^C (\S+)", 25)
    p.di("!estado")
    p.hasta(r"^I sin WiFi: al encenderla me falta corriente; a su aire")
    assert not any("portal" in l for l in p.lineas)
    p.di("!portal")
    p.hasta(r"^I portal abierto")
    bien("si la radio la tumba sigue sin ella, hasta que se la piden")


def ronda(*partes, **placa):
    flash = imagen()
    try:
        for parte in partes:
            p = Placa(flash, **placa)
            try:
                parte(p)
            finally:
                p.cierra()
    finally:
        os.remove(flash)


if __name__ == "__main__":
    if not QEMU:
        sys.exit("Falta el emulador: https://github.com/espressif/qemu/releases (qemu-xtensa-softmmu). Pon su ruta en QEMU.")
    # Más placas a la vez de las que el ordenador puede mover pierden líneas del puerto serie.
    with ThreadPoolExecutor(max(1, min(4, (os.cpu_count() or 2) - 1))) as varias:
        for r in [varias.submit(ronda, conversa, guarda, tras_apagon),
                  varias.submit(ronda, portal, router),
                  varias.submit(ronda, vive, sigue_vivo),
                  varias.submit(ronda, reconoce("ST7789, no contesta"), boton, recuerda, calibra, chip=D0WDR2, pantalla=2),
                  varias.submit(ronda, reconoce("ILI9341, contesta 000000 y 006100"), otro_panel, chip=D0WD, pantalla=1),
                  varias.submit(ronda, reconoce("ST7789, contesta 858552 y 006100")),
                  varias.submit(ronda, sin_corriente, pantalla=2 << 4)]:
            r.result()
    print("La placa emulada funciona.")
