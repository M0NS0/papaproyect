// Demiurgo · pagina.mjs — el cerebro entero dentro de una página: Gemini a un lado, la placa por
// cable al otro, y el mismo director que usa cerebro/ en medio. web/index.html lo encuentra en
// window.CEREBRO y le habla igual que al otro.
import { Director, mando } from '../cerebro/director.mjs';
import { BAUDIOS, Placa } from '../cerebro/placa.mjs';
import { deBase64 } from '../cerebro/png.mjs';
import { Gemini } from './gemini.mjs';

const $ = id => document.getElementById(id), D = window.DEMIURGO;
const espera = ms => new Promise(r => setTimeout(r, ms));
const HOY = () => new Date().toLocaleDateString('sv');
const POR_SU_CUENTA = 6;  // minutos, para que lo gratis dure

// ---------------------------------------------------------------- lo que se recuerda
const SITIO = 'demiurgo.gemini';
const memoria = {
  clave: '', modelo: '', piensa: 'LOW', solo: false, dia: '', veces: 0, peticiones: [], universos: [],
  escribe() { try { localStorage.setItem(SITIO, JSON.stringify(this)); } catch {} },
  recuerda(donde, t) {
    t = t.replace(/\s+/g, ' ').trim().slice(0, 160);
    if (t) this[donde] = [...this[donde].filter(x => x !== t), t].slice(-30), this.escribe();
  },
  cuenta() {
    if (this.dia !== HOY()) this.dia = HOY(), this.veces = 0;
    return this.veces;
  },
};
try {
  const d = JSON.parse(localStorage.getItem(SITIO)) || {};
  for (const k in memoria) if (typeof memoria[k] !== 'function' && typeof d[k] === typeof memoria[k] && Array.isArray(d[k]) === Array.isArray(memoria[k])) memoria[k] = d[k];
} catch {}

// ---------------------------------------------------------------- el reloj
// El navegador duerme los relojes de una pestaña escondida, y la placa se quedaría sola. Los de un
// Worker no se duermen.
const cosas = new Set;
const tic = () => { for (const f of [...cosas]) f(); };
try {
  const w = new Worker(URL.createObjectURL(new Blob(['setInterval(() => postMessage(0), 1000)'], { type: 'text/javascript' })));
  w.onmessage = tic;
  w.onerror = () => { w.onerror = null; setInterval(tic, 1000); };
} catch { setInterval(tic, 1000); }
function reloj(ms, f) {
  let faltan = ms / 1000;
  const x = () => { if (--faltan <= 0) faltan = ms / 1000, f(); };
  cosas.add(x);
  return () => cosas.delete(x);
}

// ---------------------------------------------------------------- la mente y quien mira
const mente = new Gemini({ persona: D.persona, guia: D.guia, alUsar() { memoria.cuenta(); memoria.veces++; memoria.escribe(); } });
mente.piensa = memoria.piensa;
let mira = () => {}, contado = '';
const deLaMente = () => {
  const no = mente.impide(), n = memoria.cuenta();
  return { lista: !no, motivo: no, cuenta: n ? `Hoy, ${n} ${n === 1 ? 'petición' : 'peticiones'}` : '' };
};
function cuentaMente() {
  const m = deLaMente(), t = JSON.stringify(m);
  if (t !== contado) contado = t, mira({ que: 'mente', ...m });
}
const directores = new Map;
const vivas = () => [...directores.values()].filter(d => d.viva);
cosas.add(() => { cuentaMente(); for (const d of vivas()) d.late(); });

function alLlegar(placa) {
  let d = directores.get(placa.id);
  if (!d) directores.set(placa.id, d = new Director({ mente, memoria, avisa: m => { mira(m); cuentaMente(); }, cada: memoria.solo ? POR_SU_CUENTA : 0, miran: () => true }));
  placa.on('adios', () => { if (d.placa === placa) mira({ que: 'adios', id: placa.id }); });
  d.adopta(placa);
  mira({ que: 'placa', placa: d.ficha() });
}

