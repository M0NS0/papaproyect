// La página de la sesión: lo que se deja en el buzón de GitHub acaba en la pantalla, y con un ESP32
// emulado al otro lado del cable, en la placa.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import { createRequire } from 'node:module';
import os from 'node:os';
import path from 'node:path';
import { after, test } from 'node:test';
import { pathToFileURL } from 'node:url';
import { hasta } from './banco.mjs';
import { Chip, QEMU } from './chip.mjs';

let chromium;
try { ({ chromium } = createRequire(import.meta.url)('playwright')); } catch {}
const COMO = { skip: chromium ? false : 'falta Playwright', timeout: 120_000 };
const carpeta = fs.mkdtempSync(path.join(os.tmpdir(), 'sesion-')), archivo = path.join(carpeta, 'sesion.html');
let navegador;
after(async () => { await (await navegador)?.close(); fs.rmSync(carpeta, { recursive: true, force: true }); });

async function abre(t, buzon, chip) {
  navegador ??= chromium.launch();
  if (!fs.existsSync(archivo)) execFileSync('python3', [path.join(import.meta.dirname, '../../sesion/construir.py'), archivo]);
  const contexto = await (await navegador).newContext({ viewport: { width: 1280, height: 900 }, reducedMotion: 'reduce', permissions: ['clipboard-read', 'clipboard-write'] }), quejas = [], pedidos = [];
  t.after(() => contexto.close());
  await contexto.route(/^https?:/, r => {
    const u = r.request().url();
    const api = u === 'https://api.github.com/repos/M0NS0/papaproyect/contents/sesion/buzon.gen?ref=claude/loving-thompson-qegbus';
    if (!api && u !== 'https://raw.githubusercontent.com/M0NS0/papaproyect/refs/heads/claude/loving-thompson-qegbus/sesion/buzon.gen') return r.abort();
    pedidos.push(u);
    if (api && buzon.tope) return r.fulfill({ status: 403, headers: { 'access-control-allow-origin': '*' }, body: '{"message":"API rate limit exceeded"}' });
    return r.fulfill({ status: buzon.estado || 200, contentType: 'text/plain', headers: { 'access-control-allow-origin': '*' }, body: buzon.t });
  });
  if (chip) await chip.conecta(contexto);
  const p = await contexto.newPage(), texto = id => p.locator('#' + id).textContent();
  p.on('pageerror', e => quejas.push(e.stack)).on('console', c => c.type() === 'error' && !/ERR_FAILED|status of [45]/.test(c.text()) && quejas.push(c.text()));
  await p.goto(pathToFileURL(archivo).href);
  await p.waitForFunction(() => document.getElementById('nombre').textContent !== 'Encendiendo');
  return { p, quejas, mira: () => p.click('#miraYa'), pedidos, texto, leyes: () => p.locator('#leyes li').allTextContents(),
    dice: (id, x, plazo = 25_000) => hasta(`que ${id} diga ${x}`, async () => x.test(await texto(id)), plazo) };
}
const FARO = 'UNIVERSO "Faro"\nLUZ 80\nPINTA agua rect 0 60 100 100';

test('sin placa, las cartas se ven en la página', COMO, async t => {
  const buzon = { t: '# carta 1\n' }, v = await abre(t, buzon);
  await v.dice('menteDice', /A la espera/);
  assert.equal(await v.p.locator('#repite').isDisabled(), true);
  buzon.t = `# carta 2\n# un faro\n${FARO}\n`;
  await v.mira();
  await v.dice('menteDice', /«Faro» \(carta 2\)/);
  await v.dice('nombre', /Faro/);
  assert.deepEqual(await v.leyes(), ['# un faro', ...FARO.split('\n')]);
  buzon.t = '# carta 1\nUNIVERSO "Una copia vieja"\n';  // el camino puede servir algo atrasado
  const n = v.pedidos.length;
  await v.mira();
  await hasta('que vuelva a mirar', () => v.pedidos.length > n);
  await v.dice('menteDice', /carta 2/);
  buzon.t = '# carta 3\nLUZ 20\n';  // un retoque se suma a lo que hay
  buzon.tope = true;                // y si GitHub dice basta, va por el otro camino
  await v.mira();
  await v.dice('menteDice', /un retoque \(carta 3\)/);
  assert.deepEqual(await v.leyes(), ['# un faro', ...FARO.split('\n'), 'LUZ 20']);
  assert.match(v.pedidos.at(-1), /^https:..raw/);

  await v.p.click('#cuentale');
  const t1 = await hasta('el resumen copiado', () => v.p.evaluate(() => navigator.clipboard.readText()));
  assert.match(t1, /Sin placa conectada[^]*Última carta: 3[^]*LUZ 20$/);
  await v.p.evaluate(() => navigator.clipboard.writeText('hola'));
  await v.p.click('#pega');
  await v.dice('pega', /no es un universo/);
  await v.p.evaluate(() => navigator.clipboard.writeText('UNIVERSO "Del artefacto"\nLUZ 50'));
  await v.dice('pega', /Pegar leyes/);
  await v.p.click('#pega');
  await v.dice('nombre', /Del artefacto/);
  // Pedir aquí no lleva a ninguna parte, y se dice adónde ir.
  await v.p.fill('#dicho', 'xyzzy');
  await v.p.press('#dicho', 'Enter');
  await v.dice('parteTexto', /pídeselo allí/);
  assert.deepEqual(v.quejas, []);
});

