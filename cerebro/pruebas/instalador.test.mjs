// El instalador de un solo archivo, en un navegador de verdad, contra un ESP32 emulado: graba la
// placa entera, y quien «mira» su pantalla elige en la página el dibujo que más se le parece.
//   pio run -d ../firmware -e emulador
//   QEMU=/ruta/a/qemu-system-xtensa npm test
import assert from 'node:assert/strict';
import { randomBytes } from 'node:crypto';
import fs from 'node:fs';
import { createRequire } from 'node:module';
import os from 'node:os';
import path from 'node:path';
import { after, describe, test } from 'node:test';
import { pathToFileURL } from 'node:url';
import { espera, hasta } from './banco.mjs';
import { Chip, PIEZAS, QEMU, instalador } from './chip.mjs';

let chromium;
try { ({ chromium } = createRequire(import.meta.url)('playwright')); } catch {}
const COMO = { skip: !QEMU ? 'falta QEMU' : !chromium && 'falta Playwright', timeout: 240_000 };
const carpeta = fs.mkdtempSync(path.join(os.tmpdir(), 'instalador-'));
let navegador, pagina;
after(async () => { await (await navegador)?.close(); fs.rmSync(carpeta, { recursive: true, force: true }); });

async function abre(t, cosas = {}, vista = {}) {
  navegador ??= chromium.launch();
  pagina ??= pathToFileURL(instalador(carpeta)).href;
  const chip = new Chip(cosas), contexto = await (await navegador).newContext({ viewport: { width: 1200, height: 900 }, reducedMotion: 'reduce', ...vista }), quejas = [];
  await chip.conecta(contexto);
  const p = await contexto.newPage();
  p.on('pageerror', e => quejas.push(e.stack)).on('console', m => m.type() === 'error' && quejas.push(m.text())).on('request', q => /^(file|data|blob):/.test(q.url()) || quejas.push(`pide ${q.url()}`));
  t.after(async () => {
    if (!t.passed) console.error(`--- la página:\n${(await v.diario()).slice(-2500)}\n--- la placa, tras ${chip.arranques}:\n${chip.dicho.slice(-1200)}`);
    await contexto.close();
    chip.fin();
  });
  await p.goto(pagina);
  const v = {
    chip, p, quejas,
    diario: () => p.locator('#diario').textContent(),
    pulsa: n => p.getByRole('button', { name: n, exact: true }).click(),
    paso: (titulo, vista, plazo = 40_000) => hasta(`el paso «${titulo}»`, () => p.locator(`#pasos [aria-current=step]:has(h2:text-is("${titulo}")) [data-v=${vista}]`).isVisible(), plazo),
    sinAviso: () => hasta('que se vaya el aviso', async () => !await p.locator('#aviso').isVisible(), 40_000),
    aviso: (x, plazo) => hasta(`el aviso ${x}`, async () => await p.locator('#aviso').isVisible() && x.test(await p.locator('#aviso').textContent()), plazo),
    // Lo que se ve en un trozo de la página, con el mismo detalle que el cristal de la placa: un
    // píxel de cada 8x8. Según hacia dónde mire la imagen es uno o el de al lado, así que salen cuatro.
    async ve(donde) {
      const png = await donde.screenshot(), otra = await (await navegador).newPage();
      try {
        return await otra.evaluate(async b64 => {
          const i = new Image;
          i.src = 'data:image/png;base64,' + b64;
          await i.decode();
          const c = new OffscreenCanvas(i.width, i.height).getContext('2d');
          c.drawImage(i, 0, 0);
          const d = c.getImageData(0, 0, i.width, i.height).data;
          const punto = (x, y) => { const k = 4 * (Math.floor(y / 240 * i.height) * i.width + Math.floor(x / 320 * i.width)); return [d[k], d[k + 1], d[k + 2]]; };
          return [[4.5, 4.5], [3.5, 4.5], [4.5, 3.5], [3.5, 3.5]].map(([dx, dy]) => Array.from({ length: 30 }, (_, y) => Array.from({ length: 40 }, (_, x) => punto(x * 8 + dx, y * 8 + dy))));
        }, png.toString('base64'));
      } finally { await otra.close(); }
    },
  };
  return v;
}
const distancia = (a, b) => { const x = a.flat(2), y = b.flat(2); return x.reduce((s, v, k) => s + Math.abs(v - y[k]), 0) / x.length; };
// Lo que dista el cristal de un dibujo de la página: el suyo, por mucho que se escale, a menos de 3.
const lejos = (cristal, dibujo) => Math.min(...dibujo.map(d => distancia(cristal, d)));

