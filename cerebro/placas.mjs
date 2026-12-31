// Demiurgo · placas.mjs — cómo llegan las placas a este ordenador: por WiFi o por un cable.
import dgram from 'node:dgram';
import net from 'node:net';
import { BAUDIOS, Placa } from './placa.mjs';

function porCanal(canal, porCable) {
  const p = new Placa({ escribe: t => canal.write(t), suelta: () => canal.destroy?.() }, porCable);
  canal.setEncoding('utf8');
  canal.on('data', t => p.oye(t));
  canal.on('error', () => p.cierra());
  canal.on('close', () => p.cierra());
  return p;
}

// ---------------------------------------------------------------- por WiFi
const PRIVADA = /^(127\.|10\.|192\.168\.|169\.254\.|172\.(1[6-9]|2\d|3[01])\.|100\.(6[4-9]|[7-9]\d|1[01]\d|12[0-7])\.|::1$|fe[89ab][0-9a-f]:|f[cd][0-9a-f]{2}:)/i;
export const esDeCasa = ip => PRIVADA.test(String(ip || '').replace(/^::ffff:/i, ''));

// La placa pregunta a gritos por la red y aquí se le contesta en qué puerto se la espera.
export function esperaPlacas({ puerto, puertoVoz, soloAqui, alLlegar, cuenta }) {
  const donde = soloAqui ? '127.0.0.1' : '0.0.0.0';
  const puerta = net.createServer(c => {
    if (!esDeCasa(c.remoteAddress)) return c.destroy();
    c.setNoDelay(true);
    alLlegar(porCanal(c, false));
  });
  puerta.on('error', e => cuenta(`No puedo abrir el puerto ${puerto} para las placas: ${e.message}`));
  puerta.listen(puerto, donde);
  const voz = dgram.createSocket({ type: 'udp4', reuseAddr: true });
  voz.on('message', (m, de) => {
    if (m.toString() === 'DEMIURGO?' && esDeCasa(de.address)) voz.send(`DEMIURGO ${puerto}`, de.port, de.address);
  });
  voz.on('error', e => cuenta(`Las placas no me encontrarán solas (puerto ${puertoVoz}): ${e.message}`));
  voz.bind(puertoVoz, donde);
  return () => { puerta.close(); voz.close(); };
}

// ---------------------------------------------------------------- por cable
const CHIPS = { '1a86': 'CH340', '10c4': 'CP210x', '303a': 'ESP32', '0403': 'FTDI' };
export async function cablesPosibles() {
  try {
    const { SerialPort } = await import('serialport');
    return (await SerialPort.list()).filter(p => CHIPS[p.vendorId?.toLowerCase()]).map(p => ({ ruta: p.path, chip: CHIPS[p.vendorId.toLowerCase()] }));
  } catch { return []; }
}
async function abre(ruta) {
  if (ruta.startsWith('tcp://')) {  // un puerto serie compartido por la red, o el emulador
    const u = new URL(ruta), s = net.connect(+u.port, u.hostname);
    await new Promise((si, no) => s.once('connect', si).once('error', no));
    return s;
  }
  // Las señales DTR y RTS del cable llevan al botón BOOT y al de reinicio. En Windows se abre con
  // la primera puesta y la otra no, que es como dejar BOOT apretado: se quitan las dos.
  const { SerialPort } = await import('serialport');
  const s = new SerialPort({ path: ruta, baudRate: BAUDIOS, autoOpen: false, hupcl: false });
  await new Promise((si, no) => s.open(e => e ? no(e) : si()));
  await new Promise(si => s.set({ dtr: false, rts: false }, si));
  return s;
}
// Se desenchufa y se vuelve a enchufar: aquí se sigue intentando.
export function vigilaCable({ ruta, alLlegar, cuenta }) {
  let queja = '';
  const intenta = async () => {
    try {
      const donde = ruta === 'auto' ? (await cablesPosibles())[0]?.ruta : ruta;
      if (!donde) throw new Error('no veo ninguna placa por USB. Si va por WiFi, da igual');
      const p = porCanal(await abre(donde), true);
      queja = '';
      p.on('adios', () => setTimeout(intenta, 2000));
      alLlegar(p);
    } catch (e) {
      if (queja !== e.message) cuenta(`Cable ${ruta}: ${queja = e.message}`);
      setTimeout(intenta, 3000);
    }
  };
  intenta();
}
