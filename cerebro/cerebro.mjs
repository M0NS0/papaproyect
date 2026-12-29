#!/usr/bin/env node
// Demiurgo · cerebro.mjs — la mente del universo, en tu ordenador.
//
//   página  ⇄  HTTP 7777  ⇄  este programa  ⇄  WiFi 7778, o un cable  ⇄  placa
//                                  ⇅
//                               Claude
//
// Se ajusta con cerebro/.env (mira .env.ejemplo). Se arranca con «npm start», o con «npm run cable»
// si la placa va por USB.
import fs from 'node:fs';
import http from 'node:http';
import net from 'node:net';
import os from 'node:os';
import path from 'node:path';
import readline from 'node:readline';
import { Director } from './director.mjs';
import { Memoria } from './memoria.mjs';
import { Mente, SinMente, explica } from './mente.mjs';
import { cablesPosibles, esDeCasa, esperaPlacas, vigilaCable } from './placas.mjs';

const AQUI = import.meta.dirname, RAIZ = path.join(AQUI, '..');
try { process.loadEnvFile(path.join(AQUI, '.env')); } catch (e) { if (e.code !== 'ENOENT') throw e; }
const E = process.env;
const numero = (v, si) => { const n = parseFloat(String(v ?? '').replace(',', '.')); return n >= 0 ? n : si; };
const MODELO = E.MODELO || 'claude-opus-5-6', ESFUERZO = E.ESFUERZO || 'medium';
const PRESUPUESTO = numero(E.PRESUPUESTO_DIA, 1), CADA = numero(E.CADA_MINUTOS, 3);
const PUERTO = numero(E.PUERTO, 7777), PUERTO_PLACAS = numero(E.PUERTO_PLACAS, 7778), PUERTO_VOZ = numero(E.PUERTO_VOZ, 7779);
const SOLO_AQUI = E.SOLO_AQUI === '1', [, , haz, puertoCable] = process.argv;
const CABLE = haz === 'cable' ? puertoCable || 'auto' : E.SERIE;
if (!['low', 'medium', 'high', 'xhigh', 'max'].includes(ESFUERZO)) {
  console.error('ESFUERZO puede ser low, medium, high, xhigh o max.');
  process.exit(1);
}
const cuenta = t => console.log(t);
process.on('unhandledRejection', e => console.error('Algo ha fallado, pero sigo:', e));

const memoria = new Memoria(E.MEMORIA || path.join(AQUI, 'memoria'));
const mente = new Mente({
  modelo: MODELO, esfuerzo: ESFUERZO, presupuesto: PRESUPUESTO, memoria,
  persona: path.join(AQUI, 'demiurgo.md'), guia: path.join(RAIZ, 'docs/GENESIS.md'),
});

// ---------------------------------------------------------------- las páginas que miran
const miran = new Set();
const deLaMente = () => ({ lista: !mente.impide(), motivo: mente.impide(), modelo: MODELO, gastado: memoria.gastado(), presupuesto: PRESUPUESTO, veces: memoria.gastos.veces });
function avisa(m) {
  const t = `data: ${JSON.stringify(m)}\n\n`;
  for (const r of miran) r.write(t);
  if (m.que === 'ley') cuenta(`  ${m.t}`);
  else if (m.que === 'falta') cuenta(`  no se entendió: ${m.t}`);
  else if (m.que === 'respuesta') cuenta(`» ${m.pregunta} ${m.opcion}`);
  else if (m.que === 'parte' && !m.vivo) {
    cuenta(`« ${m.t} Hoy van ${memoria.gastado().toFixed(3)} $.`);
    avisa({ que: 'mente', ...deLaMente() });
  }
}
setInterval(() => { for (const r of miran) r.write(': sigo aquí\n\n'); }, 20_000);

// ---------------------------------------------------------------- las placas
const directores = new Map();  // por nombre de placa: si se va y vuelve, sigue donde estaba
function alLlegar(placa) {
  placa.on('info', t => cuenta(`[${placa.id || 'placa'}] ${t}`));
  placa.once('hola', () => {
    let d = directores.get(placa.id);
    if (d?.viva) {
      if (d.placa.porCable && !placa.porCable) return placa.cierra();  // ya hablamos por el cable
      d.placa.cierra();
    }
    if (!d) {
      if (directores.size >= 8) return placa.cierra();
      directores.set(placa.id, d = new Director({ mente, memoria, avisa, cada: CADA, miran: () => miran.size > 0 }));
    }
    placa.on('adios', () => {
      if (d.placa !== placa) return;
      cuenta(`La placa ${placa.id} se ha ido.`);
      avisa({ que: 'adios', id: placa.id });
    });
    d.adopta(placa);
    cuenta(`Ha llegado la placa ${placa.id}: ${placa.w} × ${placa.h}${placa.porCable ? ', por cable' : ''}.`);
    avisa({ que: 'placa', placa: d.ficha() });
  });
}
const vivas = () => [...directores.values()].filter(d => d.viva);

