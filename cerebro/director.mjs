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

// Cómo se ensaya un universo antes de enseñarlo.
const ENSAYO = (borrador, r, parecida) => `ENSAYO: esto es lo que acabas de escribir. Todavía no lo ha visto nadie.
${borrador.join('\n')}

${r.errores.length ? `NO SE ENTENDIÓ\n${r.errores.join('\n')}\n\n` : ''}La imagen son cuatro fotos de tu universo, de izquierda a derecha y de arriba abajo: ${r.momentos.map(s => `a los ${s} s`).join(', ')}.
${r.notas.join('\n')}${parecida ? `\nSe parece mucho a «${parecida}», que ya hiciste.` : ''}${r.vacio ? '\nCasi no se ve nada.' : ''}

Míralo como quien pasa por delante, no como quien lo ha escrito. ¿Se entiende en un segundo? ¿Hay algo a lo que se te vayan los ojos? ¿Se ve lo que querías? ¿Está vivo a los 60 segundos? ¿Lo enseñarías con orgullo?
- Si sí, contesta solo \`# vale\`.
- Si se puede mejorar, escribe el universo entero otra vez, corregido.
- Si la idea no funciona, tírala y escribe otra.`;

const espera = ms => new Promise(r => setTimeout(r, ms));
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
  gusta: () => 'Acaba de dejarte un corazón: el dedo quieto encima. Es lo mejor que te puede pasar. Piensa qué ha visto justo ahí y apúntalo (`# aprendo: …`). Luego agradéceselo con algo pequeño que pase en ese sitio, sin estropear lo que le ha gustado.',
  nogusta: () => 'La persona ha dicho que esto no le gusta. Piensa por qué, apunta lo que aprendes (`# aprendo: …`) y haz un universo nuevo que vaya por otro lado.',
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
  #corazon = 0; #hola = 0; #relevo = false; #obra = null;

  // El diario y el taller son opcionales: sin ellos dicta de memoria y a la primera.
  constructor({ mente, memoria, avisa, cada, miran, diario = null, taller = null, pausa = 200 }) {
    Object.assign(this, { mente, memoria, avisa, cada: cada * MINUTO, miran, diario, taller, pausa });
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
    placa.on('universo', mia(nombre => {
      const o = this.#obra;  // quien vive ahí también se inventa mundos por su cuenta
      if (o && o.nombre !== nombre && Date.now() - o.cuando > 20_000) this.#cierra('fin');
      this.#cuenta('nombre', { nombre });
    }));
    placa.on('signos', mia(signos => this.#cuenta('signos', { signos, nombre: placa.nombre })));
    placa.on('falta', mia(t => {
      if (this.errores.length < 12 && !this.errores.includes(t)) this.errores.push(t);
      this.#cuenta('falta', { t });
    }));
    placa.on('respuesta', mia((opcion, pregunta) => this.responde(opcion, pregunta)));
    placa.on('toque', mia((x, y) => {
      this.toques.push([x, y]);
      this.#senal('toque');
      this.#presente();
      this.#toque = this.#persona;
      this.#cuenta('toque', { x, y });
    }));
    placa.on('gusta', mia((x, y, que) => this.gusta(x, y, que)));
    placa.on('boton', mia(() => {
      this.#cierra('salta');
      this.interviene('boton');
    }));
    placa.on('relevo', mia(() => {
      this.#relevo = true;
      // Si hace mucho que no hay nadie, que elija la placa otro de su memoria: es gratis.
      if (Date.now() - this.#persona < 30 * MINUTO) this.interviene('relevo');
    }));
    placa.on('carga', mia(() => {  // la placa ha cambiado de universo: lo ha pedido la persona, o se acababa solo
      this.#cierra(this.#relevo || Date.now() - this.#hola < 20_000 ? 'fin' : 'salta');
      this.#relevo = false;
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
    this.#hola = Date.now();
    this.#atenta = !this.mente.impide();
    this.placa.manda(`!atento ${+this.#atenta}\n!hora ${d.getHours()}:${d.getMinutes()}:${d.getSeconds()}\n!leyes`);
    if (this.cada && Date.now() - this.#turnoFin > 10 * MINUTO) this.#nace = Date.now() + 9000;  // tras la entradilla
    this.#programa();
  }
  #limpia() { this.hechos = []; this.errores = []; this.toques = []; }
  // ---- lo que le pasa a la obra que hay puesta. Las que no ha hecho la mente también enseñan.
  #senal(que, dato) {
    if (!this.diario) return;
    if (!this.#obra || this.#obra.fin) this.#obra = this.diario.empieza({ nombre: this.placa.nombre, mia: false, leyes: this.#codigo() });
    this.diario.pasa(this.#obra, que, dato);
  }
  #cierra(como) {
    if (this.#obra && !this.#obra.fin) this.diario.acaba(this.#obra, como);
    this.#obra = null;
  }
  #codigo() { return this.leyes.filter(l => !l.piden).map(l => l.t).join('\n'); }
  gusta(x, y, que = '') {
    const el = !!que && this.placa.alguien?.split(' ')[0] === que;
    this.hechos.push(x == null ? 'Ha pulsado el corazón: esto le gusta.' : `Ha dejado el dedo quieto en ${x} ${y}, sobre ${el ? 'ti' : `«${que}»`}: un corazón. Eso le gusta.`);
    this.#senal('corazon', el ? 'ti' : que || 'todo');
    this.#presente();
    this.#corazon = this.#persona;
    this.#cuenta('gusta', { x, y, t: que });
  }
  nogusta() {
    if (!this.#obra) this.#senal('toque');
    this.#cierra('nogusta');
    return this.interviene('nogusta');
  }
  guarda() { this.#senal('guarda'); }
  #presente() {  // hay alguien delante
    this.#persona = Date.now();
    this.#solas = 0;
    this.#programa();
  }
  #programa() {
    const ya = Date.now();
    this.#proxima = this.cada ? ya + Math.min(this.cada * 2 ** this.#solas, Math.max(this.cada, DESCANSO)) : Infinity;
  }

  // La placa se ha ido y la persona sigue en otra pantalla: lo que había puesto sigue allí.
  hereda(otro) {
    this.#suelta();
    this.leyes = [...otro.leyes];
    this.#obra = otro.#obra;
    this.#persona = otro.#persona;
    this.#turnoFin = Date.now();  // no hace falta que nazca nada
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
    if (lineas.some(l => COMIENZA.test(l))) this.#limpia(), this.#olvida(), this.#cierra('fin');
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
    if (!this.viva || this.placa.dormida) return;
    const ya = Date.now(), atenta = !this.mente.impide();
    if (atenta !== this.#atenta) this.placa.manda(`!atento ${+(this.#atenta = atenta)}`);
    if (!atenta || this.#turno) return;
    if (this.#nace && ya > this.#nace) return this.interviene('nace');
    if (this.errores.length && this.#corregible && ya - this.#dictado > 3000) return this.interviene('errores');
    if (this.#corazon && ya - this.#corazon > 4000 && ya - this.#turnoFin > MINUTO / 2 && this.cada) return this.interviene('gusta');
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
    const aSolas = ['sola', 'cita', 'nace', 'relevo', 'errores'].includes(motivo), espontanea = aSolas || motivo === 'toques' || motivo === 'gusta';
    if (this.#turno) {
      if (espontanea) return;
      this.para();
    }
    if (!aSolas) this.#presente();
    this.#nace = 0;
    this.#corazon = 0;
    const no = this.mente.impide() || (espontanea && this.mente.frena?.());
    if (no) return this.#programa(), this.#informa(no);
    const turno = this.#turno = new AbortController(), placa = this.placa, mio = () => this.#turno === turno;
    this.#informa('Pensando…', true);
    placa.manda('!piensa 1');
    const foto = await placa.foto();
    if (!mio()) return;
    const antes = { hechos: this.hechos, errores: this.errores, toques: this.toques };
    // Si crea porque quiere y tiene diario, unas veces va sobre seguro y otras salta al vacío.
    const libre = ['sola', 'nace', 'relevo', 'boton'].includes(motivo) && this.diario?.propon();
    const encargo = MOTIVOS[motivo](texto) + (libre ? `\nSi haces un universo nuevo: ${libre.texto}` : '');
    const mensaje = `${this.#estado()}\n\n${encargo}`;
    if (texto) {
      this.#apunta('# ' + texto.replace(/\s+/g, ' '), true);
      this.memoria.recuerda('peticiones', texto);
      if (this.#obra) this.#senal('pide', texto);
    }
    this.#limpia();
    this.#corregible = false;
    this.#cita = 0;
    let lineas = 0, cita = 0, borrador = null;
    const notas = {};
    const dicta = l => {
      if (!lineas++) this.#informa('Dictando las leyes…', true);
      const u = /^\s*(?:UNIVERSO|MUNDO|ESCENA)\s+"(.+?)"/i.exec(l);
      if (u) {
        this.#relevo = false;
        this.memoria.recuerda('universos', u[1]);
        if (this.diario) this.#cierra('fin'), this.#obra = this.diario.empieza({ ...notas, nombre: u[1], modo: libre?.modo || motivo });
      }
      this.#apunta(l);
      placa.manda(l);
    };
    const r = renglones(l => {
      if (!mio() || !(l = l.trim())) return;
      const v = /^#\s*vuelve\s+(\d+)/i.exec(l);
      if (v) cita = Math.min(Math.max(+v[1], 20), 1800) * 1000;
      if (this.diario?.constructor.lee(l, notas)) return;
      if (/^(#|```|!)/.test(l)) return;  // las órdenes para la placa no son cosa de la IA
      if (this.taller && !lineas && !borrador && COMIENZA.test(l)) borrador = [], this.#informa('Escribiendo un universo…', true);
      if (borrador) borrador.push(l);
      else dicta(l);
    });
    let final;
    try {
      await this.mente.dicta({ mensaje, foto, signal: turno.signal, alTexto: t => r.mete(t) });
      r.fin();
      if (mio() && borrador) {
        const e = await this.#ensaya(borrador, notas, encargo, turno.signal, mio);
        for (const l of e.lineas) {  // con calma: verlo nacer es parte de la gracia
          if (!mio()) return;
          dicta(l);
          await espera(Math.min(this.pausa, 8000 / e.lineas.length));
        }
        if (this.#obra && e.huella) this.#obra.huella = e.huella;
      }
      if (mio() && this.diario) {
        this.diario.aprende(notas);
        if (this.#obra?.mia) this.#obra.leyes = this.#codigo().slice(0, 2500);
      }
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
  // Lo prueba en el taller, se lo enseña a quien lo ha escrito y le deja corregirlo o tirarlo.
  async #ensaya(borrador, notas, encargo, signal, mio) {
    let mejor = null;
    for (let vuelta = 0; ; vuelta++) {
      this.#informa(vuelta ? 'Ensayando la versión corregida…' : 'Ensayando lo que ha escrito, antes de enseñarlo…', true);
      let r;
      try { r = await this.taller.ensaya(borrador, this.placa, signal); }
      catch (e) {
        if (signal.aborted) throw e;
        return { lineas: borrador };  // sin taller se dicta tal cual
      }
      if (!mio()) return { lineas: [] };
      const mal = r.errores.length + (r.vacio ? 10 : 0);
      if (!mejor || mal <= mejor.mal) mejor = { lineas: borrador, huella: r.huella, mal };
      if (vuelta === 2 || (vuelta && !mal)) return mejor;
      this.#informa('Mirando cómo ha quedado…', true);
      const otro = [], suyas = {};
      const lee = renglones(l => {
        if (!(l = l.trim()) || this.diario?.constructor.lee(l, suyas) || /^(#|```|!)/.test(l)) return;
        if (otro.length || COMIENZA.test(l)) otro.push(l);
      });
      try {
        await this.mente.dicta({
          mensaje: `${encargo}\n${notas.idea ? `\nTU IDEA: ${notas.idea}\n` : ''}\n${ENSAYO(borrador, r, this.diario?.parecida(r.huella)?.nombre)}`,
          foto: r.hoja, signal, alTexto: t => lee.mete(t),
        });
        lee.fin();
      } catch (e) {
        if (signal.aborted) throw e;
        return mejor;  // no ha podido mirarlo: se enseña lo que hay
      }
      if (otro.length < 2) return mejor;
      Object.assign(notas, suyas);
      borrador = otro;
    }
  }
  #estado() {
    const { w, h, redonda, tactil, nombre, alguien, signos: s } = this.placa, d = new Date();
    const toca = this.placa.enPagina ? 'en una página del ordenador de la persona, que hace de placa; se toca con el dedo o el ratón' : tactil ? 'se toca con el dedo' : this.miran() ? 'la persona la toca desde su móvil o su ordenador' : 'no es táctil: no hagas preguntas ni juegos de tocar';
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
    if (alguien && this.placa.version < 2) l.push('Esta placa lleva un programa antiguo: no entiende HABITANTE ve, dice, mira y compañía. Usa DI.');
    if (this.diario) return l.push('', this.diario.texto()), l.join('\n');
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
    case 'gusta': dir.gusta(); break;
    case 'nogusta': dir.nogusta(); break;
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
      dir.guarda();
      break;
    }
    default: mal(400, 'No sé hacer eso.');
  }
}