test('si el buzón falla se dice, y se recupera', COMO, async t => {
  const buzon = { t: '', estado: 503 }, v = await abre(t, buzon);
  await v.dice('menteDice', /GitHub contesta 503/, 40_000);
  Object.assign(buzon, { estado: 200, t: `# carta 5\n${FARO}` });
  await v.dice('menteDice', /«Faro» \(carta 5\)/, 90_000);  // sin tocar nada
  assert.deepEqual(v.quejas, []);
});

test('con la placa por cable', { ...COMO, skip: COMO.skip || (!QEMU && 'falta QEMU'), timeout: 240_000 }, async t => {
  const chip = new Chip({}), buzon = { t: `# carta 7\n${FARO}\n` }, v = await abre(t, buzon, chip);
  t.after(() => { if (!t.passed) console.error(chip.dicho.slice(-1500), chip.ordenes.slice(-20)); chip.fin(); });
  await v.dice('nombre', /Faro/);
  await v.p.click('#conecta');
  await v.dice('placaDice', /demiurgo-\w+, conectada por el cable/, 60_000);
  await hasta('la carta que esperaba, en la placa', () => /^U Faro\r?$/m.test(chip.dicho), 40_000);
  buzon.t = '# carta 8\n# de noche\nLUZ 5\nPINTA fuego circulo 50 50 5\n';
  await v.mira();
  await hasta('el retoque en la placa', () => chip.ordenes.includes('PINTA fuego circulo 50 50 5'), 30_000);
  assert.equal(chip.ordenes.some(o => /carta|de noche/.test(o)), false);
  await hasta('la página y la placa, iguales', async () => (await v.leyes()).at(-1) === 'PINTA fuego circulo 50 50 5');
  await v.p.evaluate(() => 0);
  await v.p.click('#cuentale');
  assert.match(await hasta('el resumen', () => v.p.evaluate(() => navigator.clipboard.readText())), /Placa demiurgo-\w+, universo "Faro"[^]*Última carta: 8/);
  // Alguien se instala en ese mundo, y el resumen dice cómo está.
  const antes = chip.dicho.length;
  buzon.t = '# carta 9\nHABITANTE nombre="Lumi"\nIDEA torre alto\n';
  await v.mira();
  await hasta('que cuente cómo está', () => /^V nombre=Lumi /m.test(chip.dicho.slice(antes)), 30_000);
  await v.p.click('#cuentale');
  await hasta('el resumen con él', async () => /Quien vive ahí: nombre=Lumi animo=\d+/.test(await v.p.evaluate(() => navigator.clipboard.readText())));
  // Al volver a conectar no se repite lo que ya tenía; con el botón, sí.
  const veces = () => chip.ordenes.filter(o => o === 'IDEA torre alto').length;
  assert.equal(veces(), 1);
  await v.p.click('#conecta');
  await v.dice('placaDice', /Desconectada/);
  await v.p.click('#conecta');
  await v.dice('placaDice', /conectada por el cable/, 30_000);
  await new Promise(r => setTimeout(r, 5000));
  assert.equal(veces(), 1);
  await v.p.click('#repite');
  await hasta('lo último, otra vez', () => veces() === 2);
  assert.deepEqual(v.quejas, []);
});
