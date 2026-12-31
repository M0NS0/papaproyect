// Demiurgo · taller.mjs — donde la mente ensaya antes de enseñar.
//
// Es el mismo motor que lleva la placa, compilado a WebAssembly, sin pantalla y a toda prisa: un
// minuto de universo en un par de segundos. Devuelve lo que no se entendió, cuatro fotos en una hoja
// y unas medidas.
import fs from 'node:fs';
import { hojaDeFotos } from './png.mjs';

const TPS = 32, N_ELEM = 16, N_ESP = 8, MOMENTOS = [3, 14, 32, 60];
const escribe = new TextEncoder(), lee = new TextDecoder();
const respira = () => new Promise(r => setImmediate(r));

export class Taller {
  #motor; #ruta;
  constructor(datos) { this.#ruta = datos; }
  async #abre() {
    const b = /"motor": "([A-Za-z0-9+/=]+)"/.exec(await fs.promises.readFile(this.#ruta, 'utf8'));
    if (!b) throw new Error('no encuentro el motor en ' + this.#ruta);
    return WebAssembly.compile(Buffer.from(b[1], 'base64'));
  }
  async ensaya(lineas, { w = 320, h = 240, redonda = false } = {}, signal) {
    const e = (await WebAssembly.instantiate(await (this.#motor ??= this.#abre()), {})).exports;
    if (!e.iniciar(w, h, 400, Math.random() * 2 ** 32 >>> 0)) throw new Error('no cabe esa pantalla');
    const u8 = () => new Uint8Array(e.memory.buffer), d = new Date(), buzon = e.buzon();
    const texto = p => { const u = u8(); return p ? lee.decode(u.subarray(p, u.indexOf(0, p))) : ''; };
    e.hora(d.getHours(), d.getMinutes(), d.getSeconds());
    e.redonda(redonda ? 1 : 0);
    let queda = escribe.encode(lineas.join('\n') + '\n');
    const errores = [], fotos = [], notas = [];
    for (let k = 0, m = 0; m < MOMENTOS.length; k++) {
      while (queda.length) {
        const b = queda.subarray(0, 1024);
        u8().set(b, buzon);
        const n = e.encola(b.length);
        queda = queda.subarray(n);
        if (n < b.length) break;
      }
      e.paso(4);
      for (let t; (t = e.evento());) if (t === 1) { const x = texto(e.texto()); errores.length < 12 && !errores.includes(x) && errores.push(x); }
      if (k % 4 === 3) await respira();  // mientras tanto hay que seguir atendiendo a las placas
      if (signal?.aborted) throw signal.reason;
      if ((k + 1) * 4 < MOMENTOS[m] * TPS) continue;
      fotos.push(u8().slice(e.pinta(), e.pinta() + w * h * 4));
      const s = new Float32Array(e.memory.buffer, e.signos(), N_ELEM + N_ESP + 8), z = N_ELEM + N_ESP, decimal = v => v < 1 ? v.toFixed(2) : Math.round(v);
      const materias = Array.from({ length: N_ELEM - 1 }, (_, i) => [texto(e.nombre(1 + i)), s[1 + i]]).filter(x => x[0] && x[1] > 0.02);
      const seres = Array.from({ length: N_ESP }, (_, i) => [texto(e.nombre(N_ELEM + i)), s[N_ELEM + i]]).filter(x => x[0] && x[1]);
      notas.push(`a los ${MOMENTOS[m]} s: ${[...materias.map(([n, v]) => `${n} ${decimal(v)}%`), ...seres.map(([n, v]) => `${v} ${n}`)].join(', ') || 'nada de nada'}; cambio ${Math.round(s[z])}%`);
      m++;
    }
    const cambia = [1, 2, 3].map(k => distinto(fotos[k - 1], fotos[k]));
    notas.push(`pantalla que cambia de una foto a la siguiente: ${cambia.map(v => Math.round(v * 100) + '%').join(', ')}`);
    const { colores, oscuro } = mira(fotos[2]);
    notas.push(`colores que se distinguen: ${colores}${oscuro > 0.6 ? `; casi negro, un ${Math.round(oscuro * 100)}%` : ''}`);
    return {
      errores, notas, momentos: MOMENTOS, huella: huella(fotos[2], w, h),
      vacio: colores < 3 && Math.max(...cambia) < 0.02,
      hoja: Buffer.from(await hojaDeFotos(fotos, w, h)).toString('base64'),
    };
  }
}
function distinto(a, b) {
  let n = 0, t = 0;
  for (let k = 0; k < a.length; k += 28) t++, n += Math.abs(a[k] - b[k]) + Math.abs(a[k + 1] - b[k + 1]) + Math.abs(a[k + 2] - b[k + 2]) > 60;
  return n / t;
}
function mira(f) {
  const cuantos = new Map();
  let negro = 0, t = 0;
  for (let k = 0; k < f.length; k += 12) {
    const c = f[k] >> 5 << 6 | f[k + 1] >> 5 << 3 | f[k + 2] >> 5;
    cuantos.set(c, (cuantos.get(c) || 0) + 1), t++;
    negro += f[k] + f[k + 1] + f[k + 2] < 60;
  }
  return { colores: [...cuantos.values()].filter(n => n > t * 0.004).length, oscuro: negro / t };
}
// La pantalla en 8 × 6 casillas y 16 tonos por color.
function huella(f, w, h) {
  let t = '';
  for (let j = 0; j < 6; j++) for (let i = 0; i < 8; i++) {
    const c = [0, 0, 0];
    let n = 0;
    for (let y = Math.floor(j * h / 6); y < (j + 1) * h / 6; y += 3) for (let x = Math.floor(i * w / 8); x < (i + 1) * w / 8; x += 3, n++) for (let q = 0; q < 3; q++) c[q] += f[(y * w + x) * 4 + q];
    t += c.map(v => Math.min(15, Math.round(v / n / 17)).toString(16)).join('');
  }
  return t;
}
