// La página de verdad, en un navegador, con el cerebro de verdad y una placa de mentira.
// Hace falta Playwright con Chromium (npm i -g playwright; npx playwright install chromium).
import assert from 'node:assert/strict';
import { createRequire } from 'node:module';
import { after, test } from 'node:test';
import { dicho, enciende, espera, hasta } from './banco.mjs';

let chromium;
try { ({ chromium } = createRequire(import.meta.url)('playwright')); } catch {}
const opciones = { skip: chromium ? false : 'falta Playwright' };
let navegador;
after(() => navegador?.close());

async function abre(t, c, cosas = {}) {
  navegador ??= await chromium.launch();
  const contexto = await navegador.newContext({ viewport: { width: 1200, height: 900 }, ...cosas }), p = await contexto.newPage(), quejas = [];
  await contexto.route(u => u.hostname !== '127.0.0.1', r => r.abort());  // ni tipografías ni nada de fuera
  p.on('pageerror', e => quejas.push(e.stack));
  t.after(() => contexto.close());
  await p.goto(c.url);
  await p.waitForFunction(() => document.getElementById('nombre').textContent !== 'Encendiendo');
  const texto = id => p.locator('#' + id).textContent();
  return {
    p, quejas, texto,
    leyes: () => p.locator('#leyes li').allTextContents(),
    async toca(x, y) {  // en % de la pantalla
      const r = await p.locator('#pantalla').boundingBox();
      await p.mouse.move(r.x + r.width * x / 100, r.y + r.height * y / 100);
      await p.mouse.down();
      await espera(60);
      await p.mouse.up();
    },
    pide: async s => { await p.fill('#dicho', s); await p.press('#dicho', 'Enter'); },
    pinta: () => p.evaluate(() => {  // cuántos colores distintos hay en la pantalla
      const c = document.getElementById('pantalla'), d = new Uint32Array(c.getContext('2d').getImageData(0, 0, c.width, c.height).data.buffer);
      return [c.width, c.height, new Set(d).size];
    }),
    pregunta: () => p.evaluate(() => {  // ¿se ve el borde claro de los botones?
      const c = document.getElementById('pantalla'), y = Math.round(c.height * 0.82), d = c.getContext('2d').getImageData(0, y, c.width, 16).data;
      let n = 0;
      for (let i = 0; i < d.length; i += 4) n += d[i] > 150 && d[i + 1] > 150 && d[i + 2] > 150;
      return n > c.width / 2;
    }),
  };
}

test('la placa aparece como una pantalla más y la página es su mando', opciones, async t => {
  const FARO = 'UNIVERSO "Faro"\nLUZ 80\nPINTA agua rect 0 60 100 100\nPREGUNTA "¿Lo encendemos?" "Sí" "No"\n';
  const c = await enciende(t, (q, n) => ({ texto: n === 1 ? FARO : `DI "Vale ${n}"\n`, ritmo: 1 }));
  const v = await abre(t, c);
  assert.equal(await v.p.locator('#gemela').isVisible(), false);
  await hasta('el gasto', async () => /Hoy 0,00 \$ de 1,00 \$/.test(await v.texto('gasto')));

  const placa = await c.placa();
  placa.leyes = 'UNIVERSO "Isla"\nPINTA arena rect 0 80 100 100\nDEDO agua 3';
  placa.di('C isla');  // la placa carga un universo suyo; el cerebro le pregunta sus leyes
  await hasta('que la página se pase a la placa', async () => (await v.leyes()).length === 3 && await v.p.locator('#gemela').isVisible());
  assert.equal(await v.p.inputValue('#talla'), 'placa:demiurgo-0001');
  assert.match(await v.texto('gemela'), /demiurgo-0001, por WiFi/);
  assert.equal(await v.p.locator('#pausa').isVisible(), false);
  placa.signos();
  await hasta('los signos de la placa, no los de la página', async () => /^0:09, 20 °C, 3 criaturas/.test(await v.texto('pulso')));

  // Tocar aquí es tocar allí
  await v.toca(50, 40);
  await hasta('el toque en la placa', () => placa.oido.some(l => /^!dedo 1(59|60|61) 9[5-7] 1$/.test(l)) && /^!dedo \d+ \d+ 0$/.test(placa.oido.findLast(l => l.startsWith('!dedo'))));
  await v.p.click('.materia[data-orden=lava]');
  await hasta('la lava en el dedo', () => placa.oido.includes('DEDO lava'));
  await v.p.click('.materia[data-orden=""]');
  await hasta('lo de aquí', () => placa.oido.at(-1) === 'DEDO agua 3');

  // Pedir
  await v.pide('un faro');
  await hasta('que el faro llegue a los dos sitios', async () => placa.oido.includes('UNIVERSO "Faro"') && await v.texto('nombre') === 'Faro' && (await v.leyes()).length === 5);
  assert.deepEqual((await v.leyes()).slice(0, 2), ['# un faro', 'UNIVERSO "Faro"']);
  assert.match(dicho(c.claude.pedidos[0]), /la persona la toca desde su móvil|se toca con el dedo/);
  await hasta('el parte', async () => /4 leyes nuevas/.test(await v.texto('parteTexto')));
  assert.equal(await v.texto('crear'), 'Crear');

  // Contestar en la página: una sola respuesta, y la placa retira la pregunta
  await hasta('que se vea la pregunta', async () => await v.pregunta() && (await espera(500), v.pregunta()));  // el agua también brilla al tejerse
  const antes = placa.oido.length;
  await v.toca(25, 92);
  await hasta('que Claude lo sepa', () => c.claude.pedidos.length === 2);
  assert.match(dicho(c.claude.pedidos[1]), /A «¿Lo encendemos\?» ha respondido «Sí»/);
  assert.ok(placa.oido.slice(antes).includes('CALLA'));
  assert.ok(!placa.oido.slice(antes).some(l => l.startsWith('!dedo')));
  await hasta('que acabe', async () => /1 ley nueva/.test(await v.texto('parteTexto')));

  // Un universo de la galería
  const van = placa.oido.length;
  await v.p.locator('#galeria .mundo button').first().click();
  await hasta('que se cargue en la placa', () => placa.oido.slice(van).some(l => l.startsWith('UNIVERSO')));
  assert.ok(placa.oido.slice(van).includes('!olvida'));
  await hasta('y en la página', async () => (await v.leyes()).length > 5 && await v.texto('nombre') === placa.nombre);
  await hasta('que se pinte', async () => { const [w, h, colores] = await v.pinta(); return w === 320 && h === 240 && colores > 40; });

  // Guardar en los dos sitios
  const guardar = v.p.click('#guarda');
  await hasta('que llegue entero', () => placa.oido.at(-1) === '!fin');
  placa.di('I guardado');
  await guardar;
  await hasta('la confirmación', async () => /y en la placa/.test(await v.texto('guarda')));

  // Se va y vuelve
  placa.c.destroy();
  await hasta('que la página siga sola', async () => !await v.p.locator('#gemela').isVisible() && /se ha ido/.test(await v.texto('parteTexto')));
  assert.equal(await v.p.inputValue('#talla'), '320x240');
  assert.equal(await v.p.locator('#pausa').isVisible(), true);
  await c.placa();
  await hasta('que vuelva a la placa', () => v.p.locator('#gemela').isVisible());
  assert.deepEqual(v.quejas, []);
});

