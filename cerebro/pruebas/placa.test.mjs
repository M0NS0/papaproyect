// De punta a punta con el firmware de verdad, arrancado en el emulador QEMU de Espressif: lo que
// se pide en la página llega a Claude (de mentira), y lo que él dicta se cumple en el chip.
//   pio run -d ../firmware -e emulador
//   QEMU=/ruta/a/qemu-system-xtensa npm test
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import net from 'node:net';
import os from 'node:os';
import path from 'node:path';
import { test } from 'node:test';
import { inflateSync } from 'node:zlib';
import { dicho, enciende, espera, hasta, puertoLibre } from './banco.mjs';

const { QEMU } = process.env;
const BUILD = process.env.BUILD || path.join(import.meta.dirname, '../../firmware/.pio/build/emulador');
const NUCLEO = process.env.PLATFORMIO_CORE_DIR || path.join(os.homedir(), '.platformio');

// El cerebro cree hablar con un puerto serie. Aquí en medio se arranca QEMU cada vez que llama, y
// se oye todo. El emulador tiene cuatro manías que le pasan con cualquier programa, hasta con uno
// vacío. Es más lento que la placa, y el perro guardián salta sin motivo: va desactivado. A veces
// se cae al despertar el segundo núcleo, y al reiniciarse por su cuenta se le suele parar el reloj:
// se apaga, y el cerebro vuelve a llamar solo, como cuando alguien desenchufa la placa. Y se cae si
// le llega algo por el puerto serie nada más encender: lo que llegue se guarda hasta que salude.
// Una caída después del saludo es un fallo.
// Si se le pide, la flash conserva lo que se guarde en ella de un arranque al siguiente.
async function placaEmulada(t, conserva) {
  const flash = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'placa-')), 'flash.bin'), imagen = Buffer.alloc(4 << 20, 0xff);
  for (const [donde, que] of [[0x1000, BUILD + '/bootloader.bin'], [0x8000, BUILD + '/partitions.bin'],
    [0xe000, NUCLEO + '/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin'], [0x10000, BUILD + '/firmware.bin']]) fs.readFileSync(que).copy(imagen, donde);
  const p = { oido: '', arranques: 0, caidas: 0 };
  let qemu;
  const datos = path.join(path.dirname(path.dirname(fs.realpathSync(QEMU))), 'share/qemu');
  const puente = net.createServer(async cerebro => {
    cerebro.on('error', () => {});
    qemu?.kill('SIGKILL');
    if (!conserva || !p.arranques) fs.writeFileSync(flash, imagen);  // de fábrica
    const puerto = await puertoLibre(), mio = qemu = spawn(QEMU, ['-nographic', '-machine', 'esp32', '-monitor', 'none',
      '-global', 'driver=timer.esp32.timg,property=wdt_disable,value=true', '-drive', `file=${flash},if=mtd,format=raw`,
      '-serial', `tcp:127.0.0.1:${puerto},server=on,wait=on`, ...(fs.existsSync(datos) ? ['-L', datos] : [])], { stdio: 'ignore' });
    p.arranques++;
    mio.on('exit', () => cerebro.destroy());
    let s;
    for (let k = 0; k < 100 && !s; k++) {
      s = await new Promise(r => { const x = net.connect(puerto, '127.0.0.1', () => r(x)); x.on('error', () => r(null)); });
      if (!s) await espera(100);
    }
    let arranque = '', antes = [];
    s.on('error', () => {});
    s.on('data', d => {
      p.oido += d.toString('latin1');
      cerebro.write(d);
      arranque = (arranque + d.toString('latin1')).slice(-4000);
      if (antes && /^H id=/m.test(arranque)) antes.forEach(x => s.write(x)), antes = null;
      if (/Guru Meditation|assert failed|Stack canary/.test(arranque)) antes || p.caidas++, mio.kill('SIGKILL');
      if (arranque.includes('SW_CPU_RESET')) mio.kill('SIGKILL');
    });
    cerebro.on('data', d => antes ? antes.push(d) : s.write(d));
    cerebro.on('close', () => mio.kill('SIGKILL'));
  });
  await new Promise(r => puente.listen(0, '127.0.0.1', r));
  p.ruta = `tcp://127.0.0.1:${puente.address().port}`;
  t.after(() => { puente.close(); qemu?.kill('SIGKILL'); fs.rmSync(path.dirname(flash), { recursive: true, force: true }); });
  return p;
}

