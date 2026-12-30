// Demiurgo · cable.mjs — la placa por el USB, desde una página abierta en Chrome o Edge. Lo usan la
// página de Gemini y la de la sesión, que llevan el mismo enchufe (#tomaPlaca).
import { BAUDIOS, Placa } from '../cerebro/placa.mjs';

const $ = id => document.getElementById(id);
const espera = ms => new Promise(r => setTimeout(r, ms));
export function di(toma, t, luz) {
  $(toma + 'Dice').textContent = t;
  $(toma === 'mente' ? 'tomaMente' : 'tomaPlaca').dataset.luz = luz;
}

// ---------------------------------------------------------------- el reloj
// El navegador duerme los relojes de una pestaña escondida, y la placa se quedaría sola. Los de un
// Worker no se duermen.
const cosas = new Set;
export const cadaSegundo = f => cosas.add(f);
const tic = () => { for (const f of [...cosas]) f(); };
try {
  const w = new Worker(URL.createObjectURL(new Blob(['setInterval(() => postMessage(0), 1000)'], { type: 'text/javascript' })));
  w.onmessage = tic;
  w.onerror = () => { w.onerror = null; setInterval(tic, 1000); };
} catch { setInterval(tic, 1000); }
function reloj(ms, f) {
  let faltan = ms / 1000;
  const x = () => { if (--faltan <= 0) faltan = ms / 1000, f(); };
  cosas.add(x);
  return () => cosas.delete(x);
}

// ---------------------------------------------------------------- el enchufe de la placa
const CHIPS = [0x1a86, 0x10c4, 0x0403, 0x303a].map(usbVendorId => ({ usbVendorId }));  // los que llevan estas placas para el USB
// alLlegar(placa) cuando saluda; yaEsta(placa) dice si ya se ocupa alguien de ella.
export function cable({ alLlegar, yaEsta }) {
  let placa = null, conectando = false;
  async function enchufa(puerto) {
    await puerto.open({ baudRate: BAUDIOS, bufferSize: 16384 });
    // DTR y RTS llegan al botón BOOT y al de reinicio: quietas las dos.
    await puerto.setSignals({ dataTerminalReady: false, requestToSend: false }).catch(() => {});
    const pluma = puerto.writable.getWriter(), tinta = new TextEncoder, lee = new TextDecoder;
    let lector = null;
    const p = placa = new Placa({
      escribe: t => { pluma.write(tinta.encode(t)).catch(() => p.cierra()); },
      async suelta() {
        await espera(0);
        await lector?.cancel().catch(() => {});
        pluma.releaseLock();
        while (puerto.readable?.locked) await espera(10);
        await puerto.close().catch(() => {});
      },
    }, true, reloj);
    p.puerto = puerto;
    p.on('hola', () => {
      if (!yaEsta(p)) alLlegar(p);
      di('placa', `${p.id}, conectada por el cable.`, 'va');
    });
    p.on('adios', () => {
      if (placa !== p) return;
      placa = null;
      $('conecta').textContent = 'Conectar';
      di('placa', p.adrede ? 'Desconectada.' : 'Se ha soltado. Vuelve a enchufarla y pulsa Conectar.', p.adrede ? '' : 'mal');
    });
    const sigue = Date.now(), quita = reloj(1000, () => {
      if (!p.viva || p.id) quita();
      else if (Date.now() - sigue > 9000) di('placa', 'No contesta. Pulsa su botón RST, por detrás. Si sigue igual, comprueba que tiene el programa de Demiurgo.', 'mal');
    });
    while (p.viva && puerto.readable) {  // un ruido en el cable corta la lectura: se abre otra
      lector = puerto.readable.getReader();
      try {
        for (let q; !(q = await lector.read()).done;) p.oye(lee.decode(q.value, { stream: true }));
      } catch {} finally { lector.releaseLock(); lector = null; }
      await espera(0);
    }
    p.cierra();
  }
  async function conecta(puerto) {
    if (conectando || placa) return;
    conectando = $('conecta').disabled = true;
    try {
      puerto ??= await navigator.serial.requestPort({ filters: CHIPS });
      di('placa', 'Llamando a la placa…', 'espera');
      const va = enchufa(puerto);
      await Promise.race([va, new Promise(r => { const t = setInterval(() => { if (placa) clearInterval(t), r(); }, 20); va.catch(() => clearInterval(t)); })]);
      if (placa) $('conecta').textContent = 'Desconectar';
      va.catch(() => {});
    } catch (e) {
      if (e.name === 'NotFoundError') di('placa', 'No has elegido ninguna. Si la lista sale vacía, prueba con el micro USB y otro cable: los hay que solo cargan.', 'mal');
      else di('placa', 'El cable está ocupado. Cierra la página del instalador y cualquier otro programa que hable con la placa, y prueba otra vez.', 'mal');
    }
    conectando = $('conecta').disabled = false;
  }
  $('conecta').addEventListener('click', () => {
    if (!placa) return void conecta();
    placa.adrede = true;
    adios();
    const p = placa;
    setTimeout(() => p.cierra(), 100);  // que le dé tiempo a oírlo
  });
  const adios = () => { if (placa?.id) placa.descarta(), placa.canal.escribe('!piensa 0\n!atento 0\n!adios\n'); };
  addEventListener('pagehide', adios);

  if (!navigator.serial) {
    $('conecta').hidden = true;
    $('placaDice').textContent = 'Este navegador no puede usar el cable.';
    $('sinCable').hidden = false;
    $('sinCable').textContent = 'Abre esta página con Chrome o Edge en un ordenador para manejar la placa. Aquí puedes jugar en la pantalla de abajo.';
  } else {
    navigator.serial.addEventListener('disconnect', ev => { if (placa?.puerto === ev.target) placa.cierra(); });
    // Si el navegador aún recuerda la placa de antes, se conecta sola.
    navigator.serial.getPorts?.().then(p => { if (p.length === 1) conecta(p[0]); }).catch(() => {});
  }
}
