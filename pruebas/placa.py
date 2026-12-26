#!/usr/bin/env python3
"""Arranca el firmware en el emulador QEMU de Espressif y le habla por el puerto serie.

    pio run -d firmware -e emulador
    QEMU=/ruta/a/qemu-system-xtensa python3 pruebas/placa.py [carpeta del build]

Comprueba lo que no se puede probar en un PC: que cabe en la memoria del ESP32, que arranca,
que las tareas conviven, que la conversación por líneas funciona y que se puede configurar desde
el móvil. No mide velocidad (el emulador no es exacto) ni prueba la radio: QEMU no la tiene, y en
su lugar el firmware usa una tarjeta de red (firmware/src/red_emulada.h).

QEMU falla a veces al escribir en la flash con los dos núcleos en marcha («Cache error»). Le
pasa también a un programa vacío que solo guarde un número, así que esos arranques se repiten.
"""
import base64, http.client, os, re, select, shutil, socket, struct, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
from urllib.parse import urlencode

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = sys.argv[1] if len(sys.argv) > 1 else RAIZ + "/firmware/.pio/build/emulador"
QEMU = os.environ.get("QEMU") or shutil.which("qemu-system-xtensa")
NUCLEO = os.environ.get("PLATFORMIO_CORE_DIR") or os.path.expanduser("~/.platformio")
ARRANQUE = NUCLEO + "/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin"


NOMBRE = "mo-1"  # lo que queda de «mío-1» al limpiarlo para la flash
RED, CLAVE = 'Casa "Cía" & <2G>', 'c%o+n tr=a&ñ"\\1'  # lo peor que cabe en un formulario


class FalloDelEmulador(Exception):
    pass


def puerto_libre():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class Placa:
    def __init__(self, flash):
        puerto, self.web, self.dns = puerto_libre(), puerto_libre(), puerto_libre()
        orden = [QEMU, "-nographic", "-machine", "esp32", "-monitor", "none",
                 "-nic", f"user,model=open_eth,hostfwd=tcp:127.0.0.1:{self.web}-:80,hostfwd=udp:127.0.0.1:{self.dns}-:53",
                 "-drive", f"file={flash},if=mtd,format=raw", "-serial", f"tcp:127.0.0.1:{puerto},server=on,wait=on"]
        datos = os.path.join(os.path.dirname(os.path.dirname(os.path.realpath(QEMU))), "share/qemu")
        if os.path.isdir(datos):
            orden += ["-L", datos]
        self.p = subprocess.Popen(orden, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for _ in range(100):
            try:
                self.s = socket.create_connection(("127.0.0.1", puerto), 1)
                break
            except OSError:
                time.sleep(0.1)
        self.resto, self.lineas, self.leidas = b"", [], 0

    def cierra(self):
        self.p.kill()
        self.p.wait()
        self.s.close()

    def di(self, *lineas):
        for l in lineas:
            self.s.sendall(l.encode() + b"\n")
            time.sleep(0.02)

    def lee(self, espera):
        if select.select([self.s], [], [], espera)[0]:
            self.resto += self.s.recv(65536)
            *enteras, self.resto = self.resto.split(b"\n")
            for l in enteras:
                l = l.decode("utf8", "replace").strip("\r")
                self.lineas.append(l)
                if "Guru Meditation" in l:
                    if "Cache error" in l:
                        raise FalloDelEmulador
                    raise AssertionError(l)
                if re.search(r"assert failed|abort\(\)|Stack canary|CORRUPT HEAP", l):
                    raise AssertionError(l)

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


def conversa(p):
    m = p.hasta(r"^H id=(\S+) w=(\d+) h=(\d+) v=1", 20)
    bien(f"arranca y se presenta: {m.group(2)}x{m.group(3)}")
    p.hasta(r"^C (\S+)", 25)
    bien("tras la entradilla elige un universo ella sola")
    p.hasta(r"^U (.+)")
    assert not any(l == "U" or l.startswith("U sin nombre") for l in p.lineas), "la entradilla se anuncia"

    p.di("!hola")
    p.hasta(r"^H id=")
    m = p.hasta(r"^S t=\d+ calor=-?\d+ cambio=\d+ quieto=\d+ vivos=\d+ sala=\d+ m=(\S*) s=\S* u=(.+)")
    assert m.group(1), "sin materia en los signos"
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
    assert minimo > 45000, f"queda poca memoria: {minimo}"  # con el portal abierto; la radio gastará algo más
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
    bien("guarda un universo, lo carga y cuenta sus leyes")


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


def con_reintentos(que, flash):
    for _ in range(25):
        p = Placa(flash)
        try:
            return que(p)
        except FalloDelEmulador:
            print("  (QEMU ha tropezado con la flash; otra vez)", flush=True)
        finally:
            p.cierra()
    sys.exit("QEMU no ha conseguido arrancar en 25 intentos")


if not QEMU:
    sys.exit("Falta el emulador: https://github.com/espressif/qemu/releases (qemu-xtensa-softmmu). Pon su ruta en QEMU.")


def ronda(*partes):
    flash = imagen()
    try:
        for parte in partes:
            con_reintentos(parte, flash)
    finally:
        os.remove(flash)


with ThreadPoolExecutor() as dos:
    for r in [dos.submit(ronda, conversa, guarda, tras_apagon), dos.submit(ronda, portal, router)]:
        r.result()
print("La placa emulada funciona.")
