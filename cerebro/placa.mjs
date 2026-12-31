// Demiurgo · placa.mjs — la conversación con una placa, igual en Node que en un navegador.
//
// Son líneas de texto, las mismas por WiFi que por cable. De la placa llegan una letra y sus
// datos («R Sí|¿Encendemos el faro?»); hacia ella va Génesis tal cual, y órdenes con ! delante.
import { aBase64, deBase64, pngDe565 } from './png.mjs';

const VENTANA = 512;       // bytes sin confirmar por el cable; el búfer de la placa es de 1 KB
const SILENCIO = 25_000;   // sin oír nada en este tiempo, se da por perdida
export const BAUDIOS = 460_800;
const GRABA = /^!(fin|borra|brillo)\b/;
const mide = t => new TextEncoder().encode(t).length;
const cada = (ms, f) => { const r = setInterval(f, ms); return () => clearInterval(r); };

// Quien quiera enterarse de algo, que lo diga: on, once y off, como en Node.
class Emisora {
  #oyentes = new Map();
  on(que, f) { this.#oyentes.set(que, [...this.#oyentes.get(que) || [], f]); return this; }
  off(que, f) { this.#oyentes.set(que, (this.#oyentes.get(que) || []).filter(x => x !== f)); return this; }
  once(que, f) { const una = (...a) => { this.off(que, una); f(...a); }; return this.on(que, una); }
  emit(que, ...a) { for (const f of this.#oyentes.get(que) || []) f(...a); }
}

// El canal es cualquier cosa con escribe(texto) y suelta(). Lo que llegue por él se le da a oye(),
// y si se corta, cierra(). El reloj se puede cambiar: el de una pestaña escondida se duerme.
export class Placa extends Emisora {
  id = null; version = 0; w = 0; h = 0; redonda = false; tactil = false; brillo = 100;
  nombre = ''; signos = null; alguien = null; viva = true;
  #cola = []; #enVuelo = 0; #eco = 0; #esperando = 0;
  #resto = ''; #leyes = []; #foto = null; #oido = Date.now(); #saludo = 0; #pulsos = 0; #para;

  constructor(canal, porCable, reloj = cada) {
    super();
    this.canal = canal;
    this.porCable = porCable;
    this.#para = reloj(2000, () => this.#late());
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
      this.canal.escribe(l);
      if (this.porCable && ((this.#enVuelo += mide(l)) >= VENTANA || GRABA.test(l))) {
        this.#esperando = ++this.#eco;
        this.canal.escribe(`!eco ${this.#eco}\n`);
      }
    }
  }
  #saluda() {
    this.#saludo = Date.now();
    this.canal.escribe('\n!hola\n');
  }
  #late() {
    const callada = Date.now() - this.#oido;
    if (callada > SILENCIO && !this.porCable) return this.cierra();
    if (this.porCable && (!this.id || callada > 8000)) {  // se ha reiniciado, o aún no se ha enterado
      this.#esperando = this.#enVuelo = 0;
      this.#saluda();
    }
    if (++this.#pulsos % 7) return;  // y cada 14 segundos
    if (this.#esperando) this.canal.escribe(`\n!eco ${this.#esperando}\n`);  // por si se perdió por el camino
    else this.manda('!late');
  }
  cierra() {
    if (!this.viva) return;
    this.viva = false;
    this.#para();
    this.canal.suelta();
    this.#foto?.listo(null);
    this.emit('adios');
  }

  // ---- escuchar
  oye(t) {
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
        this.version = +d.v || 1;  // desde la 2 da corazones y se deja dirigir a quien vive dentro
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
      case 'V': this.alguien = dato; break;  // cómo está quien vive en la pantalla
      case 'U': this.nombre = dato; this.alguien = null; this.emit('universo', dato); break;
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
      case 'G': {  // el dedo quieto: esto me gusta
        const m = /^(\d+) (\d+) ?(.*)$/.exec(dato);
        if (m) this.emit('gusta', +m[1], +m[2], m[3]);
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

  // ---- la foto: 160 × 120 o así, fila a fila. Sale un PNG en base64, o null.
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
      const [y, base64] = dato.split(' '), fila = deBase64(base64 || '');
      if (f.px && +y < f.h && fila.length === f.w * 2) f.px.set(fila, y * f.w * 2), f.filas++;
    } else if (dato === 'fin') {
      if (f.px && f.filas >= f.h) f.listo(pngDe565(f.px, f.w, f.h, Math.max(1, Math.round(480 / f.w))).then(aBase64));
      else f.listo(null);
    } else {
      const [w, h] = dato.split(' ').map(Number);
      if (w > 0 && h > 0 && w <= 480 && h <= 480) f.w = w, f.h = h, f.px = new Uint8Array(w * h * 2), f.filas = 0;
    }
  }
}
