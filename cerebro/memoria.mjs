// Demiurgo · memoria.mjs — lo que el cerebro recuerda de un día para otro: un solo archivo.
import fs from 'node:fs';
import path from 'node:path';

const HOY = () => new Date().toLocaleDateString('sv');  // 2026-12-25, en la hora de aquí

export class Memoria {
  #ruta; #aviso = null;
  gastos = { dia: HOY(), dolares: 0, veces: 0 };
  peticiones = [];  // lo que ha ido pidiendo la persona: sus gustos
  universos = [];   // los últimos que ha creado la IA, para no repetirse

  constructor(carpeta) {
    fs.mkdirSync(carpeta, { recursive: true });
    this.#ruta = path.join(carpeta, 'memoria.json');
    try {
      const d = JSON.parse(fs.readFileSync(this.#ruta, 'utf8'));
      if (d.gastos?.dolares >= 0) this.gastos = d.gastos;
      for (const k of ['peticiones', 'universos']) if (Array.isArray(d[k])) this[k] = d[k].filter(x => typeof x === 'string');
    } catch (e) {
      if (e.code !== 'ENOENT') console.error(`No entiendo ${this.#ruta} (${e.message}); empiezo de cero.`);
    }
  }
  gastado() {
    if (this.gastos.dia !== HOY()) this.gastos = { dia: HOY(), dolares: 0, veces: 0 };
    return this.gastos.dolares;
  }
  gasta(dolares) {
    this.gastado();
    this.gastos.dolares += dolares;
    this.gastos.veces++;
    this.#guarda();
  }
  recuerda(donde, texto) {
    const l = this[donde], t = texto.replace(/\s+/g, ' ').trim().slice(0, 160);
    if (!t) return;
    const k = l.indexOf(t);
    if (k >= 0) l.splice(k, 1);
    l.push(t);
    if (l.length > 30) l.shift();
    this.#guarda();
  }
  #guarda() { this.#aviso ??= setTimeout(() => this.escribe(), 300); }
  escribe() {
    clearTimeout(this.#aviso);
    this.#aviso = null;
    const { gastos, peticiones, universos } = this;
    fs.writeFileSync(this.#ruta + '.nuevo', JSON.stringify({ gastos, peticiones, universos }, null, 1));
    fs.renameSync(this.#ruta + '.nuevo', this.#ruta);  // nunca queda un archivo a medias
  }
}
