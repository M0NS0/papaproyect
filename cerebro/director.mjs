// Demiurgo · director.mjs — cuándo interviene la IA en una placa, y qué se le cuenta.
//
// El chip cumple las leyes 32 veces por segundo sin ayuda de nadie. La IA entra cuando hay algo
// que decidir: la persona pide, contesta, toca o pulsa el botón; el universo se agota; algo no
// se entendió; o hace rato que nadie dice nada. Si no hay nadie delante, cada vez más despacio.
//
// Vale igual en Node, con el cerebro, que en un navegador, con la página de Gemini.

// Lo que ha impedido pensar, ya contado para la persona.
export class SinMente extends Error {}

export const VOLVER = `# Volver

Cuando termines, te volverán a llamar si la persona hace algo o dentro de unos minutos. Si tienes un plan con tiempos (una historia en actos, un juego que hay que arbitrar, algo que quieres ver cómo acaba), pide antes la vez con una última línea \`# vuelve 60\`: son segundos, de 20 a 1800. No lo uses por costumbre: los reflejos ya hacen que el universo siga solo.`;

const MINUTO = 60_000;
const DESCANSO = 60 * MINUTO;        // lo más que se separan las intervenciones a solas
const COMIENZA = /^\s*(UNIVERSO|MUNDO|ESCENA)\b/i;
const decimal = v => v < 1 ? v.toFixed(2) : Math.round(v);

const MOTIVOS = {
  pide: t => `LA PERSONA PIDE\n${t}`,
  respuesta: () => 'La persona acaba de responder. Sigue tú.',
  boton: () => 'La persona ha pulsado el botón de la placa: quiere una sorpresa. Haz un universo nuevo que no se parezca a los últimos.',
  toques: () => 'La persona está tocando la pantalla y no ha pedido nada más. Contéstale con algo que pase, a ser posible allí donde toca.',
  relevo: () => 'Este universo ha dado de sí: ya casi nada cambia. Transfórmalo o haz uno nuevo que no se parezca a los últimos.',
  nace: () => 'Acabas de llegar a esta placa. Haz un universo para empezar, que tenga algo que ver con el momento del día o del año y no se parezca a los últimos.',
  cita: () => 'Pediste volver ahora. Mira cómo va y sigue con tu plan.',
  sola: () => 'Nadie ha pedido nada. Decide tú: un giro pequeño, una pregunta, un universo nuevo si este ya ha dado de sí, o nada (`# sigue`).',
  errores: () => 'Corrige lo que no se entendió. No añadas nada más.',
};

// Parte en líneas un texto que llega a trozos.
export function renglones(alLinea) {
  let resto = '';
  return {
    mete(t) {
      const l = (resto + t).split('\n');
      resto = l.pop();
      l.forEach(alLinea);
    },
    fin() { if (resto) alLinea(resto); resto = ''; },
  };
}

export class Director {
  leyes = [];                                // [{t, piden}]: piden = lo que dijo la persona
  hechos = []; errores = []; toques = [];    // lo que la IA aún no sabe
  parte = { t: '', vivo: false };
  #turno = null; #solas = 0; #proxima = Infinity; #cita = 0; #nace = 0;
  #persona = 0; #dictado = 0; #toque = 0; #turnoFin = 0; #corregible = false; #atenta = null;

  constructor({ mente, memoria, avisa, cada, miran }) {
    Object.assign(this, { mente, memoria, avisa, cada: cada * MINUTO, miran });
  }
  ritmo(minutos) { this.cada = minutos * MINUTO; this.#programa(); }  // 0: solo cuando la llamen
  get id() { return this.placa.id; }
  get viva() { return !!this.placa?.viva; }
  ficha() {
    const { id, w, h, redonda, tactil, brillo, nombre, signos, porCable } = this.placa;
    return { id, w, h, redonda, tactil, brillo, nombre, signos, porCable, leyes: this.leyes, parte: this.parte };
  }
  #cuenta(que, datos) { this.avisa({ que, id: this.id, ...datos }); }
  #informa(t, vivo = false) {
    this.parte = { t, vivo };
    this.#cuenta('parte', this.parte);
  }