window.CEREBRO = {
  vivo(oye) {
    mira = oye;
    oye({ que: 'todo', mente: deLaMente(), placas: vivas().map(d => d.ficha()) });
  },
  placa: d => mando(directores.get(d.id), d).then(() => '', e => e.message),
  async foto(id) {
    const d = directores.get(id), png = d?.viva && await d.placa.foto();
    return png ? new Blob([deBase64(png)], { type: 'image/png' }) : null;
  },
  dicta: ({ mensaje, imagen, alTexto, signal }) => mente.dicta({ mensaje, foto: imagen, alTexto, signal })
    .catch(e => { throw signal.aborted ? e : new Error(mente.explica(e)); }).finally(cuentaMente),
};

// ---------------------------------------------------------------- el enchufe del cerebro
function di(toma, t, luz) {
  $(toma + 'Dice').textContent = t;
  $(toma === 'mente' ? 'tomaMente' : 'tomaPlaca').dataset.luz = luz;
}
function ajustes(si) {
  $('afina').hidden = !si;
  $('ajusta').setAttribute('aria-expanded', si);
}
function pintaMente() {
  $('ponClave').hidden = $('ajusta').hidden = false;
  if (mente.lista) $('ponClave').hidden = true;
  else $('ajusta').hidden = true, ajustes(false);
  if (mente.lista) {
    $('modelo').replaceChildren(...mente.modelos.map(m => new Option(m.nombre, m.id)));
    $('modelo').value = mente.modelo;
    $('piensa').value = mente.piensa;
    $('porSuCuenta').checked = memoria.solo;
    di('mente', `${mente.nombre}, a la escucha.`, 'va');
  }
  cuentaMente();
}
let probando = 0;
async function prueba(clave) {
  const yo = ++probando;
  di('mente', 'Preguntando a Google…', 'espera');
  $('usaClave').disabled = true;
  const vale = await mente.despierta(clave, memoria.modelo);
  if (yo !== probando) return;
  $('usaClave').disabled = false;
  if (vale) Object.assign(memoria, { clave: clave.trim(), modelo: mente.modelo }), $('clave').value = '';
  memoria.escribe();
  pintaMente();
  if (!vale) di('mente', mente.motivo, 'mal');
  // Sin internet, la clave guardada sigue valiendo: ya volverá.
  if (!vale && !mente.clave && memoria.clave) setTimeout(() => { if (yo === probando) prueba(memoria.clave); }, 15000);
}
$('ponClave').addEventListener('submit', ev => {
  ev.preventDefault();
  if ($('clave').value.trim()) prueba($('clave').value);
  else $('clave').focus();
});
$('ajusta').addEventListener('click', () => ajustes($('afina').hidden));
$('modelo').addEventListener('change', () => {
  mente.usa(memoria.modelo = $('modelo').value);
  memoria.escribe();
  pintaMente();
});
$('piensa').addEventListener('change', () => { mente.piensa = memoria.piensa = $('piensa').value; memoria.escribe(); });
$('porSuCuenta').addEventListener('change', () => {
  memoria.solo = $('porSuCuenta').checked;
  memoria.escribe();
  for (const d of directores.values()) d.ritmo(memoria.solo ? POR_SU_CUENTA : 0);
});
$('olvidaClave').addEventListener('click', () => {
  probando++;
  mente.olvida();
  memoria.clave = '';
  memoria.escribe();
  pintaMente();
  di('mente', 'Clave olvidada en este navegador. Para anularla del todo, bórrala en la página de Google.', '');
});

