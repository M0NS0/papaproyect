// Demiurgo · mente-code.mjs — piensa con Claude Code, el que tengas instalado y con tu sesión.
//
// No hace falta clave de la API: va con tu plan (Pro, Max…) y comparte sus límites con el chat, así
// que mira cuánto llevas gastado y afloja solo. Cada vez es un «claude -p» que solo puede escribir:
// sin herramientas, sin ver tus archivos y desde una carpeta vacía.
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { SinMente, VOLVER, renglones } from './director.mjs';

const VENTANA = process.platform === 'win32';
export const INSTALA = VENTANA
  ? 'Abre PowerShell, pega «irm https://claude.ai/install.ps1 | iex» y, cuando acabe, escribe «claude» para entrar con tu cuenta.'
  : 'Instálalo con «curl -fsSL https://claude.ai/install.sh | bash» y escribe «claude» para entrar con tu cuenta.';
const ENTRA = 'Claude Code está, pero sin sesión. Abre una terminal, escribe «claude auth login» y entra con tu cuenta.';
// Con una clave en el entorno, Claude Code la usaría y la cobraría aparte; y lo de otra sesión sobra.
const SOBRAN = /^(ANTHROPIC_(API_KEY|AUTH_TOKEN|BASE_URL|MODEL)|CLAUDECODE|CLAUDE_CODE_(ENTRYPOINT|SSE_PORT|USE_BEDROCK|USE_VERTEX|USE_FOUNDRY))$/;
const PACIENCIA = 6 * 60_000;

// Dónde está. En Windows, npm deja un claude.cmd que no se puede arrancar tal cual: vale el .exe.
export function buscaClaude(entorno = process.env) {
  const casa = entorno.USERPROFILE || entorno.HOME || os.homedir();
  const nombres = VENTANA ? ['claude.exe', 'node_modules/@anthropic-ai/claude-code/bin/claude.exe'] : ['claude'];
  const camino = (entorno.PATH || entorno.Path || '').split(path.delimiter);
  // La aplicación de escritorio de Claude también se llama claude.exe, y abrirla no sirve de nada.
  const sitios = VENTANA ? [path.join(casa, '.local/bin'), path.join(entorno.APPDATA || path.join(casa, 'AppData/Roaming'), 'npm'), ...camino.filter(s => !/WindowsApps|AnthropicClaude/i.test(s))]
    : [...camino, path.join(casa, '.local/bin'), '/usr/local/bin', '/opt/homebrew/bin'];
  for (const s of sitios) for (const n of nombres) {
    const r = s && path.join(s, n);
    try { if (r && fs.statSync(r).isFile()) return r; } catch {}
  }
  return '';
}

export class MenteCode {
  lista = false;
  motivo = 'Todavía no he hablado con Claude Code.';
  dePlan = true;
  presupuesto = Infinity;
  usa = '';          // el modelo que contesta de verdad
  #plan = null;      // {cinco, siete, vuelve, frenado}
  #ocupada = 0;