const FARO = ['UNIVERSO "Faro"', 'CIELO #000010 #001030', 'LUZ 80', 'ELEMENTO roca c=#445,#667', 'PINTA roca rect 0 80 100 100', 'PINTA agua rect 0 50 100 79', 'CRIATURA pez 9', 'VUELA alto'].join('\n');
const LARGO = ['UNIVERSO "Largo"', 'LUZ 70', 'PINTA agua rect 0 40 100 100',
  ...Array.from({ length: 70 }, (_, k) => `${k === 20 ? 'PAUSA 2\n' : ''}PINTA piedra circulo ${5 + (k * 37) % 90} ${8 + (k * 11) % 24} 3 sobre=vacio`), 'CRIATURA medusa 5'].join('\n');

const COMO = { skip: QEMU ? false : 'falta QEMU', timeout: 240_000 }, PLAZO = +process.env.PLAZO || 120_000;
const cuanto = (l, n) => l.find(x => x[0] === n)?.[1] ?? 0;

// El cerebro con su Claude de mentira, y la placa pidiéndole un faro: lo que tienen en común los dos caminos.
async function pideUnFaro(t, placa, entorno) {
  const c = await enciende(t, (q, n) => n === 1 ? { texto: FARO, ritmo: 3 } : 'LUZ 60', entorno), ve = await c.mira();
  t.after(() => { if (!t.passed) console.error(`--- la placa, tras ${placa.arranques} arranques:\n${placa.oido.slice(-1500)}\n--- el cerebro:\n${c.dice().slice(-1500)}`); });
  const signos = (que, f, plazo) => hasta(que, () => { const s = ve.findLast(m => m.que === 'signos'); return s && f(s) && s; }, plazo);
  placa.alCerebro?.(c);
  await hasta('que la placa arranque y elija un universo', () => ve.some(m => m.que === 'leyes' && m.leyes.some(l => /^HABITANTE/.test(l.t))), PLAZO);
  const { id } = ve.findLast(m => m.que === 'placa').placa;
  t.diagnostic(`arranca tras ${placa.arranques} intento(s)`);
  assert.equal((await c.pon('/api/placa', { id, haz: 'pide', texto: 'un faro' })).status, 200);
  const s = await signos('que el chip cumpla lo que dicta Claude', s => s.nombre === 'Faro' && cuanto(s.signos.seres, 'pez') === 9 && cuanto(s.signos.materias, 'agua') > 20, 40_000);
  t.diagnostic(`en la placa: ${JSON.stringify(s.signos.materias)} y ${JSON.stringify(s.signos.seres)}`);
  assert.equal(c.claude.pedidos[0].messages[0].content[0].type, 'image', 'Claude no ve la pantalla');
  return { c, ve, id, signos };
}

