// Pruebas de la mente con Claude Code: el cerebro de verdad entre un «claude» y una placa de mentira.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { describe, test } from 'node:test';
import { Diario } from '../diario.mjs';
import { Taller } from '../taller.mjs';
import { enciende, espera, hasta } from './banco.mjs';

// Un «claude» que habla como el de verdad con -p. Lo que contesta lo dice contesta(n, mensaje),
// y lo que oye lo deja en una carpeta.
function claudeCode(t, contesta, { plan = 0.1, sesion = true } = {}) {
  const casa = fs.mkdtempSync(path.join(os.tmpdir(), 'demiurgo-cc-')), ruta = path.join(casa, 'claude');
  t.after(() => fs.rmSync(casa, { recursive: true, force: true }));
  fs.writeFileSync(path.join(casa, 'plan'), String(plan));
  fs.writeFileSync(ruta, `#!${process.execPath}
const fs = require('fs'), casa = ${JSON.stringify(casa)}, a = process.argv.slice(2);
if (a[0] === 'auth') { console.log(JSON.stringify({ loggedIn: ${sesion} })); process.exit(0); }
const di = d => fs.writeSync(1, JSON.stringify(d) + '\\n');
const m = JSON.parse(fs.readFileSync(0, 'utf8')).message.content;
const n = fs.readdirSync(casa).filter(f => f.startsWith('oido')).length + 1, mensaje = m.find(c => c.type === 'text').text;
const v = k => a[a.indexOf(k) + 1];
fs.writeFileSync(casa + '/oido' + n + '.json', JSON.stringify({ a, mensaje, foto: m.find(c => c.type === 'image')?.source.data || '', sistema: fs.readFileSync(v('--system-prompt-file'), 'utf8'), env: Object.keys(process.env), carpeta: fs.readdirSync('.') }));
di({ type: 'system', subtype: 'init', model: 'claude-de-prueba' });
const u = +fs.readFileSync(casa + '/plan', 'utf8'), ya = Math.round(Date.now() / 1000) + 3600;
di({ type: 'rate_limit_event', rate_limit_info: { status: u >= 1 ? 'rejected' : 'allowed', resetsAt: ya, unifiedWindows: { five_hour: { utilization: u, resetsAt: ya }, seven_day: { utilization: 0.2, resetsAt: ya } } } });
if (u >= 1) { di({ type: 'assistant', error: 'rate_limit', message: { content: [{ type: 'text', text: "You've hit your session limit" }] } }); di({ type: 'result', is_error: true, result: 'x' }); process.exit(1); }
const texto = (${contesta})(n, mensaje);
for (const t of texto.match(/[^]{1,9}/g) || []) di({ type: 'stream_event', event: { type: 'content_block_delta', delta: { type: 'text_delta', text: t } } });
di({ type: 'result', is_error: false, result: texto, usage: { output_tokens: 9 }, total_cost_usd: 0.01 });
`, { mode: 0o755 });
  return {
    casa, ruta, plan: v => fs.writeFileSync(path.join(casa, 'plan'), String(v)),
    oido: () => fs.readdirSync(casa).filter(f => f.startsWith('oido')).sort((a, b) => parseInt(a.slice(4)) - parseInt(b.slice(4))).map(f => JSON.parse(fs.readFileSync(path.join(casa, f), 'utf8'))),
    entorno: { MENTE: null, CLAUDE: ruta, ANTHROPIC_API_KEY: null, ANTHROPIC_BASE_URL: null, MODELO: null },
  };
}
const MAR = '# idea: un mar en un cajón\n# estilo "acuarela seca": pocos colores, mucho papel\n# espero 8: le gusta el agua\nUNIVERSO "Cajón"\nCIELO #203040 #405060 #8090a0\nPINTA agua rect 0 60 100 100\nPINTA arena rect 10 50 30 60\nCADA 5 HAZ PINTA arena circulo 50 10 4';

