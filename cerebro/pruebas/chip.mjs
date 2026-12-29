// Un ESP32 emulado al otro lado de un puerto serie de navegador. El puerto es de mentira, pero
// el chip lleva su cargador de fábrica: se deja grabar, arranca con lo grabado y contesta.
import { execFileSync, spawn } from 'node:child_process';
import fs from 'node:fs';
import net from 'node:net';
import os from 'node:os';
import path from 'node:path';
import { espera, hasta, puertoLibre } from './banco.mjs';

export const { QEMU } = process.env;
export const BUILD = process.env.BUILD || path.join(import.meta.dirname, '../../firmware/.pio/build/emulador');
export const NUCLEO = process.env.PLATFORMIO_CORE_DIR || path.join(os.homedir(), '.platformio');
export const PIEZAS = [[0x1000, BUILD + '/bootloader.bin'], [0x8000, BUILD + '/partitions.bin'],
  [0xe000, NUCLEO + '/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin'], [0x10000, BUILD + '/firmware.bin']];

// La página del instalador, con el programa que se quiera dentro.
export function instalador(carpeta, build = BUILD) {
  const salida = path.join(carpeta, 'instalador.html');
  execFileSync('python3', [path.join(import.meta.dirname, '../../instalador/construir.py'), build, salida], { env: { ...process.env, PLATFORMIO_CORE_DIR: NUCLEO } });
  return salida;
}

export class Chip {
  dicho = ''; ordenes = []; arranques = []; abierto = 0; ocupado = false; elige = true; sinBoot = false; boot = false; lento = false;
  #q; #s; #dtr = false; #rts = false; #cola = Promise.resolve(); #resto = ''; #basura = null;
  // pantalla: qué cristal se finge (0 a 2), y 16 por cada caída seguida que lleve la placa.
  constructor({ flash, pantalla = 0, modelo = 7 }) {
    this.carpeta = fs.mkdtempSync(path.join(os.tmpdir(), 'chip-'));
    this.flash = path.join(this.carpeta, 'flash.bin');
    fs.writeFileSync(this.flash, flash ?? Chip.grabada());
    const f = Buffer.alloc(124);  // sus fusibles
    f.writeUInt32LE(modelo << 9, 12);
    f.writeUInt32LE(pantalla, 92);
    fs.writeFileSync(path.join(this.carpeta, 'fusibles.bin'), f);
  }
  static grabada() {
    const m = Buffer.alloc(4 << 20, 0xff);
    for (const [sitio, r] of PIEZAS) fs.readFileSync(r).copy(m, sitio);
    return m;
  }

