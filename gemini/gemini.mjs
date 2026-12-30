// Demiurgo · gemini.mjs — la conversación con Gemini, directa desde el navegador.
//
// Hace el mismo papel que cerebro/mente.mjs con Claude. La clave es la de quien la pega: no sale
// de aquí más que hacia Google.
import { SinMente, VOLVER } from '../cerebro/director.mjs';

const API = 'https://generativelanguage.googleapis.com/v1beta';
const PREFERIDO = 'gemini-3.8-flash';
const OTRA_COSA = /image|tts|live|audio|embed|robot|computer|vision|exp\b/;  // modelos que no escriben, o que no toca usar
const PACIENCIA = 90_000;  // sin una letra nueva en este tiempo, se deja estar
const espera = (ms, signal) => new Promise((si, no) => {
  const t = setTimeout(si, ms);
  signal?.addEventListener('abort', () => { clearTimeout(t); no(signal.reason); }, { once: true });
});

class Falla extends Error {
  constructor(estado, error = {}) {
    super(String(error.message || `respuesta ${estado}`));
    this.estado = estado;
    this.codigo = error.status || '';
    this.detalles = JSON.stringify(error.details || []);
    const s = /"retryDelay":"([\d.]+)s"/.exec(this.detalles);
    this.pausa = s ? +s[1] * 1000 : 0;
  }
  get mala() { return this.estado === 401 || /API_KEY_(INVALID|EXPIRED)|API key (not valid|expired)/.test(this.detalles + this.message); }
}
async function falla(r) {
  let e;
  try { e = await r.json(); } catch {}
  return new Falla(r.status, (Array.isArray(e) ? e[0] : e)?.error);
}

