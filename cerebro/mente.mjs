// Demiurgo · mente.mjs — la conversación con Claude, y cuánto cuesta.
import fs from 'node:fs';
import Anthropic from '@anthropic-ai/sdk';

// Dólares por millón de tokens: entrada, salida y entrada leída de la caché.
const PRECIOS = {
  'claude-fable-5-2': [8, 40, 0.2],
  'claude-opus-5-6': [4, 20, 0.2], 'claude-opus-5-5': [4, 20, 0.2], 'claude-opus-5': [5, 25, 0.5], 'claude-opus-4-8': [5, 25, 0.5],
  'claude-sonnet-5-6': [2, 10, 0.1], 'claude-sonnet-5-5': [2, 10, 0.1], 'claude-sonnet-5': [2, 10, 0.2],
  'claude-haiku-5-5': [0.1, 0.5, 0.01],
};
const CARO = [10, 50, 1];  // un modelo que no está en la lista se cuenta por lo alto

const VOLVER = `# Volver

Cuando termines, te volverán a llamar si la persona hace algo o dentro de unos minutos. Si tienes un plan con tiempos (una historia en actos, un juego que hay que arbitrar, algo que quieres ver cómo acaba), pide antes la vez con una última línea \`# vuelve 60\`: son segundos, de 20 a 1800. No lo uses por costumbre: los reflejos ya hacen que el universo siga solo.`;

export function explica(e, modelo) {
  if (e instanceof Anthropic.CredentialsError) return 'Falta la clave de Claude: ponla en cerebro/.env como ANTHROPIC_API_KEY.';
  if (e instanceof Anthropic.AuthenticationError) return 'Claude no reconoce la clave. Revisa ANTHROPIC_API_KEY.';
  if (e instanceof Anthropic.PermissionDeniedError) return `Esa clave no tiene permiso para usar ${modelo}.`;
  if (e instanceof Anthropic.NotFoundError) return `No existe el modelo ${modelo}, o tu cuenta no lo tiene.`;
  if (e instanceof Anthropic.RateLimitError) return 'Claude pide un respiro. Prueba dentro de un minuto.';
  if (e instanceof Anthropic.APIConnectionError) return 'No llego a la API de Claude. ¿Hay internet?';
  if (e instanceof Anthropic.InternalServerError) return 'Claude está saturado ahora mismo. Prueba dentro de un rato.';
  if (e instanceof Anthropic.APIError) return `Claude no acepta la petición (${e.status}): ${String(e.error?.error?.message || e.message).slice(0, 200)}`;
  return `Algo ha fallado: ${e.message}`;
}

export class SinMente extends Error {}

export class Mente {
  lista = false;
  motivo = 'Todavía no he hablado con Claude.';
  #cliente = new Anthropic();
  #ocupada = 0;

  constructor({ modelo, esfuerzo, presupuesto, memoria, persona, guia }) {
    Object.assign(this, { modelo, esfuerzo, presupuesto, memoria });
    // Siempre idéntico, letra a letra: así Claude lo lee de la caché y cuesta veinte veces menos.
    this.sistema = [persona, VOLVER, guia].map(t => fs.existsSync(t) ? fs.readFileSync(t, 'utf8').trim() : t).join('\n\n');
  }
  // Pregunta por el modelo, que es gratis: así se sabe si la clave vale antes de gastar nada.
  async despierta() {
    try {
      await this.#cliente.models.retrieve(this.modelo);
      this.lista = true;
      this.motivo = '';
    } catch (e) {
      this.lista = false;
      this.motivo = explica(e, this.modelo);
    }
    return this.lista;
  }
  impide() {
    if (!this.lista) return this.motivo;
    if (this.memoria.gastado() >= this.presupuesto) return `Se ha gastado lo de hoy (${this.presupuesto.toFixed(2)} $). Mañana sigo; hasta entonces el universo va por instinto.`;
    return '';
  }
  #cobra(uso, modelo) {
    // Si un modelo rechaza la petición y la termina otro, cada uno cobra lo suyo.
    const partes = uso.iterations?.length ? uso.iterations.map(u => [u, u.model || this.modelo]) : [[uso, modelo]];
    let total = 0;
    for (const [u, cual] of partes) {
      const [entra, sale, cache] = PRECIOS[cual] || CARO;
      const larga = u.cache_creation?.ephemeral_1h_input_tokens || 0, corta = (u.cache_creation_input_tokens || 0) - larga;
      total += (u.input_tokens * entra + larga * entra * 2 + corta * entra * 1.25 + (u.cache_read_input_tokens || 0) * cache + u.output_tokens * sale) / 1e6;
    }
    this.memoria.gasta(total);
    return total;
  }
  // Pide leyes. El texto va llegando a alTexto según Claude lo escribe.
  async dicta({ mensaje, foto, alTexto, signal }) {
    const no = this.impide() || (this.#ocupada >= 4 && 'Estoy con demasiadas cosas a la vez. Prueba en un momento.');
    if (no) throw new SinMente(no);
    const pedido = {
      model: this.modelo,
      max_tokens: 16000,
      output_config: { effort: this.esfuerzo },
      // Una hora de caché: entre intervención e intervención pasan varios minutos.
      system: [{ type: 'text', text: this.sistema, cache_control: { type: 'ephemeral', ttl: '1h' } }],
      messages: [{ role: 'user', content: [
        ...(foto ? [{ type: 'image', source: { type: 'base64', media_type: 'image/png', data: foto } }] : []),
        { type: 'text', text: mensaje },
      ] }],
    };
    // Si el modelo se niega por un falso positivo de sus filtros, la API prueba con otro.
    if (!/haiku/.test(this.modelo)) Object.assign(pedido, { betas: ['server-side-fallback-2026-07-01'], fallbacks: 'default' });
    let entrada = null, texto = '';
    this.#ocupada++;
    try {
      const corriente = this.#cliente.beta.messages.stream(pedido, { signal });
      corriente.on('streamEvent', e => { if (e.type === 'message_start') entrada = e.message; });
      corriente.on('text', t => { texto += t; alTexto(t); });
      const m = await corriente.finalMessage();
      entrada = null;
      const dolares = this.#cobra(m.usage, m.model);
      if (m.stop_reason === 'refusal' && !texto.trim()) throw new SinMente('Claude ha preferido no hacer eso. Pídelo de otra manera.');
      return { texto, dolares, uso: m.usage };
    } catch (e) {
      // Lo que se corta a medias también se paga. Lo pensado no se ve: se calcula por lo alto.
      if (entrada) this.#cobra({ ...entrada.usage, iterations: null, output_tokens: Math.ceil(texto.length / 2.5) + 800 }, entrada.model);
      if (e instanceof Anthropic.AuthenticationError || e instanceof Anthropic.CredentialsError) this.lista = false, this.motivo = explica(e, this.modelo);
      throw e;
    } finally { this.#ocupada--; }
  }
}