// ---------------------------------------------------------------- la web
// Solo se atiende a quien llama a este ordenador por su nombre o su IP de casa, y nunca a otra
// página abierta en el mismo navegador: si no, cualquier web podría gastar el presupuesto.
function deCasa(host = '') {
  const h = host.replace(/:\d+$/, '').replace(/^\[|\]$/g, '').toLowerCase();
  return !!h && (net.isIP(h) ? esDeCasa(h) : !h.includes('.') || /\.(local|lan|home|internal|localhost|home\.arpa|fritz\.box)$/.test(h));
}
function permitida(q) {
  if (!esDeCasa(q.socket.remoteAddress) || !deCasa(q.headers.host)) return false;
  if (q.method === 'GET') return true;
  const origen = q.headers.origin, sitio = q.headers['sec-fetch-site'];
  if (sitio && sitio !== 'same-origin') return false;
  if (origen && (!URL.canParse(origen) || new URL(origen).host !== q.headers.host)) return false;
  return /^application\/json\b/.test(q.headers['content-type'] || '');
}
async function lee(q) {
  const trozos = [];
  let n = 0;
  for await (const t of q) {
    if ((n += t.length) > 2_000_000) throw Object.assign(new Error('Demasiado grande.'), { estado: 413 });
    trozos.push(t);
  }
  try {
    const d = JSON.parse(Buffer.concat(trozos).toString('utf8'));
    if (d && typeof d === 'object') return d;
  } catch {}
  throw Object.assign(new Error('No es JSON.'), { estado: 400 });
}
const texto = (d, k, max) => typeof d[k] === 'string' ? d[k].slice(0, max) : '';
const atomo = (v, max) => Math.min(Math.max(Math.round(+v) || 0, 0), max - 1);
const mal = (estado, t) => { throw Object.assign(new Error(t), { estado }); };

const PAGINA = { '/': 'index.html', '/index.html': 'index.html', '/datos.js': 'datos.js' };
const TIPOS = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8' };
const RUTAS = {
  'GET /api/estado': (q, r) => json(r, { listo: !mente.impide(), motivo: mente.impide(), modelo: MODELO }),
  // Lo que pasa en las placas, según pasa.
  'GET /api/vivo': (q, r) => {
    r.writeHead(200, { 'content-type': 'text/event-stream', 'cache-control': 'no-store', 'x-accel-buffering': 'no' });
    r.write(`retry: 2000\ndata: ${JSON.stringify({ que: 'todo', mente: deLaMente(), placas: vivas().map(d => d.ficha()) })}\n\n`);
    miran.add(r);
    r.on('close', () => miran.delete(r));
  },
  'GET /api/foto': async (q, r, u) => {
    const d = directores.get(u.searchParams.get('id')), png = d?.viva && await d.placa.foto();
    if (!png) mal(404, 'La placa no ha mandado la foto.');
    r.writeHead(200, { 'content-type': 'image/png', 'cache-control': 'no-store' }).end(png);
  },
  // Leyes para el simulador de la página, que cuenta él mismo cómo está.
  'POST /api/dicta': async (q, r) => {
    const d = await lee(q), mensaje = texto(d, 'mensaje', 20_000), foto = texto(d, 'imagen', 1_500_000);
    if (!mensaje) mal(400, 'Falta el mensaje.');
    const corte = new AbortController();
    r.on('close', () => { if (!r.writableEnded) corte.abort(); });
    const empieza = () => r.headersSent || r.writeHead(200, { 'content-type': 'text/plain; charset=utf-8', 'cache-control': 'no-store' });
    await mente.dicta({ mensaje, foto: /^iVBORw0KGgo[\w+/=]*$/.test(foto) ? foto : '', signal: corte.signal, alTexto: t => { empieza(); r.write(t); } });
    empieza();
    r.end();
    avisa({ que: 'mente', ...deLaMente() });
  },
  // Lo que la persona hace con una placa desde la página.
  'POST /api/placa': async (q, r) => {
    const d = await lee(q), dir = directores.get(d.id);
    if (!dir?.viva) mal(404, 'Esa placa no está conectada.');
    const t = texto(d, 'texto', 12_000);
    switch (d.haz) {
      case 'pide': if (t.trim()) dir.pide(t.trim()); break;
      case 'dicta': dir.dicta(t); break;
      case 'para': dir.para(); break;
      case 'responde': dir.responde(t, texto(d, 'pregunta', 200), false); break;
      case 'siguiente': dir.placa.manda('!siguiente'); break;
      case 'dedo':  // toca en la placa donde han tocado en la página, o cambia lo que vierte el dedo
        if (d.orden) dir.placa.manda('DEDO ' + texto(d, 'orden', 100).replace(/[\r\n]/g, ' '));
        else dir.placa.manda(`!dedo ${atomo(d.x, dir.placa.w)} ${atomo(d.y, dir.placa.h)} ${+!!d.pulsa}`);
        break;
      case 'brillo': dir.placa.manda(`!brillo ${Math.min(Math.max(Math.round(+d.valor) || 1, 1), 100)}`); break;
      case 'guarda': {
        const id = texto(d, 'nombre', 80).normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 30);
        if (!id || !t.trim()) mal(400, 'Falta el nombre o el universo.');
        const dice = new Promise(si => {
          const oye = x => { if (/^(guardado$|no se )/.test(x)) acaba(x); };
          const acaba = x => { clearTimeout(tope); dir.placa.off('info', oye); si(x); };
          const tope = setTimeout(acaba, 8000, 'La placa no contesta.');
          dir.placa.on('info', oye);
        });
        dir.placa.manda(`!guarda ${id}\n${t.split('\n').filter(l => !/^\s*!/.test(l)).join('\n')}\n!fin`);
        const que = await dice;
        if (que !== 'guardado') mal(507, que);
        break;
      }
      default: mal(400, 'No sé hacer eso.');
    }
    json(r, { bien: true });
  },
};
const json = (r, d) => r.writeHead(200, { 'content-type': 'application/json; charset=utf-8', 'cache-control': 'no-store' }).end(JSON.stringify(d));