  constructor({ modelo = '', esfuerzo, memoria, persona, cuaderno, guia, programa = '', hasta = 60 }) {
    Object.assign(this, { modelo, esfuerzo, memoria, programa, hasta });
    this.sistema = [persona, cuaderno, VOLVER, guia].filter(Boolean).map(t => fs.existsSync(t) ? fs.readFileSync(t, 'utf8').trim() : t).join('\n\n');
    // Va en un archivo: en Windows una orden no puede pasar de 32.000 letras.
    this.casa = fs.mkdtempSync(path.join(os.tmpdir(), 'demiurgo-mente-'));
    fs.mkdirSync(path.join(this.casa, 'vacio'));
    fs.writeFileSync(path.join(this.casa, 'sistema.md'), this.sistema);
    process.on('exit', () => { try { fs.rmSync(this.casa, { recursive: true, force: true }); } catch {} });
  }
  #entorno() { return Object.fromEntries(Object.entries(process.env).filter(([k]) => !SOBRAN.test(k))); }
  #arranca(cosas, opciones = {}) {
    return spawn(this.programa, cosas, { cwd: path.join(this.casa, 'vacio'), env: this.#entorno(), windowsHide: true, ...opciones });
  }

  // ¿Está instalado y con la sesión abierta? Preguntarlo no gasta nada.
  async despierta() {
    this.programa ||= buscaClaude();
    if (!this.programa) return this.#duerme(`No encuentro Claude Code. ${INSTALA}`);
    const t = await new Promise(si => {
      const p = this.#arranca(['auth', 'status'], { stdio: ['ignore', 'pipe', 'ignore'], timeout: 30_000 });
      let t = '';
      p.stdout.setEncoding('utf8').on('data', x => { t += x; });
      p.on('error', e => si(e));
      p.on('close', () => si(t));
    });
    if (t instanceof Error) {
      this.programa = '';
      return this.#duerme(`No puedo arrancar Claude Code (${t.code || t.message}). ${INSTALA}`);
    }
    let d = {};
    try { d = JSON.parse(t.slice(t.indexOf('{'))); } catch {}
    if (d.loggedIn === false) return this.#duerme(ENTRA);
    if (d.loggedIn !== true) return this.#duerme('Este Claude Code es demasiado antiguo. Escribe «claude update» en una terminal.');
    this.lista = true;
    this.motivo = '';
    return true;
  }
  #duerme(motivo) { this.lista = false; this.motivo = motivo; return false; }

  explica(e) { return e instanceof SinMente ? e.message : `Algo ha fallado con Claude Code: ${e.message}`; }
  impide() {
    if (!this.lista) return this.motivo;
    if (this.#plan?.frenado > Date.now()) return `Tu plan de Claude ha llegado a su límite. Vuelvo a las ${hora(this.#plan.frenado)}; hasta entonces el universo va por instinto.`;
    return '';
  }
  // Las ideas que nadie ha pedido no se comen el plan: es el mismo que usa la persona en el chat.
  frena() {
    const p = this.#plan;
    if (!p) return '';
    if (p.vuelveCinco > Date.now() && p.cinco >= this.hasta) return `Llevas gastado el ${p.cinco} % de tu plan en estas cinco horas: hasta las ${hora(p.vuelveCinco)} solo pienso si me hablas.`;
    if (p.vuelveSiete > Date.now() && p.siete >= Math.max(this.hasta, 85)) return `Llevas gastado el ${p.siete} % de tu plan esta semana: solo pienso si me hablas.`;
    return '';
  }
  cuenta() {
    const p = this.#plan, n = this.memoria.gastos.veces;
    return `Hoy ${n} ${n === 1 ? 'idea' : 'ideas'}` + (p ? `, tu plan al ${p.cinco} %` : '');
  }
  #apuntaPlan(i) {
    const v = i.unifiedWindows || {}, de = w => Math.round((w?.utilization || 0) * 100), ms = w => (w?.resetsAt || 0) * 1000;
    this.#plan = { cinco: de(v.five_hour), siete: de(v.seven_day), vuelveCinco: ms(v.five_hour), vuelveSiete: ms(v.seven_day),
      frenado: i.status === 'rejected' && !i.isUsingOverage ? (i.resetsAt || Date.now() / 1000 + 1800) * 1000 : 0 };
  }

