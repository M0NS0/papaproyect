// Demiurgo · pagina.mjs — el cerebro entero dentro de una página: Gemini a un lado, la placa por
// cable al otro, y el mismo director que usa cerebro/ en medio. web/index.html lo encuentra en
// window.CEREBRO y le habla igual que al otro.
import { Director, mando } from '../cerebro/director.mjs';
import { deBase64 } from '../cerebro/png.mjs';
import { cable, cadaSegundo, di } from '../web/cable.mjs';
import { Gemini } from './gemini.mjs';

const $ = id => document.getElementById(id), D = window.DEMIURGO;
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
cadaSegundo(() => { cuentaMente(); for (const d of vivas()) d.late(); });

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

cable({ alLlegar, yaEsta: p => vivas().some(d => d.placa === p) });
if (memoria.clave) prueba(memoria.clave); else pintaMente();
