// El banco de pruebas: un Claude de mentira (habla el mismo protocolo que la API), una placa de
// mentira (habla el mismo que el firmware) y el cerebro de verdad, en su propio proceso.
import assert from 'node:assert/strict';
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import net from 'node:net';
import os from 'node:os';
import path from 'node:path';

export const espera = ms => new Promise(r => setTimeout(r, ms));
export async function hasta(que, f, plazo = 12_000) {
  for (const fin = Date.now() + plazo; Date.now() < fin; await espera(20)) {
    const x = await f();
    if (x) return x;
  }
  assert.fail(`no ha pasado: ${que}`);
}
// Fuera del rango que el sistema reparte a las conexiones de salida, para que nadie se lo quede.
export const puertoLibre = () => new Promise(r => {
  const p = 10_000 + Math.floor(Math.random() * 20_000), s = net.createServer();
  s.on('error', () => r(puertoLibre())).listen(p, '127.0.0.1', () => s.close(() => r(p)));
});

// ---- Claude, de mentira. guion(petición, n) dice qué contesta: texto, o {estado}, o {rechazo}.
export async function claudeFalso(guion) {
  const pedidos = [];
  const s = http.createServer(async (q, r) => {
    const clave = q.headers['x-api-key'] || q.headers.authorization?.replace('Bearer ', '');
    if (q.method === 'GET') {
      if (clave === 'mala') return r.writeHead(401, { 'content-type': 'application/json' }).end('{"type":"error","error":{"type":"authentication_error","message":"invalid x-api-key"}}');
      return r.writeHead(200, { 'content-type': 'application/json' }).end(JSON.stringify({ type: 'model', id: q.url.split('/').pop(), display_name: 'X', created_at: '2026-12-01T00:00:00Z' }));
    }
    let b = '';
    for await (const t of q) b += t;
    const p = JSON.parse(b);
    p.betas = q.headers['anthropic-beta'];
    pedidos.push(p);
    const x = await guion(p, pedidos.length), que = typeof x === 'string' ? { texto: x } : x;
    if (que.estado) return r.writeHead(que.estado, { 'content-type': 'application/json', 'retry-after-ms': '1' }).end('{"type":"error","error":{"type":"api_error","message":"no"}}');
    r.writeHead(200, { 'content-type': 'text/event-stream' });
    const di = (type, d) => r.write(`event: ${type}\ndata: ${JSON.stringify({ type, ...d })}\n\n`);
    const usage = { input_tokens: 1000, cache_creation_input_tokens: 0, cache_read_input_tokens: 6000, output_tokens: 1 };
    di('message_start', { message: { id: 'msg_1', type: 'message', role: 'assistant', model: p.model, content: [], stop_reason: null, stop_sequence: null, usage } });
    di('content_block_start', { index: 0, content_block: { type: 'thinking', thinking: '', signature: '' } });
    di('content_block_delta', { index: 0, delta: { type: 'signature_delta', signature: 'x' } });
    di('content_block_stop', { index: 0 });
    if (que.texto) {
      di('content_block_start', { index: 1, content_block: { type: 'text', text: '' } });
      for (const t of que.texto.match(/[^]{1,9}/g)) {  // a trozos que no respetan las líneas
        if (r.destroyed) return;
        di('content_block_delta', { index: 1, delta: { type: 'text_delta', text: t } });
        await espera(que.ritmo ?? 1);
      }
      di('content_block_stop', { index: 1 });
    }
    p.fin = Date.now();
    di('message_delta', { delta: { stop_reason: que.rechazo ? 'refusal' : 'end_turn', stop_sequence: null }, usage: { ...usage, output_tokens: que.tokens ?? 500 } });
    di('message_stop', {});
    r.end();
  });
  await new Promise(r => s.listen(0, '127.0.0.1', r));
  return { pedidos, url: `http://127.0.0.1:${s.address().port}`, cierra: () => { s.close(); s.closeAllConnections(); } };
}
export const dicho = p => p.messages[0].content.find(c => c.type === 'text').text;

