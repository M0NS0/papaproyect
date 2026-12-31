// Demiurgo · png.mjs — la foto de la placa, en un formato que la IA pueda mirar. Vale en Node y en
// un navegador.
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
  const b = new Uint8Array(datos.length + 12), v = new DataView(b.buffer);
  v.setUint32(0, datos.length);
  b.set(new TextEncoder().encode(tipo), 4);
  b.set(datos, 8);
  v.setUint32(datos.length + 8, crc(b.subarray(4, datos.length + 8)));
  return b;
}
const aprieta = async b => new Uint8Array(await new Response(new Blob([b]).stream().pipeThrough(new CompressionStream('deflate'))).arrayBuffer());

export const deBase64 = t => { try { return Uint8Array.from(atob(t), c => c.charCodeAt(0)); } catch { return new Uint8Array(0); } };
export function aBase64(b) {
  let t = '';
  for (let k = 0; k < b.length; k += 8192) t += String.fromCharCode(...b.subarray(k, k + 8192));
  return btoa(t);
}

// px: RGB565 con el byte alto delante, como sale de la placa. Cada píxel se repite k × k
// veces: los modelos ven mejor una imagen pequeña si se les agranda sin difuminar.
export async function pngDe565(px, w, h, k = 1) {
  const largo = 1 + w * k * 3, puntos = new Uint8Array(largo * h * k);  // el primer byte de cada fila, 0, dice «sin filtro»
  for (let y = 0; y < h; y++) {
    const fila = y * k * largo;
    for (let x = 0; x < w; x++) {
      const o = (y * w + x) * 2, v = px[o] << 8 | px[o + 1], r = v >> 11, g = (v >> 5) & 63, b = v & 31;
      for (let q = 0; q < k; q++) puntos.set([(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)], fila + 1 + (x * k + q) * 3);
    }
    for (let q = 1; q < k; q++) puntos.copyWithin(fila + q * largo, fila, fila + largo);
  }
  return empaqueta(puntos, w * k, h * k);
}
// Varias fotos RGBA del mismo tamaño en una sola hoja, de izquierda a derecha y de arriba abajo.
export async function hojaDeFotos(fotos, w, h, columnas = 2, borde = 6) {
  const filas = Math.ceil(fotos.length / columnas), W = columnas * w + (columnas - 1) * borde, H = filas * h + (filas - 1) * borde;
  const largo = 1 + W * 3, puntos = new Uint8Array(largo * H).fill(128);
  for (let y = 0; y < H; y++) puntos[y * largo] = 0;
  fotos.forEach((f, n) => {
    const x0 = (n % columnas) * (w + borde), y0 = Math.floor(n / columnas) * (h + borde);
    for (let y = 0; y < h; y++) for (let x = 0, o = y * w * 4, d = (y0 + y) * largo + 1 + x0 * 3; x < w; x++, o += 4) puntos[d++] = f[o], puntos[d++] = f[o + 1], puntos[d++] = f[o + 2];
  });
  return empaqueta(puntos, W, H);
}
async function empaqueta(puntos, w, h) {
  const cabecera = new Uint8Array(13), v = new DataView(cabecera.buffer);
  v.setUint32(0, w);
  v.setUint32(4, h);
  cabecera.set([8, 2, 0, 0, 0], 8);  // 8 bits por canal, color sin paleta
  const trozos = [Uint8Array.of(0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a), trozo('IHDR', cabecera), trozo('IDAT', await aprieta(puntos)), trozo('IEND', new Uint8Array(0))];
  const png = new Uint8Array(trozos.reduce((s, t) => s + t.length, 0));
  let van = 0;
  for (const t of trozos) png.set(t, van), van += t.length;
  return png;
}
