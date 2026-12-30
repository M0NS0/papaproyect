// La página de Gemini: su mente contra un Google de mentira, y el archivo entero en un navegador de
// verdad, solo y con un ESP32 emulado al otro lado del cable.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import { createRequire } from 'node:module';
import os from 'node:os';
import path from 'node:path';
import { after, describe, test } from 'node:test';
import { pathToFileURL } from 'node:url';
import { Gemini, elige } from '../../gemini/gemini.mjs';
import { espera, hasta } from './banco.mjs';
import { Chip, QEMU } from './chip.mjs';

let chromium;
try { ({ chromium } = createRequire(import.meta.url)('playwright')); } catch {}
const COMO = { skip: chromium ? false : 'falta Playwright', timeout: 120_000 };
const carpeta = fs.mkdtempSync(path.join(os.tmpdir(), 'gemini-'));
let navegador;
after(async () => { await (await navegador)?.close(); fs.rmSync(carpeta, { recursive: true, force: true }); });

const CLAVE = 'clave-de-mentira-0123456789';
const m = (id, nombre, hace = 'generateContent') => ({ name: 'models/' + id, displayName: nombre, supportedGenerationMethods: [hace] });
const MODELOS = [m('gemini-2.0-flash', 'Viejo'), m('gemini-3.5-flash-lite', 'Gemini 3.5 Flash-Lite'), m('gemini-3.8-flash', 'Gemini 3.8 Flash'), m('gemini-3.8-flash-image', 'Dibuja'),
  m('gemini-3.8-pro', 'Pro'), m('gemini-2.5-flash', 'Gemini 2.5 Flash'), m('gemini-3.8-flash-live', 'Habla', 'bidiGenerateContent'), m('embedding-1', 'Nada', 'embedContent')];
const mala = { error: { code: 400, message: 'API key not valid. Please pass a valid API key.', status: 'INVALID_ARGUMENT', details: [{ reason: 'API_KEY_INVALID' }] } };
const cuota = (id, message = 'You exceeded your current quota', pausa = '31s') => ({ error: { code: 429, message, status: 'RESOURCE_EXHAUSTED', details: [{ violations: [{ quotaId: id }] }, { retryDelay: pausa }] } });
// Lo que manda Google por el camino: unas líneas de datos con sus retornos de carro.
const trama = (texto, final = 'STOP') => [...(texto.match(/[^]{1,17}/g) || []).map(t => ({ candidates: [{ content: { role: 'model', parts: [{ text: t }] } }] })),
  { candidates: [{ content: { parts: [{ text: '' }] }, finishReason: final }], usageMetadata: { totalTokenCount: 9 } }].map(d => `data: ${JSON.stringify(d)}\r\n\r\n`).join('');

// Un Google de mentira. guion(petición, n) dice qué contesta: un texto, {estado, cuerpo} o {sse}.
async function google(t, guion) {
  const pedidos = [];
  const s = http.createServer(async (q, r) => {
    let b = '';
    for await (const x of q) b += x;
    if (q.headers['x-goog-api-key'] !== CLAVE) return r.writeHead(400, { 'content-type': 'application/json' }).end(JSON.stringify(mala));
    if (q.method === 'GET') return r.writeHead(200, { 'content-type': 'application/json' }).end(JSON.stringify({ models: MODELOS }));
    pedidos.push({ ruta: q.url, ...JSON.parse(b) });
    const x = await guion(pedidos.at(-1), pedidos.length);
    if (x.estado) return r.writeHead(x.estado, { 'content-type': 'application/json' }).end(JSON.stringify(x.cuerpo));
    r.writeHead(200, { 'content-type': 'text/event-stream' });
    const bytes = Buffer.from(x.sse ?? trama(x));
    for (let k = 0; k < bytes.length; k += 13) { r.write(bytes.subarray(k, k + 13)); if (k % 130 === 0) await espera(1); }  // corta por donde sea, también en medio de una letra
    r.end();
  });
  await new Promise(r => s.listen(0, '127.0.0.1', r));
  t.after(() => { s.close(); s.closeAllConnections(); });
  const g = new Gemini({ persona: 'PERSONA', guia: 'GUIA', api: `http://127.0.0.1:${s.address().port}/v1beta`, alUsar: () => { g.veces = (g.veces || 0) + 1; } });
  assert.ok(await g.despierta(` ${CLAVE}\n`));
  return { g, pedidos, async dicta(mas = {}) { let t = ''; await g.dicta({ mensaje: 'hola', alTexto: x => { t += x; }, ...mas }); return t; } };
}
const queja = async (g, p) => { const e = await p.then(() => assert.fail('tenía que fallar'), e => e); return g.explica(e); };