test('una petición recorre todo el camino, hasta el chip y de vuelta', COMO, async t => {
  const placa = await placaEmulada(t), { c, ve, id, signos } = await pideUnFaro(t, placa, { SERIE: placa.ruta });

  const [q] = c.claude.pedidos, png = Buffer.from(q.messages[0].content[0].source.data, 'base64');
  const w = png.readUInt32BE(16), h = png.readUInt32BE(20), idat = png.indexOf('IDAT');
  const px = inflateSync(png.subarray(idat + 4, idat + 4 + png.readUInt32BE(idat - 4))), colores = new Set();
  for (let y = 1; y < h; y += 3) for (let x = 0; x < w; x += 3) colores.add(px.readUIntBE(y * (1 + w * 3) + 1 + x * 3, 3));
  assert.ok(colores.size > 20, `la foto tiene ${colores.size} colores`);
  t.diagnostic(`Claude ve una foto de ${w}x${h} con ${colores.size} colores`);

  await hasta('que Claude corrija su error', () => c.claude.pedidos.length === 2, 25_000);
  assert.match(dicho(c.claude.pedidos[1]), /ERRORES\n.*vuela/);

  // El dedo de quien toca en la página: uno breve se nota, y uno del que no se sabe más se levanta solo.
  const dedo = d => c.pon('/api/placa', { id, haz: 'dedo', ...d }), oro = () => cuanto(ve.findLast(m => m.que === 'signos').signos.materias, 'oro');
  await dedo({ orden: 'oro 6' });
  for (const pulsa of [1, 0]) await dedo({ x: 160, y: 60, pulsa });
  await hasta('que la placa note el toque', () => ve.some(m => m.que === 'toque' && m.x === 50 && m.y === 25), 8000);
  await dedo({ x: 80, y: 60, pulsa: 1 });
  await signos('que vierta oro', () => oro() > 0.2, 12_000);
  await espera(4500);
  const vertido = oro();
  await espera(4500);
  assert.equal(oro(), vertido, 'el dedo sigue apretando');
  t.diagnostic(`el dedo a distancia ha vertido un ${vertido} % de oro`);

  const antes = placa.oido.length;
  await c.pon('/api/placa', { id, haz: 'dicta', texto: LARGO });
  await signos('que lleguen enteras 3 KB de leyes con una pausa en medio', s => s.nombre === 'Largo' && cuanto(s.signos.seres, 'medusa') === 5, 60_000);
  assert.ok(!/^E /m.test(placa.oido.slice(antes)), placa.oido.slice(antes).match(/^E .*/m)?.[0]);

  const r = await c.pon('/api/placa', { id, haz: 'guarda', nombre: 'Faro número 1', texto: FARO });
  assert.equal(r.status, 200, await r.text());
  const van = ve.length;
  await c.pon('/api/placa', { id, haz: 'siguiente' });
  const m = await hasta('las leyes del siguiente universo', () => ve.slice(van).find(x => x.que === 'leyes' && x.leyes.length > 2), 20_000);
  t.diagnostic(`el siguiente es ${m.leyes[0].t}`);
  const foto = await fetch(`${c.url}/api/foto?id=${id}`);
  assert.equal(foto.headers.get('content-type'), 'image/png');
  assert.equal(placa.caidas, 0);
});

test('y también sin cable, por la red', COMO, async t => {
  // Alguien le dice por USB cuál es su WiFi y dónde está el cerebro, y ella hace lo demás. El
  // ordenador, visto desde dentro de QEMU, es el 10.0.2.2.
  const placa = await placaEmulada(t, true);
  placa.alCerebro = c => {
    const enchufa = () => {
      const s = net.connect(+new URL(placa.ruta).port, '127.0.0.1');
      if (!/reinicio para conectar/.test(placa.oido)) s.write(`!cerebro 10.0.2.2:${c.tcp}\n!wifi casa\n`);
      s.on('error', () => {}).on('data', () => {}).on('close', () => { if (!t.signal.aborted) placa.reloj = setTimeout(enchufa, 300); });
      placa.di = l => s.write(l + '\n');
      placa.suelta = () => { s.removeAllListeners('close'); s.destroy(); clearTimeout(placa.reloj); };
    };
    enchufa();
  };
  t.after(() => placa.suelta?.());
  const { c, ve, id, signos } = await pideUnFaro(t, placa, {});
  await hasta('que Claude corrija su error', () => c.claude.pedidos.length === 2, 25_000);

  const van = ve.length;
  await c.pon('/api/placa', { id, haz: 'dicta', texto: LARGO });
  await signos('que lleguen enteras 3 KB de leyes', s => s.nombre === 'Largo' && cuanto(s.signos.seres, 'medusa') === 5, 60_000);
  assert.deepEqual(ve.slice(van).filter(m => m.que === 'falta'), []);
  const foto = await fetch(`${c.url}/api/foto?id=${id}`);
  assert.equal(foto.headers.get('content-type'), 'image/png');

  // El cerebro se cierra de golpe: la placa se entera y sigue a su aire.
  c.proceso.kill('SIGKILL');
  await hasta('que la placa vuelva a buscarlo', async () => {
    const van = placa.oido.length;
    placa.di('!estado');
    await espera(400);
    return placa.oido.slice(van).includes('I con WiFi, buscando el cerebro; ');
  }, 15_000);
  assert.equal(placa.caidas, 0);
});