describe('la mente con Claude Code', { concurrency: 6 }, () => {
  test('piensa con el plan: sin clave, sin herramientas, desde una carpeta vacía', async t => {
    const cc = claudeCode(t, () => 'LUZ 60\nHABITANTE ve 30 40'), c = await enciende(t, null, { ...cc.entorno, ANTHROPIC_API_KEY: 'mia', MENTE: 'code' }), p = await c.placa(), ve = await c.mira();
    assert.match(c.dice(), /Claude Code, con tu plan/);
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'menos luz' });
    await hasta('el final', () => p.oido.includes('!piensa 0'));
    assert.deepEqual(p.dictado(), ['LUZ 60', 'HABITANTE ve 30 40']);
    const [q] = cc.oido();
    assert.deepEqual(q.carpeta, []);
    assert.ok(!q.env.includes('ANTHROPIC_API_KEY'), 'con una clave se cobraría aparte');
    assert.equal(q.a[q.a.indexOf('--tools') + 1], '');
    for (const x of ['--strict-mcp-config', '--no-session-persistence', '--disable-slash-commands']) assert.ok(q.a.includes(x), x);
    assert.ok(!q.a.includes('--model'), 'el modelo lo elige el plan');
    assert.match(q.sistema, /^Eres el Demiurgo[^]*# Tu cuaderno[^]*# Volver[^]*# Génesis: el lenguaje/);
    assert.match(q.mensaje, /TU DIARIO[^]*LA PERSONA PIDE\nmenos luz/);
    assert.ok(q.foto.length > 100);
    await hasta('el plan en la página', () => ve.some(m => m.que === 'mente' && /tu plan al 10 %/.test(m.cuenta)));
  });

  test('un universo nuevo se ensaya, se mira y se corrige antes de que nadie lo vea', async t => {
    const cc = claudeCode(t, `(n, m) => n === 1 ? ${JSON.stringify(MAR.replace('CADA 5', 'VUELA ALTO\nCADA 5'))} : n === 2 ? ${JSON.stringify('# espero 6: es más sobrio\n' + MAR.split('\n').slice(3).join('\n') + '\nDEDO arena 3')} : '# sigue'`);
    const c = await enciende(t, null, cc.entorno), p = await c.placa(), ve = await c.mira();
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'un mar raro' });
    await hasta('que lo ensaye', () => cc.oido().length === 2);
    assert.deepEqual(p.dictado(), [], 'el borrador no se enseña');
    await hasta('el final', () => p.oido.includes('!piensa 0'), 30_000);
    const [, q] = cc.oido();
    assert.match(q.mensaje, /un mar raro[^]*TU IDEA: un mar en un cajón[^]*ENSAYO[^]*UNIVERSO "Cajón"[^]*VUELA ALTO[^]*NO SE ENTENDIÓ\n.*vuela[^]*a los 60 s: .*agua \d+%[^]*# vale/i);
    const hoja = Buffer.from(q.foto, 'base64');
    assert.deepEqual([hoja.readUInt32BE(16), hoja.readUInt32BE(20)], [646, 486]);
    assert.ok(!p.oido.some(l => /VUELA/.test(l)));
    assert.equal(p.dictado()[0], 'UNIVERSO "Cajón"');
    assert.equal(p.dictado().at(-1), 'DEDO arena 3');
    assert.ok(p.cuando['DEDO arena 3'] - p.cuando['UNIVERSO "Cajón"'] > 600, 'sin prisa: se ve nacer');
    const d = await hasta('el diario', () => ve.findLast(m => m.que === 'diario' && m.diario.obras[0]?.nombre === 'Cajón' && m.diario.estilos.length));
    assert.deepEqual(d.diario.obras[0].espero, { nota: 6, porque: 'es más sobrio' });
    assert.deepEqual(d.diario.estilos, ['acuarela seca']);
  });

  test('un corazón se apunta, y la próxima vez lo sabe', async t => {
    const cc = claudeCode(t, `(n, m) => /ENSAYO/.test(m) ? '# vale' : n === 1 ? ${JSON.stringify(MAR)} : '# aprendo: prefiere la arena al agua\\nLUZ 50'`);
    const c = await enciende(t, null, { ...cc.entorno, CADA_MINUTOS: '30' }), p = await c.placa(), ve = await c.mira();
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'un mar raro' });
    await hasta('el final', () => p.oido.includes('!piensa 0'), 30_000);
    p.di('G 20 55 arena', 'T 20 55');
    await hasta('el corazón en la página', () => ve.some(m => m.que === 'gusta' && m.t === 'arena'));
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'menos luz' });
    await hasta('que lo aprenda', () => ve.findLast(m => m.que === 'diario')?.diario.creo.length);
    const q = cc.oido().at(-1).mensaje;
    assert.match(q, /«Cajón», estilo acuarela seca: un mar en un cajón\. esperabas un 8 \(le gusta el agua\) y fue un 7,7; un corazón \(sobre arena\)/);
    assert.match(q, /Ha dejado el dedo quieto en 20 55, sobre «arena»: un corazón/);
    // La persona cambia de universo enseguida: eso también enseña.
    p.di('C acuario', 'U Acuario');
    const o = await hasta('que la cierre', () => ve.findLast(m => m.que === 'diario' && m.diario.obras[0].como)?.diario.obras[0]);
    assert.deepEqual([o.nombre, o.como, o.corazones], ["Cajón", "fin", 1]);  // recién saludada: no cuenta como salto
    assert.equal((await c.pon('/api/diario', { olvida: 'creo', n: 0 })).status, 200);
    assert.equal((await c.pon('/api/diario', { olvida: 'creo', n: 0 })).status, 400);
    await hasta('que la olvide', () => ve.findLast(m => m.que === 'diario').diario.creo.length === 0);
    // Y «esto no me gusta» pide otra cosa.
    const van = cc.oido().length;
    await c.pon('/api/placa', { id: p.id, haz: 'nogusta' });
    await hasta('que lo piense', () => cc.oido().length > van);
    assert.match(cc.oido().at(-1).mensaje, /«Acuario» \(no era tuya\).*dijo que no le gustaba[^]*esto no le gusta/);
  });

  test('sin instalar, sin sesión o sin plan, se explica y no se insiste', async t => {
    const nada = await enciende(t, null, { MENTE: 'code', CLAUDE: null, PATH: '/nada', ANTHROPIC_API_KEY: null });
    await hasta('el aviso', () => /No encuentro Claude Code\. Instálalo/.test(nada.dice()));
    const fuera = claudeCode(t, () => '', { sesion: false }), b = await enciende(t, null, fuera.entorno);
    await hasta('el aviso', () => /sin sesión.*claude auth login/.test(b.dice()));
    const cc = claudeCode(t, () => 'LUZ 10', { plan: 1 }), c = await enciende(t, null, cc.entorno), p = await c.placa(), ve = await c.mira();
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'algo' });
    await hasta('el límite', () => ve.some(m => m.que === 'parte' && /ha llegado a su límite. Vuelvo a las \d+:\d\d/.test(m.t)));
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'algo' });
    await espera(300);
    assert.equal(cc.oido().length, 1);
  });

  test('a solas no se come el plan; si se lo piden, sí', async t => {
    const cc = claudeCode(t, () => 'LUZ 10', { plan: 0.7 }), c = await enciende(t, null, { ...cc.entorno, CADA_MINUTOS: '0.02' }), p = await c.placa(), ve = await c.mira();
    await hasta('la primera idea', () => cc.oido().length === 1, 15_000);
    await hasta('que se frene', () => ve.some(m => m.que === 'parte' && /70 % de tu plan.*solo pienso si me hablas/.test(m.t)), 15_000);
    const van = cc.oido().length;
    await espera(3000);
    assert.equal(cc.oido().length, van);
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'algo' });
    await hasta('que conteste', () => cc.oido().length === van + 1);
  });

  test('una página hace de placa: solo una, se calla si nadie la ve y hereda lo que había', async t => {
    const cc = claudeCode(t, `(n, m) => /ENSAYO/.test(m) ? '# vale' : /PIDE/.test(m) ? ${JSON.stringify(MAR)} : 'LUZ 10'`);
    const c = await enciende(t, null, { ...cc.entorno, CADA_MINUTOS: '30' }), saluda = { w: 320, h: 240 };
    const p = await c.placa(), a = await c.mira(), b = await c.mira(), dice = (de, d) => c.pon('/api/pantalla', { yo: de[0].yo, ...d });
    const canal = ve => ve.filter(m => m.que === 'canal').map(m => m.t).join('');
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'un mar raro' });
    await hasta('el mar', () => p.oido.includes('!piensa 0'), 30_000);
    p.c.destroy();
    await hasta('que se vaya', () => a.some(m => m.que === 'adios'));
    assert.equal((await dice(a, { saluda, de: p.id })).status, 200);
    await hasta('que le hablen', () => /!leyes/.test(canal(a)));
    assert.equal((await (await dice(b, { saluda })).json()).otra.id, 'pagina');
    assert.equal(canal(b), '');
    await dice(a, { t: 'H id=demiurgo-0001 v=2 w=99 h=99\nL UNIVERSO "Cajón"\nL\nU Cajón\nG 20 55 arena\n' });
    await hasta('el corazón para la obra de antes', () => b.some(m => m.que === 'diario' && m.diario.obras[0].corazones === 1 && m.diario.obras[0].nombre === 'Cajón'));
    assert.ok(!b.some(m => m.que === 'placa' && m.placa.w === 99));
    // Con la página tapada no se le ocurre nada; al volver a verla, sí.
    const van = cc.oido().length;
    await dice(a, { mira: false });
    await espera(6000);
    assert.equal(cc.oido().length, van);
    assert.equal((await dice(a, { fin: true })).status, 200);
    await hasta('que la otra lo sepa', () => b.some(m => m.que === 'adios' && m.id === 'pagina'));
    assert.ok((await (await dice(b, { saluda })).json()).bien);
    await hasta('ahora habla con la otra', () => /!atento 1/.test(canal(b)));
    assert.equal((await c.pon('/api/pantalla', { yo: 'nadie', t: 'Z' })).status, 410);
  });

  test('el diario: notas, puntería, parecidos y memoria', t => {
    const casa = fs.mkdtempSync(path.join(os.tmpdir(), 'demiurgo-diario-'));
    t.after(() => fs.rmSync(casa, { recursive: true, force: true }));
    const d = new Diario(casa), notas = {};
    for (const l of ['# idea: una cosa', '# estilo «Barro»: gordo y torpe', '# espero: 4,5 — quizá', '# aprendo: le gusta mirar', '# aprendo: Le gusta mirar', '#olvido 7']) assert.ok(Diario.lee(l, notas), l);
    assert.ok(!Diario.lee('# vuelve 60', notas) && !Diario.lee('# sigue', notas));
    d.aprende(notas);
    assert.equal(d.creo.length, 1);
    assert.deepEqual(notas.espero, { nota: 4.5, porque: 'quizá' });
    const a = d.empieza({ ...notas, nombre: 'A', huella: '0f'.repeat(72) });
    d.pasa(a, 'corazon', 'sol');
    d.pasa(a, 'corazon', 'sol');
    assert.equal(a.nota, 8.3);
    const b = d.empieza({ ...notas, nombre: 'B' });
    d.acaba(b, 'salta');
    assert.equal(b.nota, 1.5);
    assert.equal(d.empieza({ nombre: 'C' }).nota, null);
    assert.equal(d.punteria().yerra.toFixed(2), '3.40');
    assert.equal(d.parecida('0e'.repeat(72)).nombre, 'A');
    assert.equal(d.parecida('f0'.repeat(72)), null);
    assert.match(d.propon(0.1).texto, /«A»/);
    assert.equal(d.propon(0.9).modo, 'salto');
    d.escribe();
    const e = new Diario(casa);
    assert.equal(e.texto(), d.texto());
    assert.match(e.texto(), /«Barro» \(4,9 de media en 2\): gordo y torpe/);
  });

  test('el taller ve lo que se verá', async () => {
    const t = new Taller(path.join(import.meta.dirname, '../../web/datos.js'));
    const [bien, nada] = [await t.ensaya(MAR.split('\n').filter(l => l[0] !== '#'), { w: 240, h: 240, redonda: true }), await t.ensaya(['UNIVERSO "Nada"', 'QUITA textos', 'CIELO #000000 #000000 #000000'])];
    assert.deepEqual([bien.errores, bien.vacio, nada.vacio], [[], false, true]);
    assert.notEqual(bien.huella, nada.huella);
    assert.match(bien.notas[3], /a los 60 s: .*agua/);
  });
});
