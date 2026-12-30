// Pruebas del cerebro: el programa de verdad entre un Claude y una placa de mentira.
//   npm test
import assert from 'node:assert/strict';
import dgram from 'node:dgram';
import fs from 'node:fs';
import http from 'node:http';
import net from 'node:net';
import { describe, test } from 'node:test';
import { inflateSync } from 'node:zlib';
import { renglones } from '../director.mjs';
import { esDeCasa } from '../placas.mjs';
import { pngDe565 } from '../png.mjs';
import { PlacaFalsa, dicho, enciende, espera, hasta } from './banco.mjs';

const FARO = 'UNIVERSO "Faro"\nCIELO #000010 #001030\n# un comentario\n```\nPINTA agua rect 0 70 100 100\nPREGUNTA "¿Lo encendemos?" "Sí" "No"';

describe('cerebro', { concurrency: 8 }, () => {
  test('las piezas sueltas', async () => {
    const png = Buffer.from(await pngDe565(Buffer.from([0xf8, 0, 0x07, 0xe0, 0, 0x1f, 0xff, 0xff]), 2, 2, 3));
    assert.equal(png.readUInt32BE(16), 6);
    const idat = png.indexOf('IDAT'), px = inflateSync(png.subarray(idat + 4, idat + 4 + png.readUInt32BE(idat - 4)));
    assert.equal(px.length, 6 * 19);
    assert.deepEqual([...px.subarray(1, 4), ...px.subarray(10, 13)], [255, 0, 0, 0, 255, 0]);
    assert.deepEqual([...px.subarray(3 * 19 + 1, 3 * 19 + 4), ...px.subarray(5 * 19 + 16, 5 * 19 + 19)], [0, 0, 255, 255, 255, 255]);
    const l = [], r = renglones(x => l.push(x));
    for (const t of ['UNI', 'VERSO\nLU', 'Z 3\n', '\nC']) r.mete(t);
    r.fin();
    assert.deepEqual(l, ['UNIVERSO', 'LUZ 3', '', 'C']);
    for (const ip of ['127.0.0.1', '192.168.1.4', '10.0.0.9', '::ffff:172.20.1.1', '::1', 'fe80::1', '100.100.1.1']) assert.ok(esDeCasa(ip), ip);
    for (const ip of ['8.8.8.8', '172.32.0.1', '100.128.0.1', '::ffff:1.1.1.1', '', undefined]) assert.ok(!esDeCasa(ip), String(ip));
  });

  test('la placa encuentra al cerebro a gritos y se presentan', async t => {
    const c = await enciende(t), s = dgram.createSocket('udp4');
    t.after(() => s.close());
    const dicen = new Promise(r => s.once('message', m => r(m.toString())));
    s.send('DEMIURGO?', c.udp, '127.0.0.1');
    assert.equal(await dicen, `DEMIURGO ${c.tcp}`);
    const p = await c.placa(), ve = await c.mira();
    assert.ok(p.oido.includes('!atento 1'));
    assert.ok(p.oido.some(l => /^!hora \d+:\d+:\d+$/.test(l)));
    assert.equal(ve[0].placas[0].id, 'demiurgo-0001');
    p.signos();
    const s1 = await hasta('los signos en la página', () => ve.find(m => m.que === 'signos'));
    assert.deepEqual(s1.signos.materias, [['agua', 41], ['arena', 0.31]]);
    p.c.destroy();
    await hasta('la despedida', () => ve.find(m => m.que === 'adios'));
  });

  test('de la página a Claude y de Claude a la placa, línea a línea', async t => {
    const c = await enciende(t, () => ({ texto: FARO, ritmo: 6 })), p = await c.placa(), ve = await c.mira();
    p.signos();
    await hasta('signos', () => ve.some(m => m.que === 'signos'));
    assert.equal((await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'un faro en la tormenta' })).status, 200);
    await hasta('el final', () => p.oido.includes('!piensa 0'));
    assert.ok(p.cuando['!piensa 1'] <= p.cuando['UNIVERSO "Faro"']);
    assert.ok(p.cuando['CIELO #000010 #001030'] < c.claude.pedidos[0].fin, 'las leyes llegan mientras Claude sigue escribiendo');
    assert.deepEqual(p.dictado(), ['UNIVERSO "Faro"', 'CIELO #000010 #001030', 'PINTA agua rect 0 70 100 100', 'PREGUNTA "¿Lo encendemos?" "Sí" "No"']);
    assert.deepEqual(ve.filter(m => m.que === 'ley').map(m => m.t), ['# un faro en la tormenta', ...p.dictado()]);

    const [q] = c.claude.pedidos;
    assert.equal(q.model, 'claude-opus-5-6');
    assert.deepEqual(q.output_config, { effort: 'medium' });
    assert.equal(q.fallbacks, 'default');
    assert.match(q.betas, /server-side-fallback-2026-07-01/);
    assert.deepEqual(q.system[0].cache_control, { type: 'ephemeral', ttl: '1h' });
    assert.match(q.system[0].text, /^Eres el Demiurgo[^]*# vuelve 60[^]*# Génesis: el lenguaje/);
    for (const no of ['temperature', 'thinking', 'tool_choice']) assert.ok(!(no in q), no);
    assert.equal(q.messages.length, 1);
    const foto = q.messages[0].content[0];
    assert.equal(Buffer.from(foto.source.data, 'base64').readUInt32BE(16), 480);
    for (const x of ['PANTALLA 320x240, se toca', 'UNIVERSO "Isla", 9 segundos', 'agua 41%, arena 0.31%', 'pez 3', 'LA PERSONA PIDE\nun faro en la tormenta']) assert.ok(dicho(q).includes(x), x);
    await hasta('el gasto en la página', () => ve.some(m => m.que === 'mente' && m.gastado > 0));
    // 1000 de entrada a 4 $, 6000 de caché a 0,2 $ y 500 de salida a 20 $ el millón
    assert.ok(Math.abs(ve.findLast(m => m.que === 'mente').gastado - 0.0152) < 1e-9);
  });

  test('contesta con el dedo y la IA sigue; las preguntas también se contestan desde la página', async t => {
    const c = await enciende(t, (q, n) => n === 1 ? 'LUZ 90' : 'LUZ 20'), p = await c.placa();
    p.di('T 40 60', 'R Sí|¿Lo encendemos?');
    await hasta('la primera respuesta', () => p.dictado().includes('LUZ 90'));
    assert.ok(dicho(c.claude.pedidos[0]).includes('A «¿Lo encendemos?» ha respondido «Sí».'));
    assert.ok(dicho(c.claude.pedidos[0]).includes('Ha tocado la pantalla una vez, la última en 40 60.'));
    await hasta('que acabe', () => p.oido.includes('!piensa 0'));
    await c.pon('/api/placa', { id: p.id, haz: 'responde', texto: 'No', pregunta: '¿Otra vez?' });
    await hasta('la segunda', () => p.dictado().includes('LUZ 20'));
    assert.ok(p.dictado().includes('CALLA'));
    const m = dicho(c.claude.pedidos[1]);
    assert.ok(m.includes('«No»') && !m.includes('«Sí»'), 'lo ya contado no se repite');
  });

  test('los errores se corrigen una vez, no en bucle', async t => {
    const c = await enciende(t, () => 'VUELA alto\nLUZ 50'), p = await c.placa();
    c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'algo' });
    await hasta('la corrección', () => c.claude.pedidos.length === 2);
    assert.ok(dicho(c.claude.pedidos[1]).includes("ERRORES\nno conozco la orden 'vuela'"));
    await espera(5500);
    assert.equal(c.claude.pedidos.length, 2);
  });

  test('una petición nueva interrumpe a la anterior', async t => {
    const c = await enciende(t, (q, n) => n === 1 ? { texto: 'LUZ 1\n'.repeat(400), ritmo: 10 } : 'LUZ 77'), p = await c.placa();
    c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'uno' });
    await hasta('que empiece', () => p.dictado().length > 3);
    c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'dos' });
    await hasta('la segunda', () => p.dictado().includes('LUZ 77'));
    await espera(300);
    const k = p.oido.indexOf('!olvida');
    assert.ok(k > 0 && !p.oido.slice(k).includes('LUZ 1'), 'nada de lo viejo después de !olvida');
    assert.ok(dicho(c.claude.pedidos[1]).includes('# uno'));
  });

  test('si la placa cambia de universo sola, se aprenden sus leyes', async t => {
    const c = await enciende(t), p = await c.placa(), ve = await c.mira();
    p.nombre = 'Reloj';
    p.leyes = 'UNIVERSO "Reloj"\nLUZ 80';
    p.di('C reloj', 'U Reloj');
    const m = await hasta('las leyes', () => ve.find(x => x.que === 'leyes' && x.leyes.length === 2));
    assert.deepEqual(m.leyes.map(l => l.t), ['UNIVERSO "Reloj"', 'LUZ 80']);
  });

  test('Claude sabe quién vive en la pantalla y cómo está', async t => {
    const c = await enciende(t, () => FARO), p = await c.placa(), ve = await c.mira();
    p.di('V nombre=Lumi animo=62 confianza=31 hace=levanta');
    p.signos();
    await hasta('signos', () => ve.some(m => m.que === 'signos'));
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: '¿cómo está?' });
    await hasta('la petición', () => c.claude.pedidos.length === 1);
    assert.match(dicho(c.claude.pedidos[0]), /QUIEN VIVE AHÍ nombre=Lumi animo=62/);
  });

  test('por el cable no se atropella', async t => {
    const casa = net.createServer();
    await new Promise(r => casa.listen(0, '127.0.0.1', r));
    t.after(() => casa.close());
    const llega = new Promise(r => casa.once('connection', r));
    const c = await enciende(t, null, {}, 'cable', `tcp://127.0.0.1:${casa.address().port}`);  // npm run cable
    const p = new PlacaFalsa(await llega);
    let sinEco = 0, maximo = 0;
    const oye = p.oye.bind(p);
    p.c.on('data', x => { sinEco += Buffer.byteLength(x); maximo = Math.max(maximo, sinEco); });
    p.oye = l => { if (l.startsWith('!eco ')) setTimeout(() => { sinEco = 0; oye(l); }, 30); else oye(l); };
    p.c.write('ets Jul 29 2019 12:21:46\r\nrst:0x1 (POWERON_RESET)\r\n');
    await hasta('el saludo', () => p.oido.includes('!hola') && p.oido.includes('!leyes'));
    const leyes = Array.from({ length: 80 }, (_, k) => `PINTA arena circulo ${k} 50 3`);
    await c.pon('/api/placa', { id: p.id, haz: 'dicta', texto: ['UNIVERSO "Largo"', ...leyes].join('\n') });
    await hasta('que llegue todo', () => p.dictado().length === 81);
    assert.deepEqual(p.dictado().slice(1), leyes);
    assert.ok(maximo < 1000, `han volado ${maximo} bytes sin confirmar`);

    // Mientras graba no oye: detrás de !fin no va nada hasta que contesta. Y si el eco se pierde, se repite.
    const ecos = [], vive = setInterval(() => p.signos(), 1000);
    t.after(() => clearInterval(vive));
    p.oye = l => { p.oido.push(l); if (l.startsWith('!eco ')) ecos.push(l); if (l === '!fin') p.di('I guardado'); };
    assert.equal((await c.pon('/api/placa', { id: p.id, haz: 'guarda', nombre: 'Mío', texto: 'UNIVERSO "Mío"' })).status, 200);
    await c.pon('/api/placa', { id: p.id, haz: 'dicta', texto: 'LUZ 7' });
    await hasta('que repita el eco', () => ecos.length === 2, 20_000);
    assert.equal(ecos[0], ecos[1]);
    assert.deepEqual(p.oido.slice(p.oido.indexOf('!guarda mio')).filter(l => !l.startsWith('!eco ')), ['!guarda mio', 'UNIVERSO "Mío"', '!fin']);
    p.di('O ' + ecos[1].slice(5));
    await hasta('lo que esperaba', () => p.oido.includes('LUZ 7'));
  });

  test('guardar en la placa', async t => {
    const c = await enciende(t), p = await c.placa(), oye = p.oye.bind(p);
    p.oye = l => { oye(l); if (l === '!fin') p.di('I guardado'); };
    const r = await c.pon('/api/placa', { id: p.id, haz: 'guarda', nombre: 'Mío, nº 1', texto: 'UNIVERSO "Mío"\n!reinicia\nLUZ 3' });
    assert.equal(r.status, 200);
    const k = p.oido.indexOf('!guarda mio-no-1') + 1 || p.oido.indexOf('!guarda mio-n-1') + 1;
    assert.ok(k > 0, p.oido.join('\n'));
    assert.deepEqual(p.oido.slice(k, k + 3), ['UNIVERSO "Mío"', 'LUZ 3', '!fin']);
  });

  test('a solas interviene cada vez menos, y vuelve si se cita', async t => {
    const c = await enciende(t, (q, n) => n === 1 ? 'LUZ 40\n# vuelve 20' : '# sigue', { CADA_MINUTOS: '0.01' }), p = await c.placa();
    const antes = Date.now();
    await hasta('la primera intervención', () => c.claude.pedidos.length === 1);
    assert.match(dicho(c.claude.pedidos[0]), /Nadie ha pedido nada\.|Acabas de llegar/);
    await hasta('que se vaya frenando', () => c.claude.pedidos.length === 4, 20_000);
    const van = Date.now() - antes;
    assert.ok(van > 3500, `cuatro intervenciones en ${van} ms`);
    assert.ok(!p.dictado().some(l => l.includes('vuelve')));
  });

  test('cuando se acaba el presupuesto, la placa sigue por instinto', async t => {
    const c = await enciende(t, () => 'LUZ 5', { PRESUPUESTO_DIA: '0.02' }), p = await c.placa(), ve = await c.mira();
    for (const [k, x] of ['uno', 'dos'].entries()) {
      await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: x });
      await hasta(x, () => p.oido.filter(l => l === '!piensa 0').length === k + 1);
    }
    await hasta('el aviso a la placa', () => p.oido.includes('!atento 0'));
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'tres' });
    await hasta('el aviso a la persona', () => ve.some(m => m.que === 'parte' && /Se ha gastado lo de hoy/.test(m.t)));
    const r = await c.pon('/api/dicta', { mensaje: 'x' });
    assert.equal(r.status, 503);
    assert.match(await r.text(), /gastado/);
    assert.equal(c.claude.pedidos.length, 2);
    const g = JSON.parse(await hasta('el archivo', () => fs.existsSync(c.casa + '/memoria/memoria.json') && fs.readFileSync(c.casa + '/memoria/memoria.json', 'utf8')));
    assert.ok(g.gastos.dolares > 0.03);
    assert.deepEqual(g.peticiones, ['uno', 'dos']);
  });

  test('el simulador de la página pide leyes en directo', async t => {
    const c = await enciende(t, () => ({ texto: FARO, ritmo: 5 }));
    assert.deepEqual(await (await fetch(c.url + '/api/estado')).json(), { listo: true, motivo: '', modelo: 'claude-opus-5-6' });
    const r = await c.pon('/api/dicta', { mensaje: 'PANTALLA…', imagen: 'iVBORw0KGgoAAAA' });
    let trozos = 0, t2 = '';
    for await (const x of r.body.pipeThrough(new TextDecoderStream())) trozos++, t2 += x;
    assert.equal(t2, FARO);
    assert.ok(trozos > 3, 'llega a trozos');
    assert.equal(c.claude.pedidos[0].messages[0].content[0].type, 'image');
    for (const [ruta, tipo] of [['/', 'text/html'], ['/datos.js', 'text/javascript']]) assert.ok((await fetch(c.url + ruta)).headers.get('content-type').startsWith(tipo));
    for (const ruta of ['/construir.sh', '/..%2fcerebro/.env', '/%2e%2e/cerebro/cerebro.mjs']) assert.equal((await fetch(c.url + ruta)).status, 404, ruta);
  });

  test('otra web abierta en el navegador no puede gastar tu dinero', async t => {
    const c = await enciende(t), p = await c.placa();
    const d = { mensaje: 'x' };
    assert.equal((await c.pon('/api/dicta', d, { origin: 'https://mala.example' })).status, 403);
    assert.equal((await c.pon('/api/dicta', d, { 'sec-fetch-site': 'cross-site' })).status, 403);
    assert.equal((await c.pon('/api/dicta', d, { 'content-type': 'text/plain' })).status, 403);
    const conHost = host => new Promise(r => http.get({ port: c.web, host: '127.0.0.1', path: '/api/estado', headers: { host } }, x => { x.resume(); r(x.statusCode); }));
    assert.equal(await conHost('mala.example:' + c.web), 403);
    assert.equal(await conHost('8.8.8.8'), 403);
    for (const h of ['localhost:7777', '192.168.1.5:7777', 'mi-portatil.local', '[::1]:80']) assert.equal(await conHost(h), 200, h);
    assert.equal((await c.pon('/api/placa', { id: p.id, haz: 'reinicia' })).status, 400);
    assert.equal((await c.pon('/api/dicta', d, { origin: c.url })).status, 200);
    assert.equal(c.claude.pedidos.length, 1);
  });

  test('sin clave, o con una mala, todo lo demás funciona y se explica', async t => {
    const [sin, mala] = await Promise.all([enciende(t, null, { ANTHROPIC_API_KEY: null }), enciende(t, null, { ANTHROPIC_API_KEY: 'mala' })]);
    assert.match((await (await fetch(sin.url + '/api/estado')).json()).motivo, /Falta la clave/);
    assert.match((await (await fetch(mala.url + '/api/estado')).json()).motivo, /no reconoce la clave/);
    const p = await sin.placa();
    assert.ok(p.oido.includes('!atento 0'));
    await sin.pon('/api/placa', { id: p.id, haz: 'dicta', texto: 'UNIVERSO "A mano"\nLUZ 9' });
    await hasta('lo escrito a mano', () => p.dictado().includes('LUZ 9'));
  });

  test('un rechazo o una avería se cuentan en claro y no se pierde lo que hizo la persona', async t => {
    const c = await enciende(t, (q, n) => n === 1 ? { rechazo: true, tokens: 0 } : n <= 4 ? { estado: 529 } : 'LUZ 8'), p = await c.placa(), ve = await c.mira();
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'algo raro' });
    await hasta('el rechazo', () => ve.some(m => m.que === 'parte' && /ha preferido no hacer eso/.test(m.t)));
    p.di('R Sí|¿Va?');
    await hasta('la avería', () => ve.some(m => m.que === 'parte' && /saturado/.test(m.t)));
    await c.pon('/api/placa', { id: p.id, haz: 'pide', texto: 'sigue' });
    await hasta('que se recupere', () => p.dictado().includes('LUZ 8'));
    assert.ok(dicho(c.claude.pedidos.at(-1)).includes('ha respondido «Sí»'));
  });
});
