// Demiurgo · placas.mjs — la conversación con las placas.
//
// Son líneas de texto, las mismas por WiFi que por cable. De la placa llegan una letra y sus
// datos («R Sí|¿Encendemos el faro?»); hacia ella va Génesis tal cual, y órdenes con ! delante.
import { EventEmitter } from 'node:events';
import dgram from 'node:dgram';
import net from 'node:net';
import { pngDe565 } from './png.mjs';

const VENTANA = 512;       // bytes sin confirmar por el cable; el búfer de la placa es de 1 KB
const SILENCIO = 25_000;   // sin oír nada en este tiempo, se da por perdida
const BAUDIOS = 460_800;
const GRABA = /^!(fin|borra|brillo)\b/;

export class Placa extends EventEmitter {
  id = null; w = 0; h = 0; redonda = false; tactil = false; brillo = 100;
  nombre = ''; signos = null; viva = true;
  #cola = []; #enVuelo = 0; #eco = 0; #esperando = 0;
  #resto = ''; #leyes = []; #foto = null; #oido = Date.now(); #saludo = 0; #pulsos = 0; #reloj;

  constructor(canal, porCable) {
    super();
    this.canal = canal;
    this.porCable = porCable;
    canal.setEncoding('utf8');
    canal.on('data', t => this.#oye(t));
    canal.on('error', () => this.cierra());
    canal.on('close', () => this.cierra());
    this.#reloj = setInterval(() => this.#late(), 2000);
    if (porCable) this.#saluda();
  }

  // ---- hablar
  manda(texto) {
    for (const l of texto.split('\n')) if (l.trim()) this.#cola.push(l.trim() + '\n');
    this.#bombea();
  }
  descarta() { this.#cola = []; }  // lo que aún no ha salido ya no sale
  olvida() { this.descarta(); this.manda('!olvida'); }
  #bombea() {
    // La red se frena sola. El cable no: se manda un puñado y se espera a que la placa diga
    // que lo ha recogido, porque lo que no quepa en su búfer se pierde. Tampoco oye mientras
    // graba algo en su memoria: después de esas órdenes, se espera siempre.
    while (this.viva && this.#cola.length && !this.#esperando) {
      const l = this.#cola.shift();
      this.canal.write(l);
      if (this.porCable && ((this.#enVuelo += Buffer.byteLength(l)) >= VENTANA || GRABA.test(l))) {
        this.#esperando = ++this.#eco;
        this.canal.write(`!eco ${this.#eco}\n`);
      }
    }
  }
  #saluda() {
    this.#saludo = Date.now();
    this.canal.write('\n!hola\n');
  }
  #late() {
    const callada = Date.now() - this.#oido;
    if (callada > SILENCIO && !this.porCable) return this.cierra();
    if (this.porCable && (!this.id || callada > 8000)) {  // se ha reiniciado, o aún no se ha enterado
      this.#esperando = this.#enVuelo = 0;
      this.#saluda();
    }
    if (++this.#pulsos % 7) return;  // y cada 14 segundos
    if (this.#esperando) this.canal.write(`\n!eco ${this.#esperando}\n`);  // por si se perdió por el camino
    else this.manda('!late');
  }
  cierra() {
    if (!this.viva) return;
    this.viva = false;
    clearInterval(this.#reloj);
    this.canal.destroy?.();
    this.#foto?.listo(null);
    this.emit('adios');
  }

  // ---- escuchar
  #oye(t) {
    this.#oido = Date.now();
    const lineas = (this.#resto + t).split('\n');
    this.#resto = lineas.pop().slice(-4000);
    for (const l of lineas) this.#entiende(l.replace(/\r$/, ''));
  }
  #entiende(l) {
    const m = /^([A-Zf])(?: (.*))?$/.exec(l);  // lo demás es ruido del arranque
    if (!m) return;
    const [, letra, dato = ''] = m;
    switch (letra) {
      case 'H': {
        const d = Object.fromEntries(dato.split(' ').map(p => p.split('=')));
        if (!/^[\w-]{1,24}$/.test(d.id || '') || !(d.w >= 16 && d.w <= 1024 && d.h >= 16 && d.h <= 1024)) return;
        this.id = d.id;
        this.w = +d.w;
        this.h = +d.h;
        this.redonda = d.redonda === '1';
        this.tactil = d.tactil === '1';
        this.brillo = +d.brillo || 100;
        // Recién reiniciada, por el cable solo cuenta lo esencial hasta que se la saluda.
        if (this.porCable && Date.now() - this.#saludo > 1500) return this.#saluda();
        this.#esperando = this.#enVuelo = 0;
        this.emit('hola');
        this.#bombea();
        break;
      }
      case 'O':
        if (+dato !== this.#esperando) return;
        this.#esperando = this.#enVuelo = 0;
        this.#bombea();
        break;
      case 'U': this.nombre = dato; this.emit('universo', dato); break;
      case 'S': {
        const s = /^t=(\d+) calor=(-?\d+) cambio=(\d+) quieto=(\d+) vivos=(\d+) sala=(\d+) m=(\S*) s=(\S*) u=(.*)$/.exec(dato);
        if (!s) return;
        const lista = x => x ? x.split(',').map(p => p.split(':')).map(([n, v]) => [n, +v]) : [];
        this.signos = { tiempo: +s[1], calor: +s[2], cambio: +s[3], quieto: +s[4], vivos: +s[5], sala: +s[6], materias: lista(s[7]), seres: lista(s[8]) };
        this.nombre = s[9];
        this.emit('signos', this.signos);
        break;
      }
      case 'E': this.emit('falta', dato); break;
      case 'R': {
        const k = dato.indexOf('|');
        if (k > 0) this.emit('respuesta', dato.slice(0, k), dato.slice(k + 1));
        break;
      }
      case 'T': {
        const [x, y] = dato.split(' ').map(Number);
        if (x >= 0 && y >= 0) this.emit('toque', x, y);
        break;
      }
      case 'C': this.emit('carga', dato); break;
      case 'Z': this.emit('relevo'); break;
      case 'B': this.emit('boton'); break;
      case 'I': this.emit('info', dato); break;
      case 'L':
        if (dato) return void (this.#leyes.length < 300 && this.#leyes.push(dato));
        this.emit('leyes', this.#leyes);
        this.#leyes = [];
        break;
      case 'F': case 'f': this.#revela(letra, dato); break;
    }
  }

  // ---- la foto: 160 × 120 o así, fila a fila
  foto(plazo = 5000) {
    if (!this.viva) return Promise.resolve(null);
    if (this.#foto) return this.#foto.promesa;
    const f = this.#foto = { px: null, w: 0, h: 0, filas: 0 };
    f.promesa = new Promise(r => { f.listo = r; }).then(x => { clearTimeout(f.tope); this.#foto = null; return x; });
    f.tope = setTimeout(() => f.listo(null), plazo);
    this.manda('!foto');
    return f.promesa;
  }
  #revela(letra, dato) {
    const f = this.#foto;
    if (!f) return;
    if (letra === 'f') {
      const [y, base64] = dato.split(' '), fila = Buffer.from(base64 || '', 'base64');
      if (f.px && +y < f.h && fila.length === f.w * 2) fila.copy(f.px, y * f.w * 2), f.filas++;
    } else if (dato === 'fin') {
      if (f.px && f.filas >= f.h) f.listo(pngDe565(f.px, f.w, f.h, Math.max(1, Math.round(480 / f.w))));
      else f.listo(null);
    } else {
      const [w, h] = dato.split(' ').map(Number);
      if (w > 0 && h > 0 && w <= 480 && h <= 480) f.w = w, f.h = h, f.px = Buffer.alloc(w * h * 2), f.filas = 0;
    }
  }
}

// ---------------------------------------------------------------- por WiFi
const PRIVADA = /^(127\.|10\.|192\.168\.|169\.254\.|172\.(1[6-9]|2\d|3[01])\.|100\.(6[4-9]|[7-9]\d|1[01]\d|12[0-7])\.|::1$|fe[89ab][0-9a-f]:|f[cd][0-9a-f]{2}:)/i;
export const esDeCasa = ip => PRIVADA.test(String(ip || '').replace(/^::ffff:/i, ''));

// La placa pregunta a gritos por la red y aquí se le contesta en qué puerto se la espera.
export function esperaPlacas({ puerto, puertoVoz, soloAqui, alLlegar, cuenta }) {
  const donde = soloAqui ? '127.0.0.1' : '0.0.0.0';
  const puerta = net.createServer(c => {
    if (!esDeCasa(c.remoteAddress)) return c.destroy();
    c.setNoDelay(true);
    alLlegar(new Placa(c, false));
  });
  puerta.on('error', e => cuenta(`No puedo abrir el puerto ${puerto} para las placas: ${e.message}`));
  puerta.listen(puerto, donde);
  const voz = dgram.createSocket({ type: 'udp4', reuseAddr: true });
  voz.on('message', (m, de) => {
    if (m.toString() === 'DEMIURGO?' && esDeCasa(de.address)) voz.send(`DEMIURGO ${puerto}`, de.port, de.address);
  });
  voz.on('error', e => cuenta(`Las placas no me encontrarán solas (puerto ${puertoVoz}): ${e.message}`));
  voz.bind(puertoVoz, donde);
  return () => { puerta.close(); voz.close(); };
}

// ---------------------------------------------------------------- por cable
const CHIPS = { '1a86': 'CH340', '10c4': 'CP210x', '303a': 'ESP32', '0403': 'FTDI' };
export async function cablesPosibles() {
  try {
    const { SerialPort } = await import('serialport');
    return (await SerialPort.list()).filter(p => CHIPS[p.vendorId?.toLowerCase()]).map(p => ({ ruta: p.path, chip: CHIPS[p.vendorId.toLowerCase()] }));
  } catch { return []; }
}
async function abre(ruta) {
  if (ruta.startsWith('tcp://')) {  // un puerto serie compartido por la red, o el emulador
    const u = new URL(ruta), s = net.connect(+u.port, u.hostname);
    await new Promise((si, no) => s.once('connect', si).once('error', no));
    return s;
  }
  // Las señales DTR y RTS del cable llevan al botón BOOT y al de reinicio. En Windows se abre con
  // la primera puesta y la otra no, que es como dejar BOOT apretado: se quitan las dos.
  const { SerialPort } = await import('serialport');
  const s = new SerialPort({ path: ruta, baudRate: BAUDIOS, autoOpen: false, hupcl: false });
  await new Promise((si, no) => s.open(e => e ? no(e) : si()));
  await new Promise(si => s.set({ dtr: false, rts: false }, si));
  return s;
}
// Se desenchufa y se vuelve a enchufar: aquí se sigue intentando.
export function vigilaCable({ ruta, alLlegar, cuenta }) {
  let queja = '';
  const intenta = async () => {
    try {
      const donde = ruta === 'auto' ? (await cablesPosibles())[0]?.ruta : ruta;
      if (!donde) throw new Error('no veo ninguna placa por USB');
      const p = new Placa(await abre(donde), true);
      queja = '';
      p.on('adios', () => setTimeout(intenta, 2000));
      alLlegar(p);
    } catch (e) {
      if (queja !== e.message) cuenta(`Cable ${ruta}: ${queja = e.message}`);
      setTimeout(intenta, 3000);
    }
  };
  intenta();
}