// Cada chip emulado, con su navegador, pide unos cuatro núcleos; con menos, se pasan los plazos.
describe('el instalador', { concurrency: Math.min(4, Math.ceil(os.availableParallelism() / 4)) }, () => {
test('graba la placa, la comprueba y la deja en marcha', COMO, async t => {
  const v = await abre(t, { flash: randomBytes(4 << 20) }, { reducedMotion: 'no-preference' }), { chip, p } = v;  // de fábrica trae otro programa
  await v.paso('Instala el programa', 'inicio');
  await v.pulsa('Instalar');
  assert.deepEqual((await p.evaluate(() => navigator.serial.pedidos))[0].filters.map(f => f.usbVendorId), [0x1a86, 0x10c4, 0x0403, 0x303a]);
  await v.paso('Comprueba la pantalla', 'igual', 120_000);
  const flash = fs.readFileSync(chip.flash);
  for (const [sitio, r] of PIEZAS) {
    const d = fs.readFileSync(r);
    if (sitio !== 0xe000) assert.ok(flash.subarray(sitio, sitio + d.length).equals(d), `no es igual lo grabado en ${sitio.toString(16)}`);
  }
  assert.equal((await v.diario()).match(/Hash of data verified/g).length, 4);
  assert.equal(chip.arranques.at(-1), 'normal');

  // La carta de la placa es la de la página
  await hasta('que la carta se vea igual en los dos sitios', async () => lejos(await chip.cristal(), await v.ve(p.locator('#carta'))) < 3);
  await v.pulsa('Se ve igual');
  await v.pulsa('Sale donde toco');
  await v.paso('Dile cuál es tu WiFi', 'red');
  await v.pulsa('Ahora no');
  await v.paso('Ya funciona', 'fin');
  const nombre = () => p.locator('#nombre').textContent(), en = () => chip.dicho.match(/^U (.+?)\r?$/gm)?.at(-1).slice(2).trim();
  await hasta('que la placa esté en marcha y la página lo sepa', async () => en() && Buffer.from(en(), 'latin1').toString() === await nombre(), 30_000);
  const antes = await nombre();
  await v.pulsa('Siguiente universo');
  await hasta('otro universo en los dos sitios', async () => await nombre() !== antes);
  await p.fill('#frase', 'Hola, "universo"');
  await v.pulsa('Escribir');
  await hasta('la frase en la placa', () => chip.ordenes.includes(`DI "Hola, 'universo'" 8`));
  assert.ok(!chip.caida, chip.caida);
  assert.deepEqual(v.quejas, []);
});

test('si se ve rara, basta con pulsar el dibujo que se le parece', COMO, async t => {
  const v = await abre(t, {}, { deviceScaleFactor: 3 }), { chip, p } = v;
  await v.pulsa('Ya está instalado');
  await v.paso('Comprueba la pantalla', 'igual');
  const bien = await v.ve(p.locator('#carta')), quieto = async () => {  // cuando termina de repintarse
    for (let c = await chip.cristal(), antes; ; antes = c, c = await chip.cristal()) if (antes && !distancia(c, antes)) return c;
  };
  await v.pulsa('Se ve distinta');
  const botones = await p.locator('.variantes button[data-que]').all(), dibujos = [];
  for (const b of botones) dibujos.push({ b, nombre: await b.textContent(), imagen: await v.ve(b.locator('.carta')) });
  await v.pulsa('Volver');
  // Da lo mismo una pantalla rara con los ajustes normales que una normal con los ajustes raros.
  // Si falla una cosa se acierta a la primera; si fallan varias, en cuatro veces como mucho.
  for (const [colores, giro, suyo] of [[1, 1, 'Colores en negativo'], [2, 1, 'Rojo y azul cambiados'], [3, 1, 'Las dos cosas'], [0, 3, 'Boca abajo'],
    [0, 7, 'Como en un espejo'], [0, 5, 'En espejo y boca abajo'], [1, 7], [2, 3], [3, 5]]) {
    const van = chip.dicho.length, elegidos = [];
    chip.di(`!colores ${colores}\n!gira ${giro}`);
    await hasta('que cambie', () => chip.dicho.includes(`giro ${giro}, colores ${colores}`, van));
    for (let c; lejos(c = await quieto(), bien) > 3;) {
      assert.ok(elegidos.length < (suyo ? 1 : 4), `con colores ${colores} y giro ${giro} no se arregla con ${elegidos.join(', ')}`);
      const [d] = dibujos.map(d => ({ ...d, lejos: lejos(c, d.imagen) })).sort((a, b) => a.lejos - b.lejos);
      elegidos.push(d.nombre);
      await v.pulsa('Se ve distinta');
      await d.b.click();
      await v.paso('Comprueba la pantalla', 'igual');
    }
    if (suyo) assert.deepEqual(elegidos, [suyo]);
    t.diagnostic(`colores ${colores} y giro ${giro}: ${elegidos.join(', ')}`);
  }
  assert.deepEqual(v.quejas, []);
});

test('si se equivoca de pantalla prueba con la otra, y si el dedo no acierta se calibra', COMO, async t => {
  const v = await abre(t, { pantalla: 1, modelo: 1 }), { chip, p } = v;  // con la otra clase de pantalla
  await v.pulsa('Ya está instalado');
  await v.paso('Comprueba la pantalla', 'igual');
  const bien = await v.ve(p.locator('#carta')), sale = async () => lejos(await chip.cristal(), bien) < 3;
  await hasta('la carta', sale);
  chip.di('!panel 2');
  await hasta('que se equivoque', () => /pantalla ST7789 a la fuerza/.test(chip.dicho));
  await hasta('que salude', () => chip.dicho.split('ST7789 a la fuerza')[1].includes('H id='));
  chip.di('!carta 60');
  await espera(700);
  assert.equal(await sale(), false);
  await v.pulsa('Se ve distinta');
  await p.getByRole('button', { name: 'En negro, en blanco o con rayas' }).click();
  await v.paso('Comprueba la pantalla', 'igual');
  await hasta('la carta, en la otra', sale);

  await v.pulsa('Se ve igual');
  await v.pulsa('Sale en otro sitio');
  await v.paso('Comprueba la pantalla', 'flechas');
  const esquinas = [[0, 0], [39, 0], [0, 29], [39, 29]], vistas = [];
  for (let k = 0; k < 4; k++) {
    const e = await hasta('la flecha', async () => {
      const c = await chip.cristal();
      return esquinas.find(e => !vistas.includes(e) && [0, 1, 2].some(j => [0, 1, 2].some(i => c[Math.abs(e[1] - j)][Math.abs(e[0] - i)][1] > 200)));
    });
    vistas.push(e);
    chip.di(`!toca ${e[1] ? 0 : 239} ${e[0] ? 319 : 0} 800`);
  }
  await v.paso('Comprueba la pantalla', 'dedo');
  await v.pulsa('Sale donde toco');
  await v.paso('Dile cuál es tu WiFi', 'red');
  assert.ok(!chip.caida, chip.caida);
  assert.deepEqual(v.quejas, []);
});

test('la WiFi, con lo peor que cabe en un nombre, a la segunda', COMO, async t => {
  const RED = 'Casa "Cía" & <2G>', CLAVE = 'c%o+n tr=a&ñ"\\1', v = await abre(t), { chip, p } = v;
  await v.pulsa('Ya está instalado');
  await v.paso('Comprueba la pantalla', 'igual');
  await v.pulsa('Se ve igual');
  await v.pulsa('No sale');
  await v.paso('Dile cuál es tu WiFi', 'red');
  await p.fill('#red', RED);
  await p.fill('#clave', 'corta');
  await v.pulsa('Conectar');
  await v.aviso(/es corta/);
  await p.fill('#clave', 'se me ha olvidado');
  await v.pulsa('Conectar');
  await v.paso('Dile cuál es tu WiFi', 'conectando');
  await hasta('que se reinicie', () => /guardado; reinicio[^]*^H id=/m.test(chip.dicho), 30_000);
  chip.di('!router 0');
  await v.aviso(/No ha podido entrar en «Casa "Cía" & <2G>»/, 30_000);
  await p.fill('#clave', CLAVE);
  const van = chip.dicho.length;
  await v.pulsa('Conectar');
  await v.paso('Ya funciona', 'fin');
  assert.match(await p.locator('#pasos .resumen').last().textContent(), /Conectada a «Casa "Cía" & <2G>»/);
  assert.ok(Buffer.from(chip.dicho.slice(van), 'latin1').toString().includes(`I busca la WiFi «${RED}» con la clave «${CLAVE}»`), chip.dicho.slice(van));
  const suyo = (await v.diario()).split('\n').filter(l => l.includes('»  ') || / » /.test(l)).join('\n');
  assert.match(suyo, /!wifi .*clave de 15 letras/);
  assert.ok(!suyo.includes('olvidado') && !suyo.includes('tr=a'), 'la clave sale en los detalles');
  assert.deepEqual(v.quejas, []);
});

test('los tropiezos se explican, y se sale de ellos', COMO, async t => {
  const v = await abre(t), { chip, p } = v, pedidos = () => p.evaluate(() => navigator.serial.pedidos.length);
  chip.elige = false;
  await v.pulsa('Instalar');
  await v.aviso(/¿No sale la placa en la lista\?.*CH340/);
  chip.elige = true;
  chip.ocupado = true;
  await v.pulsa('Ver todos los puertos');
  await v.aviso(/Otro programa está usando la placa/);
  assert.deepEqual(await p.evaluate(() => navigator.serial.pedidos.at(-1)), {});
  assert.equal(await pedidos(), 2);

  // Una que no sabe entrar sola en modo de grabación: hay que pulsar BOOT
  chip.ocupado = false;
  chip.sinBoot = true;
  await v.pulsa('Probar otra vez');
  await v.paso('Instala el programa', 'grabando');
  await hasta('la pista', () => p.locator('#pista').isVisible(), 20_000);
  chip.boot = true;
  await hasta('que grabe', async () => parseInt(await p.locator('#tanto').textContent()) > 4, 40_000);
  assert.equal(await p.locator('#pista').isVisible(), false);
  assert.equal(await pedidos(), 2, 'pregunta otra vez por el puerto');

  await chip.desenchufa();
  await v.aviso(/Se ha cortado la conexión.*No se ha estropeado nada/);
  await v.paso('Instala el programa', 'inicio');
  assert.deepEqual(v.quejas, []);
});

test('si el cable no aguanta la velocidad alta repite despacio, y si se suelta se reconecta', COMO, async t => {
  const v = await abre(t), { chip, p } = v, pedidos = () => p.evaluate(() => navigator.serial.pedidos.length);
  chip.lento = true;
  await v.pulsa('Instalar');
  await hasta('que repita despacio', async () => /Repito a 115200/.test(await v.diario()), 40_000);
  await v.paso('Comprueba la pantalla', 'igual', 90_000);
  assert.equal(await pedidos(), 1);

  await chip.desenchufa();
  await v.aviso(/Se ha soltado la placa/);
  await v.pulsa('Reconectar');
  await v.sinAviso();
  await v.paso('Comprueba la pantalla', 'igual');
  assert.equal(await pedidos(), 2, 'al desenchufarla se pierde el permiso');

  // Si ya había acabado, al reconectar se queda donde estaba
  for (const b of ['Se ve igual', 'Sale donde toco', 'Ahora no']) await v.pulsa(b);
  await v.paso('Ya funciona', 'fin');
  await chip.desenchufa();
  await v.aviso(/Se ha soltado la placa/);
  await v.pulsa('Reconectar');
  await v.sinAviso();
  await v.paso('Ya funciona', 'fin');
  assert.deepEqual(v.quejas, []);
});

test('si la placa se cae sola se explica por qué, y se sigue adelante', COMO, async t => {
  const v = await abre(t, { pantalla: 2 << 4 }), { chip } = v, cartas = () => chip.ordenes.filter(o => o === '!carta 120').length;  // ya se ha caído dos veces
  await v.pulsa('Ya está instalado');
  await v.paso('Comprueba la pantalla', 'igual');
  await hasta('la carta', () => cartas() === 1);
  for (let k = 0; k < 4; k++) {
    const van = chip.dicho.length;
    await chip.cae();
    await hasta('que vuelva en sí', () => /^H id=/m.test(chip.dicho.slice(van)), 30_000);
    if (!k) await hasta('que vuelva la carta', () => cartas() === 2);
  }
  await v.aviso(/se reinicia una y otra vez.*falta de corriente/);
  await v.pulsa('Reconectar');
  await v.sinAviso();
  await v.pulsa('Se ve igual');
  await v.pulsa('Sale donde toco');
  await v.aviso(/Al encender la WiFi, la placa se cae.*falta de corriente/);
  await v.pulsa('Ahora no');
  await v.paso('Ya funciona', 'fin');
  assert.ok(!chip.dicho.includes('portal abierto'));
  assert.deepEqual(v.quejas, []);
});

test('una placa con otro programa no contesta, y se dice', COMO, async t => {
  const v = await abre(t, { flash: Buffer.alloc(4 << 20, 0xff) });
  await v.pulsa('Ya está instalado');
  await v.aviso(/La placa no contesta.*RST/, 40_000);
  assert.deepEqual(v.quejas, []);
});
});