  // ---- el chip
  async #enciende(descarga) {
    this.#apaga();
    const puerto = await puertoLibre(), datos = path.join(path.dirname(path.dirname(fs.realpathSync(QEMU))), 'share/qemu');
    const q = this.#q = spawn(QEMU, ['-nographic', '-machine', 'esp32', '-monitor', 'none', ...(fs.existsSync(datos) ? ['-L', datos] : []),
      '-global', 'driver=timer.esp32.timg,property=wdt_disable,value=true', ...(descarga ? ['-global', 'driver=esp32.gpio,property=strap_mode,value=0x0f'] : []),
      '-drive', `file=${this.flash},if=mtd,format=raw`, '-drive', `file=${this.carpeta}/fusibles.bin,if=none,format=raw,id=f`, '-global', 'driver=nvram.esp32.efuse,property=drive,value=f',
      '-serial', `tcp:127.0.0.1:${puerto},server=on,wait=on`], { stdio: 'ignore' });
    this.arranques.push(descarga ? 'descarga' : 'normal');
    this.#resto = '';
    for (let k = 0; k < 600 && this.#q === q; k++) {  // con el ordenador ocupado, tarda en abrirse
      const s = await new Promise(r => { const x = net.connect(puerto, '127.0.0.1', () => r(x)); x.on('error', () => r(null)); });
      if (!s) { await espera(50); continue; }
      if (this.#q !== q) return s.destroy();
      this.#s = s.setNoDelay(true).on('error', () => {}).on('data', d => this.#q === q && this.#dice(d, descarga));
      return;
    }
  }
  #apaga() { this.#s?.destroy(); this.#q?.kill('SIGKILL'); this.#s = this.#q = null; }
  #dice(d, descarga) {
    if (descarga) return this.alNavegador(d);
    this.dicho += d.toString('latin1');
    // Las manías de QEMU (las cuenta placa.test.mjs): si se cae antes de empezar, o si se reinicia
    // por su cuenta, se apaga y se vuelve a encender.
    const esta = this.dicho.slice(this.desde), empezo = esta.includes('I ESP32');
    if (/Guru Meditation|assert failed|Stack canary/.test(esta.slice(-3000)) && empezo) this.caida = this.dicho.slice(-1500);
    else if (/Guru Meditation|assert failed|Stack canary|SW_CPU_RESET/.test(esta.slice(-3000))) return void this.#arranca(false);
    // Lo que el chip dice antes del programa va a otra velocidad: llega hecho basura, sin líneas.
    if (this.#basura) {
      this.#basura = Buffer.concat([this.#basura, d]);
      const k = this.#basura.indexOf('I ESP32');
      if (k < 0) return;
      d = Buffer.concat([Buffer.from([0, 0xf8, 0xe0, 0x1c, 0xc3, 0x80, 0xfe]), this.#basura.subarray(k)]);
      this.#basura = null;
    }
    this.alNavegador(d);
  }
  #arranca(descarga) {
    this.desde = this.dicho.length;
    this.#basura = descarga || this.abierto === 115200 ? null : Buffer.alloc(0);
    return this.#cola = this.#cola.then(() => this.#enciende(descarga));
  }

  // ---- el puerto
  async abre(baudios) {
    if (this.ocupado) return 'ocupado';
    this.abierto = baudios;
    this.#dtr = this.#rts = true;  // como al abrirlo de verdad: las dos a la vez, que no hacen nada
    if (!this.#q) await this.#arranca(false);
  }
  cierra() { this.abierto = 0; }
  async escribe(b64) {
    if (this.lento && this.abierto > 115200 && this.arranques.at(-1) === 'descarga') return;  // un cable malo
    const d = Buffer.from(b64, 'base64');
    if (this.arranques.at(-1) === 'normal') this.ordenes.push(...d.toString().split('\n').filter(Boolean));
    await this.#cola;
    this.#s?.write(d);
  }
  // DTR y RTS mandan sobre BOOT y el reinicio con dos transistores: juntas no hacen nada. Un
  // condensador retrasa el despertar, y es entonces cuando el chip mira si BOOT está bajado.
  async senales({ dataTerminalReady: dtr = this.#dtr, requestToSend: rts = this.#rts }) {
    const abajo = this.#rts && !this.#dtr, baja = rts && !dtr;
    this.#dtr = dtr; this.#rts = rts;
    if (baja && !abajo) { this.#apaga(); this.alNavegador(null); }
    if (abajo && !baja) espera(10).then(() => this.#arranca((this.#dtr && !this.#rts && !this.sinBoot) || this.boot));
  }
  cae() { return this.#arranca(false); }  // un bajón de corriente
  async desenchufa() { this.#apaga(); this.abierto = 0; await this.contexto.pages()[0].evaluate(() => window.elPuerto.seVa()); }
  fin() { this.#apaga(); fs.rmSync(this.carpeta, { recursive: true, force: true }); }

  // ---- lo que hace la persona: mirar la placa, y hablarle por su cuenta
  di(orden) { this.#s?.write(orden + '\n'); }
  async cristal() {  // apaisado: 40x30 muestras, una de cada 8 píxeles
    const van = this.dicho.length;
    this.di('!cristal');
    const m = await hasta('que se vea el cristal', () => {
      const f = [...this.dicho.slice(van).matchAll(/^m (\d+) (\w{120})\r?$/gm)];
      return f.length >= 40 && f;
    });
    const c = [];
    for (const [, y, f] of m) c[y] = Array.from({ length: 30 }, (_, x) => parseInt(f.substr(x * 4, 4), 16));
    return Array.from({ length: 30 }, (_, y) => Array.from({ length: 40 }, (_, x) => c[x][29 - y])
      .map(v => [(v >> 11) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31]));
  }

  // Pone el puerto en la página que se abra en este contexto.
  async conecta(contexto) {
    this.contexto = contexto;
    let cola = Promise.resolve();
    this.alNavegador = d => {
      const p = contexto.pages()[0], b = d && d.toString('base64');
      cola = cola.then(() => p.evaluate(b => window.elPuerto.llega(b), b)).catch(() => {});
    };
    await contexto.exposeBinding('alChip', async (_, que, dato) => this[que] instanceof Function ? await this[que](dato) : this[que]);
    await contexto.addInitScript(() => {
      const falla = (hace, dice, nombre) => new DOMException(`Failed to execute '${hace}' on 'SerialPort': ${dice}`, nombre);
      class Puerto {
        readable = null; writable = null; #entra; #hay = true;
        getInfo() { return { usbVendorId: 0x1a86, usbProductId: 0x7523 }; }
        async open({ baudRate }) {
          if (this.readable) throw falla('open', 'The port is already open.', 'InvalidStateError');
          if (!this.#hay || await window.alChip('abre', baudRate)) throw falla('open', 'Failed to open serial port.', 'NetworkError');
          this.#lee();
          this.writable = new WritableStream({ write: d => this.#hay ? window.alChip('escribe', btoa(Array.from(d, x => String.fromCharCode(x)).join(''))) : Promise.reject(new DOMException('The device has been lost.', 'NetworkError')) });
        }
        #lee() { this.readable = new ReadableStream({ start: c => { this.#entra = c; } }); }
        async close() {
          if (!this.readable) throw falla('close', 'The port is already closed.', 'InvalidStateError');
          if (this.readable.locked || this.writable?.locked) throw new TypeError('Cannot cancel a locked stream');
          this.readable = this.writable = null;
          await window.alChip('cierra');
        }
        async setSignals(s) {
          if (!this.readable) throw falla('setSignals', 'The port is closed.', 'InvalidStateError');
          await window.alChip('senales', s);
        }
        llega(b64) {
          if (!this.readable) return;
          if (b64) return this.#entra.enqueue(Uint8Array.from(atob(b64), c => c.charCodeAt(0)));
          const viejo = this.#entra;  // al reiniciarse el chip, el cable hace ruido
          this.#lee();
          viejo.error(new DOMException('Framing error', 'FramingError'));
        }
        seVa() {
          this.#hay = false;
          const viejo = this.#entra;
          this.readable = this.writable = null;
          viejo?.error(new DOMException('The device has been lost.', 'NetworkError'));
          window.elPuerto = new Puerto;
          const e = new Event('disconnect');
          Object.defineProperty(e, 'target', { value: this });
          navigator.serial.dispatchEvent(e);
        }
      }
      window.elPuerto = new Puerto;
      const serie = Object.assign(new EventTarget, {
        pedidos: [],
        async requestPort(que) {
          serie.pedidos.push(que);
          if (!await window.alChip('elige')) throw new DOMException("Failed to execute 'requestPort' on 'Serial': No port selected by the user.", 'NotFoundError');
          return window.elPuerto;
        },
      });
      Object.defineProperty(navigator, 'serial', { value: serie });
    });
  }
}
