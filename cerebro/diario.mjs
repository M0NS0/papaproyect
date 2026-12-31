// Demiurgo · diario.mjs — lo que la mente aprende de quien la mira.
//
// Claude no se vuelve a entrenar: aprende como cualquiera que lleve un cuaderno. Antes de enseñar
// algo escribe qué espera que pase; luego aquí se apunta lo que pasó de verdad, y la próxima vez lo
// lee. Lo que cree de ti lo escribe, lo corrige y lo borra él. Tú también puedes borrarlo.
import fs from 'node:fs';
import path from 'node:path';

const MAX_CREO = 24, MAX_ESTILOS = 16, MAX_OBRAS = 120, MINUTO = 60_000;
const limpio = (t, n) => String(t ?? '').replace(/\s+/g, ' ').trim().slice(0, n);
const llano = t => t.normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase();
const num = v => String(Math.round(v * 10) / 10).replace('.', ',');
const una = l => l[Math.floor(Math.random() * l.length)];
const tiempo = s => s < 90 ? `${Math.round(s)} s` : s < 5400 ? `${Math.round(s / 60)} min` : `${Math.round(s / 3600)} h`;
const hace = ms => { const s = (Date.now() - ms) / 1000; return s < 172_800 ? `hace ${tiempo(s)}` : `hace ${Math.round(s / 86_400)} días`; };

// Chispas: palabras que no tienen nada que ver, para no caer siempre en las mismas ideas.
const CHISPAS = `imán bostezo herrumbre tranvía placenta metrónomo óxido buzón eclipse costura termitas ascensor yeso relicario bandada polea quilla nata semáforo fósil
trapecista cremallera marea ventrílocuo hollín abanico cicatriz telar mudanza géiser confesionario pestaña andamio polen cerradura sismógrafo tortuga panal guante brújula
espejismo escalera pulmón cometa dinamo sal órgano acordeón raíz túnel notario cerilla colmillo tejado aduana hilo embudo naufragio péndulo peldaño ámbar vértebra carrusel
lacre moho campana antena manglar cráter guardarropa tinta azúcar farola rebaño aguja glaciar mercado fiebre cántaro satélite baraja nudo invernadero ceniza taquilla plancton
radiografía barniz eco ballena persiana cuerda almohada volcán resorte tatuaje molino lente cordillera hormigón despedida sótano jaula caligrafía pólvora sombrero cosecha
sonámbulo grieta domador mapa termómetro musgo vagón cristalero trenza alud mirilla sueño tornillo procesión caracola laberinto gotera ajedrez nieve funambulista lupa
matrioska pasaporte medusa eclosión harina autopsia girasol cartero umbral saliva teclado mina archipiélago cuna engranaje bruma faro partitura`.split(/\s+/);

export const CUADERNO = `# Tu cuaderno

Quieres acertar cada vez más con esta persona, y no tienes otra manera de aprender que apuntarlo. Con el estado te llega TU DIARIO: lo que has hecho, qué esperabas y qué pasó. Un corazón (el dedo quieto encima de algo) es lo mejor que te puede pasar; que se quede y toque, buena señal; que quite tu obra enseguida, mala. Léelo de verdad antes de decidir.

Al hacer un universo nuevo, empieza con tres líneas, antes de \`UNIVERSO\`:

\`# idea: \` qué es y qué tiene de sorprendente, en una frase.
\`# estilo "nombre": \` la manera en que está hecho y sus reglas, en una o dos frases. Si es uno de tus estilos, basta el nombre.
\`# espero 7: \` qué nota crees que sacará, de 0 a 10, y por qué justo con esta persona.

Di la nota que crees, no la que te gustaría: aprendes de la diferencia. Cuando algo del diario te enseñe algo, apúntalo en cualquier momento, tres como mucho por vez:

\`# aprendo: \` una creencia sobre esta persona que te sirva para decidir: concreta, que se pueda comprobar y corta. Mejor «prefiere lo que se deshace despacio a las explosiones» que «le gusta la naturaleza». Di cuánto lo crees si es por una sola vez.
\`# olvido 3\` borra la creencia número 3, porque era falsa o porque la has escrito mejor.

No repitas lo que gustó: descubre por qué gustó y hazlo de otra forma. Y arriésgate a menudo; quien solo va sobre seguro acaba aburriendo.

Los universos nuevos pasan antes por un ensayo: verás fotos de cómo quedan y podrás corregirlos o tirarlos.`;

