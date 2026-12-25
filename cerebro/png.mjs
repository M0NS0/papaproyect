// Demiurgo · png.mjs — la foto de la placa, en un formato que Claude pueda mirar.
import { deflateSync } from 'node:zlib';

const TABLA = Uint32Array.from({ length: 256 }, (_, n) => {
  for (let k = 0; k < 8; k++) n = n & 1 ? 0xedb88320 ^ (n >>> 1) : n >>> 1;
  return n;
});
const crc = b => {
  let c = ~0;
  for (const x of b) c = TABLA[(c ^ x) & 255] ^ (c >>> 8);
  return ~c >>> 0;
};
function trozo(tipo, datos) {
  const b = Buffer.alloc(datos.length + 12);
  b.writeUInt32BE(datos.length, 0);
  b.write(tipo, 4, 'latin1');
  datos.copy(b, 8);
  b.writeUInt32BE(crc(b.subarray(4, datos.length + 8)), datos.length + 8);
  return b;
}

// px: RGB565 con el byte alto delante, como sale de la placa. Cada píxel se repite k × k
// veces: los modelos ven mejor una imagen pequeña si se les agranda sin difuminar.
export function pngDe565(px, w, h, k = 1) {
  const filas = [];
  for (let y = 0; y < h; y++) {
    const fila = Buffer.alloc(1 + w * k * 3);  // el primer byte, 0, dice «sin filtro»
    for (let x = 0; x < w; x++) {
      const v = px.readUInt16BE((y * w + x) * 2), r = v >> 11, g = (v >> 5) & 63, b = v & 31;
      for (let q = 0; q < k; q++) {
        const o = 1 + (x * k + q) * 3;
        fila[o] = (r << 3) | (r >> 2);
        fila[o + 1] = (g << 2) | (g >> 4);
        fila[o + 2] = (b << 3) | (b >> 2);
      }
    }
    for (let q = 0; q < k; q++) filas.push(fila);
  }
  const cabecera = Buffer.alloc(13);
  cabecera.writeUInt32BE(w * k, 0);
  cabecera.writeUInt32BE(h * k, 4);
  cabecera.set([8, 2, 0, 0, 0], 8);  // 8 bits por canal, color sin paleta
  return Buffer.concat([
    Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
    trozo('IHDR', cabecera), trozo('IDAT', deflateSync(Buffer.concat(filas))), trozo('IEND', Buffer.alloc(0)),
  ]);
}