  // ---- la placa llega, o vuelve
  adopta(placa) {
    this.placa = placa;
    const mia = f => (...a) => { if (this.placa === placa) f(...a); };
    placa.on('hola', mia(() => this.#recibe()));
    placa.on('universo', mia(nombre => this.#cuenta('nombre', { nombre })));
    placa.on('signos', mia(signos => this.#cuenta('signos', { signos, nombre: placa.nombre })));
    placa.on('falta', mia(t => {
      if (this.errores.length < 12 && !this.errores.includes(t)) this.errores.push(t);
      this.#cuenta('falta', { t });
    }));
    placa.on('respuesta', mia((opcion, pregunta) => this.responde(opcion, pregunta)));
    placa.on('toque', mia((x, y) => {
      this.toques.push([x, y]);
      this.#presente();
      this.#toque = this.#persona;
      this.#cuenta('toque', { x, y });
    }));
    placa.on('boton', mia(() => this.interviene('boton')));
    placa.on('relevo', mia(() => {
      // Si hace mucho que no hay nadie, que elija la placa otro de su memoria: es gratis.
      if (Date.now() - this.#persona < 30 * MINUTO) this.interviene('relevo');
    }));
    placa.on('carga', mia(() => {  // la placa ha cambiado de universo por su cuenta
      this.#suelta();
      this.#limpia();
      placa.manda('!leyes');
    }));
    placa.on('leyes', mia(l => {
      // Solo cuenta las de los universos que lleva dentro; las que se dictaron desde aquí ya se saben.
      if (l.length) this.leyes = l.map(t => ({ t, piden: /^\s*#/.test(t) }));
      else if (!this.leyes.some(x => COMIENZA.test(x.t) && x.t.includes(`"${placa.nombre}"`))) this.leyes = placa.nombre ? [{ t: `UNIVERSO "${placa.nombre}"`, piden: false }] : [];
      this.#cuenta('leyes', { leyes: this.leyes, nombre: placa.nombre });
    }));
    this.#recibe();
  }
  #recibe() {
    const d = new Date();
    this.#suelta();
    this.#atenta = !this.mente.impide();
    this.placa.manda(`!atento ${+this.#atenta}\n!hora ${d.getHours()}:${d.getMinutes()}:${d.getSeconds()}\n!leyes`);
    if (this.cada && Date.now() - this.#turnoFin > 10 * MINUTO) this.#nace = Date.now() + 9000;  // tras la entradilla
    this.#programa();
  }
  #limpia() { this.hechos = []; this.errores = []; this.toques = []; }
  #presente() {  // hay alguien delante
    this.#persona = Date.now();
    this.#solas = 0;
    this.#programa();
  }
  #programa() {
    const ya = Date.now();
    this.#proxima = this.cada ? ya + Math.min(this.cada * 2 ** this.#solas, Math.max(this.cada, DESCANSO)) : Infinity;
  }

  // ---- lo que hace la persona desde la página o el terminal
  pide(texto) { return this.interviene('pide', texto.slice(0, 1000)); }
  responde(opcion, pregunta, enLaPlaca = true) {
    this.hechos.push(`A «${pregunta}» ha respondido «${opcion}».`);
    this.#cuenta('respuesta', { opcion, pregunta });
    if (!enLaPlaca) this.placa.manda('CALLA');
    return this.interviene('respuesta');
  }
  dicta(texto) {  // Génesis escrito a mano, o un universo de la memoria
    this.para();
    this.#presente();
    const lineas = texto.split('\n').map(l => l.trimEnd()).filter(l => l.trim()).slice(0, 300);
    if (lineas.some(l => COMIENZA.test(l))) this.#limpia(), this.#olvida();
    for (const l of lineas) this.#apunta(l, /^\s*#/.test(l));
    this.placa.manda(lineas.filter(l => !/^\s*[#!]/.test(l)).join('\n'));
  }
  para() {
    if (!this.#suelta()) return;
    this.#olvida();
    this.placa.manda('!piensa 0');
  }
  #olvida() {  // que no se cumpla lo que estuviera esperando su turno
    this.placa.olvida();
    this.#cuenta('olvida');
  }
  #suelta() {  // deja a medias lo que la IA estuviera diciendo
    if (!this.#turno) return false;
    this.#turno.abort();
    this.#turno = null;
    this.#turnoFin = Date.now();
    this.placa.descarta();
    this.#informa('Parado. Lo dictado hasta ahora se cumple.');
    return true;
  }

  // ---- el reloj: una vez por segundo
  late() {
    if (!this.viva) return;
    const ya = Date.now(), atenta = !this.mente.impide();
    if (atenta !== this.#atenta) this.placa.manda(`!atento ${+(this.#atenta = atenta)}`);
    if (!atenta || this.#turno) return;
    if (this.#nace && ya > this.#nace) return this.interviene('nace');
    if (this.errores.length && this.#corregible && ya - this.#dictado > 3000) return this.interviene('errores');
    if (this.toques.length && ya - this.#toque > 5000 && ya - this.#turnoFin > 1.5 * MINUTO && this.cada) return this.interviene('toques');
    if (ya > this.#proxima) return this.interviene(this.#cita ? 'cita' : 'sola');
  }

  // ---- la intervención
  #apunta(t, piden = false) {
    if (COMIENZA.test(t)) this.leyes = this.leyes.filter(l => l.piden).slice(-1);
    this.leyes.push({ t, piden });
    this.#cuenta('ley', { t, piden });
  }
  async interviene(motivo, texto = '') {
    const aSolas = ['sola', 'cita', 'nace', 'relevo', 'errores'].includes(motivo);
    if (this.#turno) {
      if (aSolas || motivo === 'toques') return;
      this.para();
    }
    if (!aSolas) this.#presente();
    this.#nace = 0;
    const no = this.mente.impide();
    if (no) return this.#informa(no);
    const turno = this.#turno = new AbortController(), placa = this.placa, mio = () => this.#turno === turno;
    this.#informa('Pensando…', true);
    placa.manda('!piensa 1');
    const foto = await placa.foto();
    if (!mio()) return;
    const antes = { hechos: this.hechos, errores: this.errores, toques: this.toques };
    const mensaje = `${this.#estado()}\n\n${MOTIVOS[motivo](texto)}`;
    if (texto) this.#apunta('# ' + texto.replace(/\s+/g, ' '), true), this.memoria.recuerda('peticiones', texto);
    this.#limpia();
    this.#corregible = false;
    this.#cita = 0;
    let lineas = 0, cita = 0;
    const r = renglones(l => {
      if (!mio() || !(l = l.trim())) return;
      const v = /^#\s*vuelve\s+(\d+)/i.exec(l);
      if (v) cita = Math.min(Math.max(+v[1], 20), 1800) * 1000;
      if (/^(#|```|!)/.test(l)) return;  // las órdenes para la placa no son cosa de la IA
      if (!lineas++) this.#informa('Dictando las leyes…', true);
      const u = /^\s*(?:UNIVERSO|MUNDO|ESCENA)\s+"(.+?)"/i.exec(l);
      if (u) this.memoria.recuerda('universos', u[1]);
      this.#apunta(l);
      placa.manda(l);
    });
    let final;
    try {
      await this.mente.dicta({ mensaje, foto, signal: turno.signal, alTexto: t => r.mete(t) });
      r.fin();
      final = lineas ? `${lineas} ${lineas === 1 ? 'ley nueva' : 'leyes nuevas'}.` : 'Ha preferido no tocar nada.';
      this.#corregible = motivo !== 'errores';  // se corrige una vez, no en bucle
    } catch (e) {
      if (!mio()) return;
      final = this.mente.explica(e);
      if (!lineas) for (const k in antes) this[k] = [...antes[k], ...this[k]];  // la próxima vez sí lo sabrá
    }
    if (!mio()) return;
    this.#turno = null;
    this.#dictado = this.#turnoFin = Date.now();
    placa.manda('!piensa 0');
    this.#informa(final);
    if (motivo === 'sola' || motivo === 'nace' || motivo === 'relevo') this.#solas++;
    this.#programa();
    // La cita se respeta si hay alguien para verla; si no, manda el ritmo de estar a solas.
    if (cita && this.cada && this.#dictado - this.#persona < 10 * MINUTO) this.#cita = 1, this.#proxima = this.#dictado + cita;
  }
  #estado() {
    const { w, h, redonda, tactil, nombre, alguien, signos: s } = this.placa, d = new Date();
    const toca = tactil ? 'se toca con el dedo' : this.miran() ? 'la persona la toca desde su móvil o su ordenador' : 'no es táctil: no hagas preguntas ni juegos de tocar';
    const l = [`PANTALLA ${w}x${h}${redonda ? ' redonda (las esquinas no se ven)' : ''}, ${toca}. Son las ${d.getHours()}:${String(d.getMinutes()).padStart(2, '0')} del ${d.toLocaleDateString('es', { weekday: 'long', day: 'numeric', month: 'long' })}.`];
    if (s) {
      l.push(`UNIVERSO "${nombre}", ${s.tiempo} segundos de vida, ${s.calor} °C, cambio ${s.cambio}%${s.quieto > 4 ? `, ${s.quieto} s sin que pase nada` : ''}${s.sala < 100 ? `, luz de la habitación ${s.sala}` : ''}.`,
        'MATERIAS ' + (s.materias.map(([n, v]) => `${n} ${decimal(v)}%`).join(', ') || 'ninguna'),
        'CRIATURAS ' + (s.seres.map(([n, v]) => `${n} ${v}`).join(', ') || 'ninguna'));
    }
    if (alguien) l.push('QUIEN VIVE AHÍ ' + alguien);
    const c = this.leyes.map(x => x.t).join('\n');
    l.push('LEYES YA ESCRITAS (las líneas con # son lo que ha ido pidiendo la persona)', c.length > 6000 ? c.slice(0, 1500) + '\n…\n' + c.slice(-4400) : c);
    if (this.errores.length) l.push('ERRORES', ...this.errores);
    const t = this.toques, hechos = this.hechos.slice(-6);
    if (t.length) hechos.push(`Ha tocado la pantalla ${t.length === 1 ? 'una vez' : t.length + ' veces'}, la última en ${t.at(-1).join(' ')}.`);
    if (hechos.length) l.push('LA PERSONA', ...hechos);
    const { peticiones, universos } = this.memoria;
    if (peticiones.length) l.push('LO QUE HA PEDIDO ÚLTIMAMENTE: ' + peticiones.slice(-8).join(' / '));
    if (universos.length) l.push('TUS ÚLTIMOS UNIVERSOS: ' + universos.slice(-10).join(' / '));
    return l.join('\n');
  }
}

// ---------------------------------------------------------------- los mandos de la página
// Lo que la persona hace con una placa desde la página: {haz, texto, ...}. No se fía de nada.
export const mal = (estado, t) => { throw Object.assign(new Error(t), { estado }); };
export const texto = (d, k, max) => typeof d[k] === 'string' ? d[k].slice(0, max) : '';
const atomo = (v, max) => Math.min(Math.max(Math.round(+v) || 0, 0), max - 1);
export async function mando(dir, d) {
  if (!dir?.viva) mal(404, 'Esa placa no está conectada.');
  const t = texto(d, 'texto', 12_000), { placa } = dir;
  switch (d.haz) {
    case 'pide': if (t.trim()) dir.pide(t.trim()); break;
    case 'dicta': dir.dicta(t); break;
    case 'para': dir.para(); break;
    case 'responde': dir.responde(t, texto(d, 'pregunta', 200), false); break;
    case 'siguiente': placa.manda('!siguiente'); break;
    case 'dedo':  // toca en la placa donde han tocado en la página, o cambia lo que vierte el dedo
      if (d.orden) placa.manda('DEDO ' + texto(d, 'orden', 100).replace(/[\r\n]/g, ' '));
      else placa.manda(`!dedo ${atomo(d.x, placa.w)} ${atomo(d.y, placa.h)} ${+!!d.pulsa}`);
      break;
    case 'brillo': placa.manda(`!brillo ${Math.min(Math.max(Math.round(+d.valor) || 1, 1), 100)}`); break;
    case 'guarda': {
      const id = texto(d, 'nombre', 80).normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 30);
      if (!id || !t.trim()) mal(400, 'Falta el nombre o el universo.');
      const dice = new Promise(si => {
        const oye = x => { if (/^(guardado$|no se )/.test(x)) acaba(x); };
        const acaba = x => { clearTimeout(tope); placa.off('info', oye); si(x); };
        const tope = setTimeout(acaba, 8000, 'La placa no contesta.');
        placa.on('info', oye);
      });
      placa.manda(`!guarda ${id}\n${t.split('\n').filter(l => !/^\s*!/.test(l)).join('\n')}\n!fin`);
      const que = await dice;
      if (que !== 'guardado') mal(507, que);
      break;
    }
    default: mal(400, 'No sé hacer eso.');
  }
}