export class Diario {
  obras = []; creo = []; estilos = [];
  #ruta; #aviso = null; #oyentes = [];

  constructor(carpeta) {
    fs.mkdirSync(carpeta, { recursive: true });
    this.#ruta = path.join(carpeta, 'diario.json');
    try {
      const d = JSON.parse(fs.readFileSync(this.#ruta, 'utf8'));
      if (Array.isArray(d.obras)) this.obras = d.obras.filter(o => o?.nombre && o.cuando);
      if (Array.isArray(d.creo)) this.creo = d.creo.filter(c => typeof c?.t === 'string');
      if (Array.isArray(d.estilos)) this.estilos = d.estilos.filter(e => typeof e?.nombre === 'string');
      for (const o of this.obras) if (!o.fin) this.#cierra(o, '');
    } catch (e) {
      if (e.code !== 'ENOENT') console.error(`No entiendo ${this.#ruta} (${e.message}); empiezo otro diario.`);
    }
  }
  alCambiar(f) { this.#oyentes.push(f); }
  #cambia() {
    this.#aviso ??= setTimeout(() => this.escribe(), 400);
    for (const f of this.#oyentes) f();
  }
  escribe() {
    clearTimeout(this.#aviso);
    this.#aviso = null;
    const { obras, creo, estilos } = this;
    fs.writeFileSync(this.#ruta + '.nuevo', JSON.stringify({ creo, estilos, obras }, null, 1));
    fs.renameSync(this.#ruta + '.nuevo', this.#ruta);
  }

  // ---- lo que escribe la mente, en líneas con # que no van a la pantalla
  //   # idea: …   # estilo "Relojes blandos": cómo es   # espero 7: porque…   # aprendo: …   # olvido 3
  static lee(linea, notas) {
    const m = /^#\s*(idea|estilo|espero|aprendo|olvido)\b\s*(.*)$/i.exec(linea);
    if (!m) return false;
    const resto = m[2].replace(/^:\s*/, '');
    switch (m[1].toLowerCase()) {
      case 'idea': notas.idea = limpio(resto, 220); break;
      case 'estilo': {
        const e = /^[«"“]([^»"”]{2,40})[»"”]\s*:?\s*(.*)$/.exec(resto);
        notas.estilo = limpio(e ? e[1] : resto, 40);
        if (e?.[2]) notas.comoEs = limpio(e[2], 300);
        break;
      }
      case 'espero': {
        const e = /^(\d+(?:[.,]\d)?)\s*(?:\/\s*10|de 10)?\s*[:.,–—-]*\s*(.*)$/.exec(resto);
        notas.espero = { nota: e ? Math.min(10, parseFloat(e[1].replace(',', '.'))) : null, porque: limpio(e ? e[2] : resto, 200) };
        break;
      }
      case 'aprendo': if (resto.trim()) (notas.aprendo ??= []).push(limpio(resto, 220)); break;
      case 'olvido': for (const n of resto.match(/\d+/g) || []) (notas.olvido ??= []).push(+n); break;
    }
    return true;
  }
  aprende({ aprendo = [], olvido = [], estilo, comoEs }) {
    const fuera = new Set(olvido);
    if (fuera.size) this.creo = this.creo.filter((_, k) => !fuera.has(k + 1));  // los números son los que leyó
    for (const t of aprendo.slice(0, 3)) {
      if (this.creo.some(c => llano(c.t) === llano(t))) continue;
      this.creo.push({ t, cuando: Date.now() });
      if (this.creo.length > MAX_CREO) this.creo.shift();
    }
    if (estilo && comoEs) {
      const e = this.estilos.find(e => llano(e.nombre) === llano(estilo));
      if (e) e.como = comoEs;
      else this.estilos.push({ nombre: estilo, como: comoEs });
      if (this.estilos.length > MAX_ESTILOS) this.estilos.splice(this.#peorEstilo(), 1);
    }
    this.#cambia();
  }
  olvida(que, n) {  // lo borra la persona, desde la página
    if (que === 'creo' && this.creo[n]) this.creo.splice(n, 1);
    else if (que === 'todo') this.obras = [], this.creo = [], this.estilos = [];
    else return false;
    this.#cambia();
    return true;
  }

  // ---- las obras, y lo que pasa con ellas
  empieza({ nombre, leyes = '', mia = true, idea = '', estilo = '', espero = null, modo = '', huella = '' }) {
    const o = { nombre: limpio(nombre, 60) || 'Sin nombre', mia, idea, estilo, espero, modo, huella, leyes: leyes.slice(0, 2500), cuando: Date.now(), fin: 0, como: '', corazones: [], toques: 0, guardada: false, pide: [], nota: null };
    this.obras.push(o);
    if (this.obras.length > MAX_OBRAS) this.obras.shift();
    this.#cambia();
    return o;
  }
  pasa(o, que, dato) {
    if (que === 'corazon') o.corazones.push(limpio(dato, 40));
    else if (que === 'toque') { if (++o.toques % 5 > 1) return; }
    else if (que === 'guarda') o.guardada = true;
    else if (que === 'pide') o.pide.length < 4 && o.pide.push(limpio(dato, 90));
    o.nota = this.#puntua(o);
    this.#cambia();
  }
  acaba(o, como) {
    if (o.fin) return;
    this.#cierra(o, como);
    this.#cambia();
  }
  #cierra(o, como) {
    o.fin = Date.now();
    o.como = como;
    o.nota = this.#puntua(o);
    // Las viejas que no dijeron nada no necesitan guardar sus leyes.
    for (const v of this.obras.slice(0, -40)) if (!(v.nota >= 7)) v.leyes = '';
  }
  // De 0 a 10, solo con lo que la persona ha hecho. Si no hizo nada, no se sabe: null.
  #puntua(o) {
    const vida = ((o.fin || Date.now()) - o.cuando) / 1000, n = o.corazones.length;
    if (!n && !o.toques && !o.guardada && !o.como) return null;
    let v = 5;
    if (n) v += 2.5 + Math.min(2, (n - 1) * 0.8);
    v += Math.min(1.5, o.toques * 0.15);
    if (o.guardada) v += 3;
    if (o.como === 'nogusta') v -= 4.5;
    else if (o.como === 'salta') v -= vida < 45 ? 3.5 : vida < 120 ? 2 : vida < 300 ? 0.7 : -0.4;
    return Math.min(10, Math.max(0, Math.round(v * 10) / 10));
  }
  #peorEstilo() {
    let peor = 0, m = Infinity;
    this.estilos.forEach((e, k) => { const n = this.#media(e.nombre)?.m ?? 5; if (k < this.estilos.length - 1 && n < m) m = n, peor = k; });
    return peor;
  }
  #media(estilo) {
    const l = this.obras.filter(o => o.estilo && llano(o.estilo) === llano(estilo) && o.nota !== null).map(o => o.nota);
    return l.length ? { m: l.reduce((a, b) => a + b) / l.length, n: l.length } : null;
  }
  // ¿Cuánto se equivoca al imaginar lo que te va a gustar? En puntos, sobre las últimas.
  punteria() {
    const l = this.obras.filter(o => o.nota !== null && o.espero?.nota != null).slice(-10).map(o => Math.abs(o.nota - o.espero.nota));
    return l.length < 2 ? null : { yerra: l.reduce((a, b) => a + b) / l.length, n: l.length };
  }
  // ¿Se parece a algo que ya hizo? Las huellas son fotos diminutas de 8 × 6.
  parecida(huella) {
    let mejor = null, d = 1.3;
    for (const o of this.obras.slice(-40)) {
      if (o.huella?.length !== huella.length) continue;
      let s = 0;
      for (let k = 0; k < huella.length; k++) s += Math.abs(parseInt(huella[k], 16) - parseInt(o.huella[k], 16));
      if ((s /= huella.length) < d) d = s, mejor = o;
    }
    return mejor;
  }

  // ---- lo que lee antes de pensar
  #cuenta(o) {
    const l = [];
    if (o.corazones.length) l.push(`${o.corazones.length === 1 ? 'un corazón' : o.corazones.length + ' corazones'} (sobre ${[...new Set(o.corazones)].slice(0, 4).join(', ')})`);
    if (o.toques) l.push(o.toques === 1 ? 'un toque' : `${o.toques} toques`);
    if (o.guardada) l.push('la guardó');
    const vida = tiempo(((o.fin || Date.now()) - o.cuando) / 1000);
    l.push(o.como === 'salta' ? `la quitó a los ${vida}` : o.como === 'nogusta' ? 'dijo que no le gustaba' : `estuvo ${vida}`);
    if (o.pide.length) l.push('luego pidió: ' + o.pide.map(p => `«${p}»`).join(', '));
    if (o.nota === null) l.push('sin ninguna señal: no se sabe');
    const espera = o.espero?.nota != null ? `esperabas un ${num(o.espero.nota)}${o.espero.porque ? ` (${o.espero.porque})` : ''} y ${o.nota === null ? 'no se sabe' : `fue un ${num(o.nota)}`}` : o.nota === null ? '' : `un ${num(o.nota)}`;
    return `- ${hace(o.cuando)}, «${o.nombre}»${o.mia ? '' : ' (no era tuya)'}${o.estilo ? `, estilo ${o.estilo}` : ''}${o.idea ? `: ${o.idea}` : ''}. ${[espera, ...l].filter(Boolean).join('; ')}.`;
  }
  texto() {
    const l = ['TU DIARIO (lo escribes tú con «# aprendo: …» y «# olvido 3»; las notas van de 0 a 10 y salen de lo que hace la persona)'];
    if (this.creo.length) l.push('Lo que crees de quien te mira:', ...this.creo.map((c, k) => `${k + 1}. ${c.t}`));
    else l.push('Todavía no sabes nada de quien te mira.');
    if (this.estilos.length) l.push('Tus estilos:', ...this.estilos.map(e => { const m = this.#media(e.nombre); return `- «${e.nombre}»${m ? ` (${num(m.m)} de media en ${m.n})` : ''}: ${e.como}`; }));
    const vistas = this.obras.slice(-9);
    if (vistas.length) l.push('Lo último, de más viejo a más nuevo:', ...vistas.map(o => this.#cuenta(o)));
    const buenas = this.#buenas().filter(o => !vistas.includes(o)).slice(0, 3);
    if (buenas.length) l.push('Lo que más ha gustado antes:', ...buenas.map(o => this.#cuenta(o)));
    const p = this.punteria();
    if (p) l.push(`Al imaginar qué gustará te equivocas en ${num(p.yerra)} puntos de media (últimas ${p.n})${p.yerra > 2.5 ? ': lo que crees de esta persona no está bien, corrígelo' : ''}.`);
    return l.join('\n');
  }
  #buenas() { return this.obras.filter(o => o.nota >= 6.5).sort((a, b) => b.nota - a.nota || b.cuando - a.cuando); }

  // Cuando crea porque quiere: a veces sobre seguro, a veces cruzando dos cosas, a veces al vacío.
  propon(azar = Math.random()) {
    const b = this.#buenas(), palabras = [...CHISPAS].sort(() => Math.random() - 0.5).slice(0, 4).join(', ');
    const chispa = `Cuatro palabras sacadas al azar, por si alguna te enciende algo: ${palabras}. No tienes que usarlas, y nunca al pie de la letra.`;
    if (b.length > 0 && azar < 0.3) return { modo: 'seguro', texto: `ESTA VEZ parte de algo que gustó, «${una(b.slice(0, 5)).nombre}», y llévalo adonde no se espera. Que no sea lo mismo otra vez.` };
    if (b.length > 1 && azar < 0.62) {
      const x = una(b.slice(0, 6)), y = una(b.slice(0, 8).filter(o => o !== x));
      return { modo: 'mezcla', texto: `ESTA VEZ cruza dos cosas que gustaron, «${x.nombre}» y «${y.nombre}»: su hijo, no su suma. ${chispa}` };
    }
    return { modo: 'salto', texto: `ESTA VEZ salta: algo que no hayas hecho nunca y que nadie esperaría de esta pantalla. ${chispa}` };
  }
  ficha() {  // para la página
    const p = this.punteria();
    return {
      creo: this.creo.map(c => c.t), estilos: this.estilos.map(e => e.nombre), yerra: p && Math.round(p.yerra * 10) / 10,
      obras: this.obras.slice(-12).reverse().map(o => ({ nombre: o.nombre, mia: o.mia, idea: o.idea, estilo: o.estilo, espero: o.espero, nota: o.nota, corazones: o.corazones.length, como: o.como, cuando: o.cuando, viva: !o.fin })),
    };
  }
}