describe('la mente', { concurrency: 4 }, () => {
test('elige entre los modelos Flash', () => {
  assert.deepEqual(elige(MODELOS).map(x => x.id), ['gemini-3.8-flash', 'gemini-3.5-flash-lite', 'gemini-2.5-flash']);
});
test('pregunta como Google quiere y entiende lo que llega a trozos', async t => {
  const LEYES = 'UNIVERSO "Año de ñandúes 🌋"\nDI "¿Qué tal?"\n', { g, pedidos, dicta } = await google(t, () => LEYES);
  assert.equal(await dicta({ foto: 'Zm90bw==' }), LEYES);
  const [p] = pedidos;
  assert.equal(p.ruta, '/v1beta/models/gemini-3.8-flash:streamGenerateContent?alt=sse');
  assert.match(p.systemInstruction.parts[0].text, /^PERSONA\n\n# Volver[^]*GUIA$/);
  assert.deepEqual(p.contents, [{ role: 'user', parts: [{ inlineData: { mimeType: 'image/png', data: 'Zm90bw==' } }, { text: 'hola' }] }]);
  assert.deepEqual(p.generationConfig.thinkingConfig, { thinkingLevel: 'LOW' });
  g.usa('gemini-2.5-flash');  // los de antes no entienden ese ajuste
  await dicta();
  assert.equal(pedidos[1].generationConfig.thinkingConfig, undefined);
  assert.equal(pedidos[1].contents[0].parts.length, 1);
  assert.equal(g.veces, 2);
});
test('una clave que no vale', async t => {
  const { g } = await google(t, () => '');
  assert.equal(await g.despierta('otra-clave-cualquiera'), false);
  assert.match(g.impide(), /no reconoce la clave.*espera un minuto/);
  assert.equal(await g.despierta('dos palabras y un espacio'), false);
  assert.match(g.impide(), /no parece una clave/);
  assert.equal(await g.despierta(CLAVE), true);
  assert.equal(g.impide(), '');
});
test('cuando se acaba lo gratis, se calla un rato y lo cuenta', async t => {
  const que = [cuota('GenerateRequestsPerMinutePerProjectPerModel-FreeTier'), cuota('GenerateRequestsPerDayPerProjectPerModel-FreeTier'), cuota('X', 'Quota exceeded, limit: 0, model: x')];
  const { g, pedidos, dicta } = await google(t, (_, n) => ({ estado: 429, cuerpo: que[n - 1] }));
  assert.match(await queja(g, dicta()), /Prueba en 31 segundos/);
  assert.match(g.impide(), /31 segundos/);
  assert.match(await queja(g, dicta()), /31 segundos/);
  assert.equal(pedidos.length, 1);  // esa segunda vez ni ha preguntado
  g.usa('gemini-3.5-flash-lite');
  assert.equal(g.impide(), '');
  assert.match(await queja(g, dicta()), /lo gratis de hoy con Gemini 3.5 Flash-Lite/);
  g.usa('gemini-3.8-flash');
  assert.match(await queja(g, dicta()), /no entra en lo gratis/);
});
test('insiste si está saturado, y si no se deja graduar lo que piensa', async t => {
  const { g, pedidos, dicta } = await google(t, (_, n) => n === 1 ? { estado: 503, cuerpo: { error: { code: 503, status: 'UNAVAILABLE', message: 'overloaded' } } }
    : n === 2 ? { estado: 400, cuerpo: { error: { code: 400, status: 'INVALID_ARGUMENT', message: 'Thinking level is not supported for this model.' } } } : 'LUZ 3');
  assert.equal(await dicta(), 'LUZ 3');
  assert.equal(pedidos.length, 3);
  assert.equal(pedidos[2].generationConfig.thinkingConfig, undefined);
  assert.equal(g.impide(), '');
});
test('lo que no llega a leyes', async t => {
  const que = [{ sse: trama('', 'SAFETY') }, { sse: `data: ${JSON.stringify({ promptFeedback: { blockReason: 'PROHIBITED_CONTENT' } })}\r\n\r\n` }, { sse: trama('', 'MAX_TOKENS') },
    { sse: `data: ${JSON.stringify({ error: { code: 500, message: 'internal', status: 'INTERNAL' } })}` }, { estado: 404, cuerpo: { error: { code: 404, message: 'x', status: 'NOT_FOUND' } } },
    { estado: 400, cuerpo: { error: { code: 400, message: 'User location is not supported for the API use.', status: 'FAILED_PRECONDITION' } } }];
  const { g, dicta } = await google(t, (_, n) => que[n - 1]);
  for (const x of [/ha preferido no/, /ha preferido no/, /quedado pensando/, /saturado/, /ya no ofrece/, /no ofrece Gemini gratis.*location/]) assert.match(await queja(g, dicta()), x);
  const corte = new AbortController();
  corte.abort();
  assert.equal(await dicta({ signal: corte.signal }).catch(e => e.name), 'AbortError');
  g.api = 'http://127.0.0.1:1';
  assert.match(await queja(g, dicta()), /¿Hay internet\?/);
});
});

// ---------------------------------------------------------------- el archivo entero
let archivo;
async function abre(t, guion, chip) {
  navegador ??= chromium.launch();
  if (!archivo) execFileSync('python3', [path.join(import.meta.dirname, '../../gemini/construir.py'), archivo = path.join(carpeta, 'gemini.html')]);
  const contexto = await (await navegador).newContext({ viewport: { width: 1280, height: 900 }, reducedMotion: 'reduce' }), quejas = [], pedidos = [];
  await contexto.route(/^https?:/, async r => {
    const q = r.request(), u = new URL(q.url());
    if (u.hostname !== 'generativelanguage.googleapis.com') return r.abort();  // ni tipografías ni nada de fuera
    const json = (status, d) => r.fulfill({ status, contentType: 'application/json', headers: { 'access-control-allow-origin': '*' }, body: JSON.stringify(d) });
    if (q.headers()['x-goog-api-key'] !== CLAVE) return json(400, mala);
    if (q.method() === 'GET') return json(200, { models: MODELOS });
    pedidos.push(q.postDataJSON());
    const x = await guion(pedidos.at(-1), pedidos.length);
    if (x.estado) return json(x.estado, x.cuerpo);
    await r.fulfill({ status: 200, contentType: 'text/event-stream', headers: { 'access-control-allow-origin': '*' }, body: trama(x) }).catch(() => {});
  });
  if (chip) await chip.conecta(contexto);
  const p = await contexto.newPage(), texto = id => p.locator('#' + id).textContent();
  p.on('pageerror', e => quejas.push(e.stack)).on('console', c => c.type() === 'error' && !/ERR_FAILED|status of 4/.test(c.text()) && quejas.push(c.text()));
  t.after(() => contexto.close());
  await p.goto(pathToFileURL(archivo).href);
  await p.waitForFunction(() => document.getElementById('nombre').textContent !== 'Encendiendo');
  return {
    p, quejas, pedidos, texto,
    dicho: k => pedidos.at(k).contents[0].parts.at(-1).text,
    leyes: () => p.locator('#leyes li').allTextContents(),
    pide: async s => { await p.fill('#dicho', s); await p.press('#dicho', 'Enter'); },
    async pega(clave) { await p.fill('#clave', clave); await p.click('#usaClave'); },
    dice: (id, x, plazo) => hasta(`que ${id} diga ${x}`, async () => x.test(await texto(id)), plazo),
  };
}
const FARO = 'UNIVERSO "Faro"\nLUZ 80\nPINTA agua rect 0 60 100 100\n';

test('sin placa: pegar la clave, pedir, y que se acuerde', COMO, async t => {
  const v = await abre(t, (_, n) => n < 3 ? FARO : { estado: 429, cuerpo: cuota('PerDay') });
  await v.dice('parteTexto', /Falta la clave de Gemini/);
  await v.pega('esta-no-es-la-buena');
  await v.dice('menteDice', /no reconoce la clave/);
  assert.equal(await v.p.evaluate(() => JSON.parse(localStorage['demiurgo.gemini']).clave), '');
  await v.pega(CLAVE);
  await v.dice('menteDice', /Gemini 3\.8 Flash, a la escucha/);
  assert.equal(await v.p.locator('#ponClave').isVisible(), false);
  await v.pide('un faro');
  await v.dice('parteTexto', /3 leyes nuevas/);
  assert.deepEqual(await v.leyes(), ['# un faro', 'UNIVERSO "Faro"', 'LUZ 80', 'PINTA agua rect 0 60 100 100']);
  assert.match(v.dicho(0), /LA PERSONA PIDE\nun faro$/);
  assert.match(v.pedidos[0].systemInstruction.parts[0].text, /Eres el Demiurgo[^]*# Volver[^]*REACCION/);
  assert.match(v.pedidos[0].contents[0].parts[0].inlineData.data, /^iVBORw0KGgo/);
  await v.dice('gasto', /Hoy, 1 petición/);

  await v.p.reload();
  await v.dice('menteDice', /a la escucha/);
  await v.dice('gasto', /Hoy, 1 petición/);
  await v.p.click('#ajusta');
  await v.p.selectOption('#modelo', 'gemini-3.5-flash-lite');
  await v.p.selectOption('#piensa', 'HIGH');
  await v.pide('otro faro');
  await v.dice('parteTexto', /3 leyes nuevas/);
  assert.equal(v.pedidos[1].generationConfig.thinkingConfig.thinkingLevel, 'HIGH');
  await v.pide('y otro');
  await v.dice('parteTexto', /Se ha acabado lo gratis de hoy con Gemini 3\.5 Flash-Lite/);

  await v.p.click('#olvidaClave');
  await v.dice('menteDice', /olvidada/);
  assert.equal(await v.p.evaluate(() => localStorage['demiurgo.gemini'].includes('clave-de-mentira')), false);
  // De la página no sale nada más que hacia Google, ni queriendo.
  assert.equal(await v.p.evaluate(() => fetch('https://example.com').then(() => 'sale', () => 'no sale')), 'no sale');
  assert.deepEqual(v.quejas.filter(x => !/Content Security Policy|example\.com|lo gratis de hoy/.test(x)), []);
});

test('con la placa por cable', { ...COMO, skip: COMO.skip || (!QEMU && 'falta QEMU'), timeout: 200_000 }, async t => {
  const chip = new Chip({}), v = await abre(t, (_, n) => n === 1 ? FARO + 'PREGUNTA "¿Lo encendemos?" "Sí" "No"\n' : 'LUZ 100\nDI "Hecho"\n', chip);
  t.after(() => { if (!t.passed) console.error(chip.dicho.slice(-1500), chip.ordenes.slice(-20)); chip.fin(); });
  await v.pega(CLAVE);
  await v.dice('menteDice', /a la escucha/);
  chip.ocupado = true;
  await v.p.click('#conecta');
  await v.dice('placaDice', /ocupado.*página del instalador/);
  chip.ocupado = false; chip.elige = false;
  await v.p.click('#conecta');
  await v.dice('placaDice', /No has elegido ninguna/);
  chip.elige = true;
  await v.p.click('#conecta');
  await v.dice('placaDice', /demiurgo-\w+, conectada por el cable/, 60_000);
  await hasta('que la página se pase a la placa', () => v.p.locator('#gemela').isVisible());
  assert.match(await v.texto('gemela'), /por cable/);

  await hasta('que cuente cómo está', () => /^S t=.* u=\S/m.test(chip.dicho), 60_000);
  const arranques = chip.arranques.length;
  await v.pide('un faro');
  await v.dice('parteTexto', /4 leyes nuevas/, 30_000);
  await hasta('el faro en la placa', () => /^U Faro\r?$/m.test(chip.dicho), 20_000);
  assert.match(v.pedidos[0].contents[0].parts[0].inlineData?.data || '', /^iVBORw0KGgo/, 'la foto de la placa');
  assert.match(v.dicho(0), /PANTALLA 320x240[^]*MATERIAS[^]*LA PERSONA PIDE\nun faro$/);
  assert.equal(chip.ordenes.includes('PREGUNTA "¿Lo encendemos?" "Sí" "No"'), true);
  await v.dice('nombre', /Faro/);

  // Lo que se toca aquí se toca allí
  const r = await v.p.locator('#pantalla').boundingBox();
  await v.p.click('.materia[data-orden=lava]');
  await hasta('la lava en el dedo', () => chip.ordenes.includes('DEDO lava'));
  assert.ok(r.width > 100);

  await v.p.click('#conecta');
  await v.dice('placaDice', /Desconectada/);
  await hasta('la despedida', () => chip.ordenes.includes('!adios'));
  await v.p.click('#conecta');
  await v.dice('placaDice', /conectada por el cable/, 30_000);
  assert.equal(chip.arranques.length, arranques, 'desconectar y conectar no la reinicia');
  await chip.desenchufa();
  await v.dice('placaDice', /Se ha soltado/);
  await v.dice('parteTexto', /La placa se ha ido/);
  assert.deepEqual(v.quejas, []);
});
