// Demiurgo · pagina.mjs — la IA está en una sesión de Claude Code, y esta página le lleva las leyes a
// la placa. La sesión deja cada universo en sesion/buzon.gen y lo sube a GitHub; aquí se mira de vez
// en cuando y, si hay carta nueva, se dicta por el cable. En sentido contrario no sale nada: para que
// Claude sepa cómo va, la persona copia el resumen y se lo pega.
import { Director, SinMente, mando } from '../cerebro/director.mjs';
import { deBase64 } from '../cerebro/png.mjs';
import { cable, cadaSegundo, di } from '../web/cable.mjs';

// La API de GitHub da la carta recién subida, pero sin cuenta deja 60 consultas por hora: una cada 75
// segundos y las del botón. Si se acaban, la otra dirección no tiene tope, aunque puede ir 5 minutos atrasada.
const RAMA = 'claude/loving-thompson-qegbus', CARTA = 'sesion/buzon.gen';
const AL_DIA = `https://api.github.com/repos/M0NS0/papaproyect/contents/${CARTA}?ref=${RAMA}`;
const RESERVA = `https://raw.githubusercontent.com/M0NS0/papaproyect/refs/heads/${RAMA}/${CARTA}`;
const CADA = 75;  // segundos
const ALLI = 'La IA está en tu sesión de Claude Code: pídeselo allí y llegará aquí.';
const $ = id => document.getElementById(id);

// Lo último que ya se ha dictado, para no repetirlo al volver a abrir la página.
const SITIO = 'demiurgo.sesion';
let vista = 0;
try { vista = +localStorage.getItem(SITIO) || 0; } catch {}
const memoria = { peticiones: [], universos: [], recuerda() {} };
const mente = { impide: () => ALLI, explica: e => e.message, dicta() { throw new SinMente(ALLI); } };

let mira = null, carta = null, enPagina = 0;
const directores = new Map;
const vivas = () => [...directores.values()].filter(d => d.viva);
function alLlegar(placa) {
  let d = directores.get(placa.id);
  if (!d) directores.set(placa.id, d = new Director({ mente, memoria, avisa: m => mira?.(m), cada: 0, miran: () => true }));
  placa.on('adios', () => { if (d.placa === placa) mira?.({ que: 'adios', id: placa.id }); });
  d.adopta(placa);
  mira?.({ que: 'placa', placa: d.ficha() });
  setTimeout(reparte, 3000);  // que antes cuente qué leyes tiene
}
window.CEREBRO = {
  vivo(oye) {
    mira = oye;
    oye({ que: 'todo', mente: { lista: false, motivo: ALLI, cuenta: '' }, placas: vivas().map(d => d.ficha()) });
    reparte();
  },
  placa: d => mando(directores.get(d.id), d).then(() => '', e => e.message),
  async foto(id) {
    const d = directores.get(id), png = d?.viva && await d.placa.foto();
    return png ? new Blob([deBase64(png)], { type: 'image/png' }) : null;
  },
  dicta: () => mente.dicta(),
};