  async dicta({ mensaje, foto, alTexto = () => {}, signal }) {
    const no = this.impide() || (this.#ocupada >= 2 && 'Estoy con demasiadas cosas a la vez. Prueba en un momento.');
    if (no) throw new SinMente(no);
    const contenido = [
      ...(foto ? [{ type: 'image', source: { type: 'base64', media_type: 'image/png', data: foto } }] : []),
      { type: 'text', text: mensaje },
    ];
    this.#ocupada++;
    try { return await this.#conversa(contenido, alTexto, signal); }
    finally { this.#ocupada--; }
  }
  #conversa(contenido, alTexto, signal) {
    return new Promise((si, no) => {
      const p = this.#arranca(['-p', '--input-format', 'stream-json', '--output-format', 'stream-json', '--verbose', '--include-partial-messages',
        '--system-prompt-file', path.join(this.casa, 'sistema.md'), '--tools', '', '--strict-mcp-config', '--setting-sources', '',
        '--disable-slash-commands', '--no-session-persistence', '--effort', this.esfuerzo, ...(this.modelo ? ['--model', this.modelo] : [])]);
      let texto = '', fin = null, clase = '', queja = '', acabado = false;
      const mata = () => p.kill(), tope = setTimeout(() => { queja = 'Claude tarda demasiado. Prueba otra vez.'; mata(); }, PACIENCIA);
      const acaba = (f, x) => {
        if (acabado) return;
        acabado = true;
        clearTimeout(tope);
        signal?.removeEventListener('abort', mata);
        f(x);
      };
      const r = renglones(l => {
        let d;
        try { d = JSON.parse(l); } catch { return; }
        if (d.type === 'system' && d.subtype === 'init') this.usa = d.model || this.usa;
        else if (d.type === 'rate_limit_event' && d.rate_limit_info) this.#apuntaPlan(d.rate_limit_info);
        else if (d.type === 'stream_event' && d.event?.delta?.type === 'text_delta') texto += d.event.delta.text, signal?.aborted || alTexto(d.event.delta.text);
        else if (d.type === 'assistant' && d.error) clase = d.error, queja = (d.message?.content || []).map(c => c.text || '').join(' ');
        else if (d.type === 'result') fin = d;
      });
      let ruido = '';
      p.stdout.setEncoding('utf8').on('data', t => r.mete(t));
      p.stderr.setEncoding('utf8').on('data', t => { ruido = (ruido + t).slice(-600); });
      p.stdin.on('error', () => {});
      p.on('error', e => { this.#duerme(`No puedo arrancar Claude Code (${e.code || e.message}).`); acaba(no, new SinMente(this.motivo)); });
      p.on('close', () => {
        r.fin();
        if (signal?.aborted) return acaba(no, signal.reason || new Error('parado'));
        if (fin && !fin.is_error && !clase) {
          if (!texto && fin.result) texto = fin.result, alTexto(texto);
          this.memoria.gasta(0);
          return acaba(si, { texto, dolares: 0, equivale: fin.total_cost_usd || 0, uso: fin.usage });
        }
        const t = `${queja || fin?.result || ruido || 'se ha cerrado sin decir nada'}`.replace(/\s+/g, ' ').trim();
        if (clase === 'authentication_failed' || /not logged in|\/login|authenticat|oauth/i.test(t)) this.#duerme(ENTRA), acaba(no, new SinMente(ENTRA));
        else if (clase === 'rate_limit' || /usage limit|limit reached|hit your .*limit/i.test(t)) {
          this.#plan = { cinco: 100, siete: 0, ...this.#plan, frenado: Math.max(this.#plan?.frenado || 0, this.#plan?.vuelveCinco || 0, Date.now() + 10 * 60_000) };
          acaba(no, new SinMente(this.impide()));
        } else acaba(no, new SinMente(/overloaded|529|server_error/i.test(clase + t) ? 'Claude está saturado ahora mismo. Prueba dentro de un rato.' : `Claude Code no ha podido: ${t.slice(0, 200)}`));
      });
      signal?.addEventListener('abort', mata);
      if (signal?.aborted) mata();
      p.stdin.end(JSON.stringify({ type: 'user', message: { role: 'user', content: contenido } }) + '\n');
    });
  }
}
const hora = ms => new Date(ms).toLocaleTimeString('es', { hour: '2-digit', minute: '2-digit' });