const web = http.createServer(async (q, r) => {
  r.setHeader('x-content-type-options', 'nosniff');
  r.setHeader('content-security-policy', "frame-ancestors 'self'");
  try {
    if (!permitida(q)) mal(403, 'Solo atiendo a la gente de casa.');
    const u = new URL(q.url, 'http://casa'), archivo = q.method === 'GET' && PAGINA[u.pathname];
    if (archivo) {
      const b = await fs.promises.readFile(path.join(RAIZ, 'web', archivo));
      return void r.writeHead(200, { 'content-type': TIPOS[path.extname(archivo)], 'cache-control': 'no-cache' }).end(b);
    }
    await (RUTAS[`${q.method} ${u.pathname}`] || (() => mal(404, 'Aquí no hay nada.')))(q, r, u);
  } catch (e) {
    if (r.headersSent || r.destroyed) return void r.destroy();
    const estado = e.estado || (e instanceof SinMente ? 503 : 502);
    r.writeHead(estado, { 'content-type': 'text/plain; charset=utf-8' }).end(e.estado || e instanceof SinMente ? e.message : explica(e, MODELO));
  }
});

// ---------------------------------------------------------------- empezar
web.on('error', e => {
  console.error(e.code === 'EADDRINUSE' ? `El puerto ${PUERTO} está ocupado. ¿Hay otro cerebro en marcha? Si no, pon otro en PUERTO.` : e.message);
  process.exit(1);
});
web.listen(PUERTO, SOLO_AQUI ? '127.0.0.1' : '0.0.0.0', async () => {
  const puerto = web.address().port;
  esperaPlacas({ puerto: PUERTO_PLACAS, puertoVoz: PUERTO_VOZ, soloAqui: SOLO_AQUI, alLlegar, cuenta });
  if (CABLE) for (const ruta of CABLE.split(',')) vigilaCable({ ruta: ruta.trim(), alLlegar, cuenta });
  const ips = SOLO_AQUI ? [] : Object.values(os.networkInterfaces()).flat().filter(i => i.family === 'IPv4' && !i.internal && esDeCasa(i.address)).map(i => i.address);
  cuenta(`Demiurgo\n  Página  http://localhost:${puerto}${ips.map(ip => `\n          http://${ip}:${puerto}  (desde el móvil, en la misma WiFi)`).join('')}`);
  await mente.despierta();
  cuenta(mente.lista ? `  Mente   ${MODELO}, hasta ${PRESUPUESTO.toFixed(2)} $ al día; hoy van ${memoria.gastado().toFixed(3)} $` : `  Mente   ninguna. ${mente.motivo}\n          Todo lo demás funciona: los universos de la memoria y tus propias leyes.`);
  cuenta(`  Placas  las espero por WiFi en el puerto ${PUERTO_PLACAS}${CABLE ? ` y por el cable (${CABLE})` : ''}`);
  if (!CABLE) for (const c of await cablesPosibles()) cuenta(`          Hay algo por USB en ${c.ruta} (${c.chip}). Si es la placa, para usar el cable: npm run cable ${c.ruta}`);
  setInterval(() => { for (const d of directores.values()) d.late(); }, 1000);
  setInterval(async () => {
    if (mente.lista || !await mente.despierta()) return;
    cuenta('Claude ya contesta.');
    avisa({ que: 'mente', ...deLaMente() });
  }, 60_000);
  if (process.stdin.isTTY) {
    cuenta('  Escribe aquí lo que quieras y se lo digo al universo. Ctrl+C para salir.\n');
    readline.createInterface({ input: process.stdin }).on('line', l => {
      const d = vivas()[0];
      if (!(l = l.trim())) return;
      if (!d) cuenta('Todavía no hay ninguna placa.');
      else if (l[0] === '!') d.placa.manda(l);
      else if (/^[A-ZÑ]{2,}(\s|$)/.test(l)) d.dicta(l);  // ya es Génesis
      else d.pide(l);
    }).on('close', adios);
  }
});
function adios() {
  for (const d of vivas()) d.placa.manda('!piensa 0\n!atento 0\n!adios');
  memoria.escribe();
  setTimeout(() => process.exit(0), 150);
}
process.on('SIGINT', adios);
process.on('SIGTERM', adios);