// ---- la placa, de mentira. Recuerda todo lo que oye y contesta como el firmware.
export class PlacaFalsa {
  oido = []; cuando = {}; leyes = ''; nombre = 'Isla'; id = 'demiurgo-0001';
  constructor(canal) {
    this.c = canal;
    let resto = '';
    canal.setEncoding('utf8');
    canal.on('error', () => {});
    canal.on('data', t => {
      const l = (resto + t).split('\n');
      resto = l.pop();
      for (const x of l) if (x) this.oye(x);
    });
  }
  di(...l) { this.c.write(l.map(x => x + '\n').join('')); }
  hola() { this.di(`H id=${this.id} w=320 h=240 v=1 redonda=0 tactil=1`, `U ${this.nombre}`); }
  signos() { this.di(`S t=9 calor=20 cambio=12 quieto=0 vivos=3 sala=100 m=agua:41,arena:0.31 s=pez:3 u=${this.nombre}`); }
  oye(l) {
    this.oido.push(l);
    this.cuando[l] ??= Date.now();
    if (l === '!hola') this.hola();
    if (l === '!leyes') this.di(...this.leyes.split('\n').filter(Boolean).map(x => 'L ' + x), 'L');
    if (l.startsWith('!eco ')) this.di('O ' + l.slice(5));
    const u = /^UNIVERSO "(.*)"/.exec(l);
    if (u) this.nombre = u[1], this.leyes = '', this.di('U ' + u[1]);
    if (l === '!foto') {
      this.di('F 160 120');
      for (let y = 0; y < 120; y++) this.di(`f ${y} ${Buffer.alloc(320, y).toString('base64').replace(/=+$/, '')}`);
      this.di('F fin');
    }
    if (/^VUELA/.test(l)) this.di("E no conozco la orden 'vuela'");
  }
  dictado() { return this.oido.filter(l => l[0] !== '!'); }
}

// ---- el cerebro, de verdad
export async function enciende(t, guion, entorno = {}, ...como) {
  const claude = await claudeFalso(guion ?? (() => '# sigue'));
  const [web, tcp, udp] = [await puertoLibre(), await puertoLibre(), await puertoLibre()];
  const casa = fs.mkdtempSync(path.join(os.tmpdir(), 'demiurgo-'));
  const env = { PATH: process.env.PATH, HOME: casa, MEMORIA: path.join(casa, 'memoria'), ANTHROPIC_BASE_URL: claude.url, ANTHROPIC_API_KEY: 'de-mentira', PUERTO: web, PUERTO_PLACAS: tcp, PUERTO_VOZ: udp, SOLO_AQUI: '1', CADA_MINUTOS: '0', MODELO: 'claude-opus-5-6', SERIE: '', ESFUERZO: 'medium', PRESUPUESTO_DIA: '1', MENTE: 'api', ...entorno };
  for (const k in env) if (env[k] === null) delete env[k];
  const p = spawn(process.execPath, [path.join(import.meta.dirname, '../cerebro.mjs'), ...como], { env, stdio: ['ignore', 'pipe', 'pipe'] });
  let dice = '';
  for (const s of [p.stdout, p.stderr]) s.setEncoding('utf8').on('data', x => { dice += x; });
  const cosas = [];
  t.after(async () => {
    cosas.forEach(f => f());
    p.kill();
    await new Promise(r => (p.exitCode ?? p.signalCode) === null ? p.on('exit', r) : r());
    claude.cierra();
    fs.rmSync(casa, { recursive: true, force: true });
  });
  const url = `http://127.0.0.1:${web}`;
  await hasta('que el cerebro arranque', () => /Placas {2}/.test(dice)).catch(e => { throw new Error(`${e.message}\n${dice}`); });
  return {
    claude, url, web, tcp, udp, casa, proceso: p, dice: () => dice,
    pon: (ruta, d, cabeceras = {}) => fetch(url + ruta, { method: 'POST', headers: { 'content-type': 'application/json', ...cabeceras }, body: JSON.stringify(d) }),
    async placa(id) {
      const f = new PlacaFalsa(net.connect(tcp, '127.0.0.1'));
      if (id) f.id = id;
      cosas.push(() => f.c.destroy());
      f.hola();
      await hasta('que salude a la placa', () => f.oido.some(l => l === '!leyes'));
      return f;
    },
    async mira() {  // una página conectada
      const corte = new AbortController(), ve = [];
      cosas.push(() => corte.abort());
      const r = await fetch(url + '/api/vivo', { signal: corte.signal });
      (async () => {
        let resto = '';
        for await (const t of r.body.pipeThrough(new TextDecoderStream())) {
          const l = (resto + t).split('\n\n');
          resto = l.pop();
          for (const x of l) { const d = /^data: (.*)$/m.exec(x); if (d) ve.push(JSON.parse(d[1])); }
        }
      })().catch(() => {});
      await hasta('el saludo de la página', () => ve.length);
      return ve;
    },
  };
}