// ---------------------------------------------------------------- el enchufe de la placa
const CHIPS = [0x1a86, 0x10c4, 0x0403, 0x303a].map(usbVendorId => ({ usbVendorId }));  // los que llevan estas placas para el USB
let placa = null, conectando = false;
async function enchufa(puerto) {
  await puerto.open({ baudRate: BAUDIOS, bufferSize: 16384 });
  // DTR y RTS llegan al botón BOOT y al de reinicio: quietas las dos.
  await puerto.setSignals({ dataTerminalReady: false, requestToSend: false }).catch(() => {});
  const pluma = puerto.writable.getWriter(), tinta = new TextEncoder, lee = new TextDecoder;
  let lector = null;
  const p = placa = new Placa({
    escribe: t => { pluma.write(tinta.encode(t)).catch(() => p.cierra()); },
    async suelta() {
      await espera(0);
      await lector?.cancel().catch(() => {});
      pluma.releaseLock();
      while (puerto.readable?.locked) await espera(10);
      await puerto.close().catch(() => {});
    },
  }, true, reloj);
  p.puerto = puerto;
  p.on('hola', () => {
    if (!directores.get(p.id)?.viva || directores.get(p.id).placa !== p) alLlegar(p);
    di('placa', `${p.id}, conectada por el cable.`, 'va');
  });
  p.on('adios', () => {
    if (placa !== p) return;
    placa = null;
    $('conecta').textContent = 'Conectar';
    di('placa', p.adrede ? 'Desconectada.' : 'Se ha soltado. Vuelve a enchufarla y pulsa Conectar.', p.adrede ? '' : 'mal');
  });
  const sigue = Date.now(), quita = reloj(1000, () => {
    if (!p.viva || p.id) quita();
    else if (Date.now() - sigue > 9000) di('placa', 'No contesta. Pulsa su botón RST, por detrás. Si sigue igual, comprueba que tiene el programa de Demiurgo.', 'mal');
  });
  while (p.viva && puerto.readable) {  // un ruido en el cable corta la lectura: se abre otra
    lector = puerto.readable.getReader();
    try {
      for (let q; !(q = await lector.read()).done;) p.oye(lee.decode(q.value, { stream: true }));
    } catch {} finally { lector.releaseLock(); lector = null; }
    await espera(0);
  }
  p.cierra();
}
async function conecta(puerto) {
  if (conectando || placa) return;
  conectando = $('conecta').disabled = true;
  try {
    puerto ??= await navigator.serial.requestPort({ filters: CHIPS });
    di('placa', 'Llamando a la placa…', 'espera');
    const va = enchufa(puerto);
    await Promise.race([va, new Promise(r => { const t = setInterval(() => { if (placa) clearInterval(t), r(); }, 20); va.catch(() => clearInterval(t)); })]);
    if (placa) $('conecta').textContent = 'Desconectar';
    va.catch(() => {});
  } catch (e) {
    if (e.name === 'NotFoundError') di('placa', 'No has elegido ninguna. Si la lista sale vacía, prueba con el micro USB y otro cable: los hay que solo cargan.', 'mal');
    else di('placa', 'El cable está ocupado. Cierra la página del instalador y cualquier otro programa que hable con la placa, y prueba otra vez.', 'mal');
  }
  conectando = $('conecta').disabled = false;
}
$('conecta').addEventListener('click', () => {
  if (!placa) return void conecta();
  placa.adrede = true;
  adios();
  const p = placa;
  setTimeout(() => p.cierra(), 100);  // que le dé tiempo a oírlo
});
const adios = () => { if (placa?.id) placa.descarta(), placa.canal.escribe('!piensa 0\n!atento 0\n!adios\n'); };
addEventListener('pagehide', adios);

if (!navigator.serial) {
  $('conecta').hidden = true;
  $('placaDice').textContent = 'Este navegador no puede usar el cable.';
  $('sinCable').hidden = false;
  $('sinCable').textContent = 'Abre esta página con Chrome o Edge en un ordenador para manejar la placa. Aquí puedes jugar en la pantalla de abajo.';
} else {
  navigator.serial.addEventListener('disconnect', ev => { if (placa?.puerto === ev.target) placa.cierra(); });
  // Si el navegador aún recuerda la placa de antes, se conecta sola.
  navigator.serial.getPorts?.().then(p => { if (p.length === 1) conecta(p[0]); }).catch(() => {});
}
if (memoria.clave) prueba(memoria.clave); else pintaMente();