test('el cuaderno de la mente: lo que cree, lo que esperaba y los corazones', opciones, async t => {
  const c = await enciende(t, p => /LA PERSONA PIDE/.test(dicho(p)) ? '# idea: un faro que da sombra\n# estilo "linterna mágica": negro y un solo haz\n# espero 7: le gusta la noche\n# aprendo: le gustan los sitios solos\nUNIVERSO "Faro al revés"\nLUZ 40' : 'LUZ 30');
  const placa = await c.placa(), v = await abre(t, c);
  await hasta('la gemela', () => v.p.locator('#gemela').isVisible());
  await v.pide('un faro');
  await hasta('lo que cree', async () => /sitios solos/.test(await v.texto('creo')));
  assert.match(await v.texto('obras'), /^Faro al revés, linterna mágicaun faro que da sombraEsperaba un 7 y aún no sabe/);
  placa.di('G 30 40 faro');
  await hasta('el corazón', async () => /corazón sobre «faro»/.test(await v.texto('parteTexto')));
  await v.p.click('#gusta');
  await hasta('dos corazones', async () => /ha sacado un 8,3\. 2 corazones/.test(await v.texto('obras')));
  if (process.env.FOTO) await v.p.screenshot({ path: process.env.FOTO, fullPage: true });
  await v.p.click('#creo button');
  await hasta('que lo olvide', async () => /Todavía nada/.test(await v.texto('creo')));
  await v.p.click('#nogusta');
  await hasta('otra cosa', () => c.claude.pedidos.some(p => /no le gusta/.test(dicho(p))));
  assert.deepEqual(v.quejas, []);
});

test('sin placa, la página simula y pide las leyes a Claude', opciones, async t => {
  const c = await enciende(t, (q, n) => n === 1 ? { texto: 'UNIVERSO "Uno"\n' + 'PINTA agua rect 0 60 100 100\n'.repeat(30), ritmo: 40 } : { texto: 'UNIVERSO "Dos"\nPINTA oro rect 0 60 100 100\n' });
  const v = await abre(t, c, { viewport: { width: 360, height: 740 }, isMobile: true, hasTouch: true });
  await v.pide('uno');
  await hasta('que empiece a dictar', async () => await v.texto('nombre') === 'Uno');
  assert.equal(await v.texto('crear'), 'Parar');
  await v.p.fill('#dicho', 'dos');
  assert.equal(await v.texto('crear'), 'Crear');
  await v.p.press('#dicho', 'Enter');  // cambia de idea a mitad
  await hasta('que gane lo último', async () => await v.texto('nombre') === 'Dos');
  await hasta('el parte', async () => /2 leyes nuevas/.test(await v.texto('parteTexto')));
  await espera(300);
  assert.deepEqual(await v.leyes(), ['# dos', 'UNIVERSO "Dos"', 'PINTA oro rect 0 60 100 100']);
  assert.equal(await v.p.evaluate(() => document.documentElement.scrollWidth), 360);
  assert.deepEqual(v.quejas, []);
});

test('sin IA, la página dice por qué y busca algo parecido', opciones, async t => {
  const c = await enciende(t, null, { ANTHROPIC_API_KEY: 'mala' }), v = await abre(t, c);
  await hasta('el motivo', async () => /clave/i.test(await v.texto('parteTexto')));
  await v.pide('un acuario con peces');
  await hasta('algo parecido', async () => /parecido/.test(await v.texto('parteTexto')) && await v.p.locator('#nombre').textContent() !== '');
  assert.match((await v.leyes()).join('\n'), /pez/);
  assert.equal(c.claude.pedidos.length, 0);
  assert.deepEqual(v.quejas, []);
});