// De todos los que ofrece Google, los Flash: son los que tienen parte gratis y contestan rápido.
export function elige(modelos) {
  const version = id => parseFloat(/^gemini-(\d+(?:\.\d+)?)/.exec(id)?.[1]) || 0;
  const orden = m => version(m.id) * 10 - (/lite/.test(m.id) ? 3 : 0) - (/preview/.test(m.id) ? 2 : 0) + (m.id === PREFERIDO ? 1000 : 0);
  return modelos
    .filter(m => m.supportedGenerationMethods?.includes('generateContent'))
    .map(m => ({ id: m.name.replace(/^models\//, ''), nombre: m.displayName || m.name.replace(/^models\//, '') }))
    .filter(m => /flash/.test(m.id) && !OTRA_COSA.test(m.id) && version(m.id) >= 2.5 && !/-\d{3}$/.test(m.id))
    .sort((a, b) => orden(b) - orden(a) || a.id.localeCompare(b.id));
}

export class Gemini {
  lista = false; motivo = 'Falta la clave de Gemini: pégala arriba, en Cerebro.';
  modelos = []; modelo = ''; piensa = 'LOW';
  #clave = ''; #muda = 0; #porque = ''; #sinPensar = new Set();

  constructor({ persona, guia, api = API, alUsar = () => {} }) {
    this.sistema = [persona.trim(), VOLVER, guia.trim()].join('\n\n');
    this.api = api;
    this.alUsar = alUsar;
  }
  #llama(ruta, como = {}) {
    return fetch(`${this.api}/${ruta}`, { ...como, referrerPolicy: 'no-referrer', headers: { 'x-goog-api-key': this.#clave, ...(como.body && { 'content-type': 'application/json' }) } });
  }
  olvida(motivo = 'Falta la clave de Gemini: pégala arriba, en Cerebro.') {
    this.#clave = '';
    this.lista = false;
    this.motivo = motivo;
  }
  // Pide la lista de modelos, que no gasta nada: así se sabe si la clave vale.
  async despierta(clave, modelo) {
    this.#clave = clave.trim();
    this.#muda = 0;
    try {
      if (!/^[\x21-\x7e]{10,}$/.test(this.#clave)) throw new SinMente('Eso no parece una clave de Gemini: es una sola palabra larga, sin espacios.');
      const r = await this.#llama('models?pageSize=1000');
      if (!r.ok) throw await falla(r);
      this.modelos = elige((await r.json()).models || []);
      if (!this.modelos.length) throw new SinMente('Con esa clave Google no me deja usar ningún modelo Flash.');
      this.usa(modelo);
      this.lista = true;
      this.motivo = '';
    } catch (e) {
      this.lista = false;
      this.motivo = this.explica(e);
      this.clave = e instanceof Falla && e.mala || e instanceof SinMente ? 'mala' : '';  // si es la red, la clave puede valer
      return false;
    }
    this.clave = 'buena';
    return true;
  }
  usa(modelo) {
    this.modelo = (this.modelos.find(m => m.id === modelo) || this.modelos[0]).id;
    this.#muda = 0;
  }
  get nombre() { return this.modelos.find(m => m.id === this.modelo)?.nombre || this.modelo; }
  impide() {
    if (!this.lista) return this.motivo;
    return Date.now() < this.#muda ? this.#porque : '';
  }
  explica(e) {
    if (e instanceof SinMente) return e.message;
    if (e instanceof Falla) {
      const t = e.message + e.detalles;
      if (e.mala) return 'Google no reconoce la clave. Si la acabas de crear, espera un minuto y prueba otra vez.';
      if (e.estado === 429) {
        if (/limit: 0\b/.test(t)) return `${this.nombre} no entra en lo gratis de tu clave. Elige otro modelo arriba, en Cerebro.`;
        if (/PerDay/i.test(t)) return `Se ha acabado lo gratis de hoy con ${this.nombre}. Elige otro modelo arriba, en Cerebro, o espera a mañana.`;
        return `Google pide un respiro: van demasiadas peticiones seguidas. Prueba en ${Math.max(Math.ceil(e.pausa / 1000), 20)} segundos.`;
      }
      if (e.estado === 403) return `Google no deja usar ${this.nombre} con esa clave.`;
      if (e.estado === 404) return `Google ya no ofrece ${this.nombre}. Elige otro modelo arriba, en Cerebro.`;
      if (e.estado >= 500) return `${this.nombre} está saturado ahora mismo. Prueba dentro de un rato, o con otro modelo.`;
      if (e.codigo === 'FAILED_PRECONDITION') return `Google no ofrece Gemini gratis en estas condiciones: ${e.message.slice(0, 200)}`;
      return `Google no acepta la petición (${e.estado}): ${e.message.slice(0, 200)}`;
    }
    if (e?.name === 'TimeoutError') return 'Google ha dejado de contestar. Prueba otra vez.';
    if (e instanceof TypeError) return 'No llego a Google. ¿Hay internet?';
    return `Algo ha fallado: ${e.message}`;
  }

  // Pide leyes. El texto va llegando a alTexto según Gemini lo escribe.
  async dicta({ mensaje, foto, alTexto, signal }) {
    const no = this.impide();
    if (no) throw new SinMente(no);
    const prisa = new AbortController();
    let reloj;
    const sigue = () => { clearTimeout(reloj); reloj = setTimeout(() => prisa.abort(new DOMException('', 'TimeoutError')), PACIENCIA); };
    const corte = signal ? AbortSignal.any([signal, prisa.signal]) : prisa.signal;
    try {
      sigue();
      const r = await this.#pregunta(mensaje, foto, corte);
      let texto = '', final = '', resto = '';
      for (const lector = r.body.pipeThrough(new TextDecoderStream()).getReader();;) {
        const { value, done } = await lector.read();
        sigue();
        const l = (resto + (done ? '\n' : value)).split(/\r?\n/);
        resto = l.pop();
        for (const x of l) {
          if (!x.startsWith('data:')) continue;
          const d = JSON.parse(x.slice(5));
          if (d.error) throw new Falla(d.error.code, d.error);
          const c = d.candidates?.[0], t = (c?.content?.parts || []).filter(p => !p.thought).map(p => p.text || '').join('');
          final = d.promptFeedback?.blockReason || c?.finishReason || final;
          if (t) texto += t, alTexto(t);
        }
        if (done) break;
      }
      if (!texto.trim()) {
        if (final === 'MAX_TOKENS') throw new SinMente('Se ha quedado pensando y no le ha dado tiempo a escribir. Prueba otra vez, o pide algo más pequeño.');
        if (final && final !== 'STOP') throw new SinMente('Gemini ha preferido no hacer eso. Pídelo de otra manera.');
      }
      return { texto };
    } catch (e) {
      if (e instanceof Falla) {
        if (e.mala) this.lista = false, this.motivo = this.explica(e);
        // Que no insista por su cuenta mientras no vaya a servir de nada.
        if (e.estado === 429) this.#porque = this.explica(e), this.#muda = Date.now() + Math.min(Math.max(e.pausa, 20_000), 60_000);
      }
      throw e;
    } finally { clearTimeout(reloj); }
  }
  async #pregunta(mensaje, foto, signal) {
    for (let k = 0; ;) {
      const { modelo } = this, piensa = !/^gemini-2/.test(modelo) && !this.#sinPensar.has(modelo);
      this.alUsar();
      const r = await this.#llama(`models/${modelo}:streamGenerateContent?alt=sse`, { method: 'POST', signal, body: JSON.stringify({
        systemInstruction: { parts: [{ text: this.sistema }] },
        contents: [{ role: 'user', parts: [...(foto ? [{ inlineData: { mimeType: 'image/png', data: foto } }] : []), { text: mensaje }] }],
        generationConfig: { maxOutputTokens: 16000, ...(piensa && { thinkingConfig: { thinkingLevel: this.piensa } }) },
      }) });
      if (r.ok) return r;
      const e = await falla(r);
      if (piensa && r.status === 400 && /thinking/i.test(e.message)) this.#sinPensar.add(modelo);  // este no se deja graduar
      else if (r.status < 500 || ++k > 2) throw e;
      else await espera(k * 1500, signal);  // saturado: suele ser cosa de un momento
    }
  }
}