// ---------------------------------------------------------------- el buzón
// La primera línea de la carta es su número, «# carta 7». Lo demás, leyes.
function lee(t) {
  const n = +/^# carta (\d+)\s*$/m.exec(t.split('\n', 1)[0])?.[1];
  return n ? { n, leyes: t.slice(t.indexOf('\n') + 1).trim() } : null;
}
const titulo = c => /^\s*UNIVERSO\s+"(.+?)"/im.exec(c.leyes)?.[1];
function reparte(otraVez) {
  if (!carta?.leyes || !mira) return;
  const v = vivas();
  if (v.length) {
    if (!otraVez && carta.n <= vista) return;
    for (const d of v) d.dicta(carta.leyes);
    vista = enPagina = carta.n;
    try { localStorage.setItem(SITIO, vista); } catch {}
  } else if (otraVez || carta.n > enPagina) {  // sin placa se ve aquí, y a la placa le llegará cuando venga
    enPagina = carta.n;
    mira({ que: 'dicta', t: carta.leyes });
  }
}
let mirando = false, fallos = 0, faltan = 0;
async function abreBuzon() {
  if (mirando) return;
  mirando = true;
  try {
    const pide = u => fetch(u, { cache: 'no-store', referrerPolicy: 'no-referrer', headers: { accept: 'application/vnd.github.raw+json' }, signal: AbortSignal.timeout(15_000) });
    let r = await pide(AL_DIA);
    if (r.status === 403 || r.status === 429) r = await pide(RESERVA);
    if (!r.ok) throw new Error(`GitHub contesta ${r.status}`);
    const c = lee(await r.text());
    if (!c) throw new Error('la carta no se entiende');
    fallos = 0;
    if (c.n >= (carta?.n || 0)) carta = c;  // una copia atrasada no cuenta
    $('repite').disabled = !carta.leyes;
    di('mente', carta.leyes ? `Lo último de Claude: ${titulo(carta) ? `«${titulo(carta)}»` : 'un retoque'} (carta ${carta.n}).` : 'A la espera de lo que escriba Claude.', 'va');
    reparte();
  } catch (e) {
    if (++fallos > 2) di('mente', e instanceof TypeError || e.name === 'TimeoutError' ? 'No llego al buzón. ¿Hay internet? Sigo probando.' : `No puedo leer el buzón: ${e.message}. Sigo probando.`, 'mal');
  }
  mirando = false;
  faltan = fallos && fallos < 4 ? 10 : CADA;
}
cadaSegundo(() => {
  for (const d of vivas()) d.late();
  if (--faltan <= 0) abreBuzon();
});
$('miraYa').addEventListener('click', () => { di('mente', 'Mirando…', 'espera'); abreBuzon(); });
$('repite').addEventListener('click', () => reparte(true));

// ---------------------------------------------------------------- lo que se le cuenta a Claude
function resumen() {
  const [d] = vivas(), l = [];
  if (d) {
    const { nombre, signos: s, alguien } = d.placa;
    l.push(`Placa ${d.id}, universo "${nombre}"${s ? `, ${s.tiempo} s de vida, ${s.calor} °C, cambio ${s.cambio} %, ${s.quieto} s quieto` : ''}.`);
    if (s) l.push('Materias: ' + (s.materias.map(([n, v]) => `${n} ${v} %`).join(', ') || 'ninguna'), 'Criaturas: ' + (s.seres.map(([n, v]) => `${n} ${v}`).join(', ') || 'ninguna'));
    if (alguien) l.push(`Quien vive ahí: ${alguien}`);
    if (d.errores.length) l.push('No se entendió: ' + d.errores.join(' / '));
  } else l.push(`Sin placa conectada. En la página: "${$('nombre').textContent}".`);
  if (carta) l.push(`Última carta: ${carta.n}.`);
  l.push('Leyes:', ...[...document.querySelectorAll('#leyes li')].map(x => x.textContent));
  return l.join('\n');
}
const boton = (id, f) => {
  const b = $(id), t = b.textContent;
  b.addEventListener('click', async () => {
    b.textContent = await f();
    setTimeout(() => { b.textContent = t; }, 4000);
  });
};
boton('cuentale', () => navigator.clipboard.writeText(resumen()).then(() => 'Copiado: pégalo en la sesión', () => 'El navegador no deja copiar'));
boton('pega', async () => {
  const t = await navigator.clipboard.readText().catch(() => null);
  if (t === null) return 'El navegador no deja pegar';
  if (!/^\s*UNIVERSO\b/im.test(t)) return 'Lo copiado no es un universo';
  const v = vivas();
  for (const d of v) d.dicta(t);
  if (!v.length) mira?.({ que: 'dicta', t });
  return 'Hecho';
});

cable({ alLlegar, yaEsta: p => vivas().some(d => d.placa === p) });
abreBuzon();
