// Demiurgo · pintor.cpp — convierte átomos, luz, criaturas y palabras en píxeles.
//
// Se pinta fila a fila (el ESP32 no tiene RAM para un fotograma entero) con enteros:
// la luz se interpola entre bloques y el cielo se trama a 16 bits con una matriz de
// Bayer, así que los degradados no hacen escalones en una pantalla SPI. La materia no
// necesita trama: el grano de cada átomo ya hace ese trabajo.
#include "motor.h"
#include "fuente.h"

// En el ESP32 los pinceles también van a la RAM rápida, cada uno por separado.
#define PINCEL CALIENTE __attribute__((noinline))

namespace demiurgo {

static const u8 BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};

// ---------------------------------------------------------------- paleta
void Motor::calculaLut() {
  float m = 60;
  for (int c = 0; c < 3; c++) m = mayor(m, cielo[1][c]);
  for (int c = 0; c < 3; c++) tinte[c] = (int)(256.0f * (0.78f + 0.22f * cielo[1][c] / m));
  bool olas_ = false;
  for (int id = 1; id < MAX_ELEM; id++) {
    const Elem& e = elem[id];
    if (!e.usado) continue;
    const bool vive = e.vidaP || e.pulso;
    const int ult = mayor(e.nCol - 1, 0);
    const bool olas = e.tipo == LIQUIDO && e.brilla;
    olas_ |= olas;
    for (int n = 0; n < 16; n++) {
      float u = (float)(vive ? 15 - n : n) * (1.0f / 15.0f);
      if (vive) u *= 0.55f + 0.45f * u;  // lo recién nacido brilla un buen rato antes de apagarse
      float k = ult ? 1.0f : vive ? 1.0f - 0.6f * u : 0.84f + 0.3f * u;  // un solo color también tiene grano
      u *= ult;
      const int a = menor((int)u, mayor(ult - 1, 0)), b = menor(a + 1, ult);
      const float f = u - a;
      if (e.brilla) k *= 1 + e.brilla * 0.026f * senoVueltas(t * 0.45f + n * 0.381966f);
      const bool emite = e.luz && !(e.pulso && n < 3);
      u32 v = emite ? L_EMITE : 0;
      for (int q = 0; q < 3; q++) {
        const float c = (e.col[a][q] + (e.col[b][q] - e.col[a][q]) * f) * k * (emite ? 1.0f : tinte[q] * (1.0f / 256.0f));
        const int tope = e.tipo == GAS ? 247 : emite ? 255 : 251;  // deja sitio para redondear y tramar
        v |= (u32)entre((int)c, 0, tope) << (8 * q);
      }
      if (e.tipo == GAS) {
        const int alfa = e.luz ? 26 + n * 4 : e.vidaP ? 7 + n * 2 : 34;
        v |= L_GAS | (u32)menor(alfa, 63) << 24;
      } else if (olas) {
        v |= (u32)menor(63, 12 + e.brilla * 5) << 24;  // fuerza de las olas de luz
      }
      lut[id << 4 | n] = v;
    }
  }
  hayOlas = olas_;
}

// ---------------------------------------------------------------- átomos y cielo
void Motor::pintar(int y0, int filas, u16* d, bool inv) {
  filaLista = -1;
  if (espejo & 2) {
    const int na = entre((h + 1) / 2 - y0, 0, filas);
    if (na) pintaFranja(y0, na, d, inv, false);
    if (na < filas) pintaFranja(y0 + na, filas - na, d + na * w, inv, true);
  } else {
    pintaFranja(y0, filas, d, inv, false);
  }
  if (hab.vivo) pintaVoz(y0, filas, d, inv);
  pintaTextos(y0, filas, d, inv);
  pintaCorazon(y0, filas, d, inv);
  if (chispa > 0.02f) pintaChispa(y0, filas, d, inv);
}

void Motor::pintaFranja(int y0, int filas, u16* d, bool inv, bool vuelta) {
  for (int q = 0; q < filas; q++) pintaFila(vuelta ? h - 1 - (y0 + q) : y0 + q, d + q * w, inv);
  if (nPieza) pintaPiezas(y0, filas, d, inv, vuelta);
  if (nPart) pintaCriaturas(y0, filas, d, inv, vuelta);
  if (hab.vivo) pintaHabitante(y0, filas, d, inv, vuelta);
  if (espejo & 1)
    for (int q = 0; q < filas; q++) {
      u16* f = d + q * w;
      for (int x = 0, z = w - 1; x < z; x++, z--) f[z] = f[x];
    }
}

// Luz y cielo de una pareja de filas. Hay un nodo en el centro de cada bloque y uno de
// más a cada lado:
//   0     luz que le llega del cielo, en 1/4096
//   1..3  luz total de cada color, en 1/4096
//   4, 5  cielo que se ve detrás, en 8.8: rojo (mitad baja) y azul (mitad alta); verde
//   6     ¿le llega luz de algo encendido?
constexpr int NODO = 7;
void Motor::preparaFila(int y) {
  constexpr int TOPE = 248 * 256, TOPE_G = 252 * 256;  // el blanco, ya con el tramado, no desborda
  y &= ~1;
  const int py = 2 * y + 2 - LADO, fy = py & 15, fx_ = 16 - fy;
  const int ba = entre(py >> 4, 0, nby - 1), bb = entre((py >> 4) + 1, 0, nby - 1);
  const float v = h > 1 ? 2.0f * y / (h - 1) : 0;
  const int tr = v >= 1 ? 1 : 0;
  int base[3], sinTinte[3];
  for (int c = 0; c < 3; c++) {
    base[c] = menor((int)((cielo[tr][c] + (cielo[tr + 1][c] - cielo[tr][c]) * menor(v - tr, 1.0f)) * 256.0f), c == 1 ? TOPE_G : TOPE);
    sinTinte[c] = 65536 / tinte[c];  // la luz de la lava no la tiñe el cielo
  }
  cieloRB = (u32)base[2] << 16 | (u32)base[0];
  cieloG = (u32)base[1];
  const int amb = luzAmbiente();
  const u8 *la = luz + ba * nbx * 3, *lb = luz + bb * nbx * 3, *ca = cieloA + ba * nbx, *cb = cieloA + bb * nbx;
  int* F = filaL + NODO;
  for (int bx = 0; bx < nbx; bx++, la += 3, lb += 3, F += NODO) {
    const int A = amb * (1700 + ((ca[bx] * fx_ + cb[bx] * fy) * 150 >> 8)) >> 8;  // a cubierto queda un 40 %
    const int R = (la[0] * fx_ + lb[0] * fy) * 2, G = (la[1] * fx_ + lb[1] * fy) * 2, Z = (la[2] * fx_ + lb[2] * fy) * 2;
    const int alta = mayor(mayor(R, G), Z);
    F[0] = A;
    F[6] = alta > 40;
    if (!F[6]) {
      F[1] = F[2] = F[3] = A;
      F[4] = (int)cieloRB;
      F[5] = (int)cieloG;
      continue;
    }
    F[1] = A + (R * sinTinte[0] >> 8);
    F[2] = A + (G * sinTinte[1] >> 8);
    F[3] = A + (Z * sinTinte[2] >> 8);
    // El halo en el cielo crece deprisa y se frena: brilla sin quemar ni perder el tono.
    const u32 k = 13500u * 256u / (u32)(alta + 4200);
    F[4] = (int)((u32)menor(base[2] + (int)((u32)Z * k >> 8), TOPE) << 16 | (u32)menor(base[0] + (int)((u32)R * k >> 8), TOPE));
    F[5] = menor(base[1] + (int)((u32)G * k >> 8), TOPE_G);
  }
  F = filaL + NODO;
  for (int c = 0; c < NODO; c++) F[c - NODO] = F[c], F[nbx * NODO + c] = F[(nbx - 1) * NODO + c];
  if (hayOlas) {
    const int o1 = (int)(t * 15) + y * 6, o2 = (int)(t * 11) - y * 5;
    for (int x = 0; x < 72; x++) {
      const int q = (x * 2 + o1) & 63, z = (x * 3 + o2) & 63;
      ola[x] = (i8)((q < 32 ? q : 63 - q) + (z < 32 ? z : 63 - z) - 31);  // -31..31
    }
  }
  filaLista = y;
}

// --- Pinceles: funciones pequeñas para que el compilador tenga registros de sobra.
// El rojo y el azul viajan juntos en un entero (mitad baja y mitad alta, en 8.8), así
// que cada multiplicación hace dos trabajos.
struct Brocha {
  const u32* paleta;
  const i8* ola;
  u32 densos;
  int giro;            // 8 si la pantalla quiere los bytes cambiados
  u32 rb, gg;          // el cielo de la fila, si no hay luces
  u32 Drb[4], Dg[4];   // la trama de Bayer de la fila
  u16 liso[4];         // el cielo sin luces, ya tramado
};
constexpr u32 ALTOS = 0xF0F0F0F0u, UNOS = 0x01010101u, RB = 0x00FF00FFu;
constexpr u32 MEDIO_RB = 0x04000400u, MEDIO_G = 0x200u;  // medio escalón, para redondear
constexpr u32 EMITE = 0x80000000u, GASEOSO = 0x40000000u;

static inline u16 pixel(u32 rb, u32 gg, int giro) {
  const u32 v = (rb & 0xF800u) | rb >> 27 | (gg >> 5 & 0x7E0u);
  return (u16)((v | v << 16) >> giro);
}
static inline u16 directo(u32 L, int giro) {
  const u32 v = (L & 0xF8u) << 8 | (L >> 19 & 31u) | (L >> 5 & 0x7E0u);
  return (u16)((v | v << 16) >> giro);
}
static inline u32 ondea(const u32* tono, u32 c, int ola, u32 L) {  // la luz ondula dentro del agua: corre por la paleta
  return tono[entre((int)(c & 15) + (ola * (int)(L >> 24 & 63) >> 7), 0, 15)];
}

// Ocho átomos iguales, sin orilla a la vista, con luz blanca.
PINCEL static void llenoBlanco(const u32* tono, const u8* f, u16* d, int V, int dV, const i8* ola, int giro) {
  if (ola) {
    const u32 L0 = tono[0];
    for (int k = 0; k < 8; k++, V += dV) {
      const u32 L = ondea(tono, f[k], ola[k], L0), v = (u32)V >> 8;
      d[k] = pixel((L & RB) * v + MEDIO_RB, (L >> 8 & 255) * v + MEDIO_G, giro);
    }
  } else {
    for (int k = 0; k < 8; k++, V += dV) {
      const u32 L = tono[f[k] & 15], v = (u32)V >> 8;
      d[k] = pixel((L & RB) * v + MEDIO_RB, (L >> 8 & 255) * v + MEDIO_G, giro);
    }
  }
}
// Lo mismo con luces de colores cerca, o cuando son ellos los que brillan.
PINCEL static void llenoColor(const u32* tono, const u8* f, u16* d, const int* A, const int* B, const i8* ola, int giro) {
  const int dr = (B[1] - A[1]) * 2, dg = (B[2] - A[2]) * 2, db = (B[3] - A[3]) * 2;
  int Vr = A[1] * 16 + dr / 2, Vg = A[2] * 16 + dg / 2, Vb = A[3] * 16 + db / 2;
  for (int k = 0; k < 8; k++, Vr += dr, Vg += dg, Vb += db) {
    const u32 L = ola ? ondea(tono, f[k], ola[k], tono[0]) : tono[f[k] & 15];
    if (L & EMITE) {
      d[k] = directo(L, giro);
      continue;
    }
    const u32 r = menor((L & 255) * ((u32)Vr >> 8), (u32)63231), b = menor((L >> 16 & 255) * ((u32)Vb >> 8), (u32)63231);
    const u32 q = menor((L >> 8 & 255) * ((u32)Vg >> 8), (u32)64255);
    d[k] = pixel((r | b << 16) + MEDIO_RB, q + MEDIO_G, giro);
  }
}

// Un átomo cualquiera sobre un cielo cualquiera. r y q traen su color ya iluminado.
static inline u16 posa(const Brocha& z, u32 L, u32 r, u32 q, u32 rb, u32 gg, int tr, bool filo) {
  if (L & GASEOSO) {  // translúcido: deja ver el cielo que tiene detrás
    const u32 alfa = L >> 24 & 63, resto = 64 - alfa;
    r = ((r >> 8 & RB) * alfa + (rb >> 8 & RB) * resto) << 2;
    q = ((q >> 8) * alfa + (gg >> 8) * resto) << 2;
    return pixel(r + z.Drb[tr], q + z.Dg[tr], z.giro);
  }
  if (filo) {  // filo de luz en la superficie
    const u32 lr = r & 0xFFFFu, lb = r >> 16;
    r = menor(lr + (lr >> 1), (u32)63231) | menor(lb + (lb >> 1), (u32)63231) << 16;
    q = menor(q + (q >> 1), (u32)64255);
  }
  return pixel(r + MEDIO_RB, q + MEDIO_G, z.giro);
}

// Átomos distintos, uno a uno, con luz blanca. `arr` lleva al vecino de arriba (contra la
// gravedad): si no es denso, el átomo es superficie.
PINCEL static void mixtoBlanco(const Brocha& z, const u8* f, u16* d, int x, int fin, int V, int dV, int arr) {
  const u32* const paleta = z.paleta;
  for (; x < fin; x++, f++, d++, V += dV) {
    const u32 c = *f;
    if (c < 16) {
      *d = z.liso[x & 3];
      continue;
    }
    u32 L = paleta[c];
    if (L >> 24) {
      if ((L >> 24 & 63) && !(L & GASEOSO)) L = ondea(paleta + (c & 0xF0u), c, z.ola[x & 63], L);
      if ((L & (EMITE | GASEOSO)) == EMITE) {
        *d = directo(L, z.giro);
        continue;
      }
    }
    const u32 v = L & EMITE ? 256u : (u32)V >> 8;
    *d = posa(z, L, (L & RB) * v, (L >> 8 & 255) * v, z.rb, z.gg, x & 3, !(z.densos >> (f[arr] >> 4) & 1));
  }
}
// Y con luces de colores: la luz y el cielo cambian en cada píxel. n = píxeles del bloque
// que quedan a la izquierda de la pantalla.
PINCEL static void mixtoColor(const Brocha& z, const u8* f, u16* d, int x, int fin, const int* A, const int* B, int n, int arr) {
  const u32* const paleta = z.paleta;
  const int r0 = A[4] & 0xFFFF, b0 = (int)((u32)A[4] >> 16), dr = (B[4] & 0xFFFF) - r0, db = (int)((u32)B[4] >> 16) - b0, dg = B[5] - A[5];
  const u32 drb = ((u32)(db >> 3) << 16) + (u32)(dr >> 3), dgg = (u32)(dg >> 3);
  const u32 rb0 = ((u32)(b0 + (db >> 4)) << 16) + (u32)(r0 + (dr >> 4)), gg0 = (u32)(A[5] + (dg >> 4));
  for (; x < fin; x++, f++, d++, n++) {
    const u32 c = *f;
    if (c < 16) {
      *d = pixel(rb0 + drb * (u32)n + z.Drb[x & 3], gg0 + dgg * (u32)n + z.Dg[x & 3], z.giro);
      continue;
    }
    u32 L = paleta[c];
    if (L >> 24) {
      if ((L >> 24 & 63) && !(L & GASEOSO)) L = ondea(paleta + (c & 0xF0u), c, z.ola[x & 63], L);
      if ((L & (EMITE | GASEOSO)) == EMITE) {
        *d = directo(L, z.giro);
        continue;
      }
    }
    u32 r = (L & RB) << 8, q = L & 0xFF00u;
    if (!(L & EMITE)) {
      const int s = n * 2 + 1;  // en dieciseisavos de bloque
      const u32 vr = (u32)(A[1] * 16 + (B[1] - A[1]) * s) >> 8, vg = (u32)(A[2] * 16 + (B[2] - A[2]) * s) >> 8, vb = (u32)(A[3] * 16 + (B[3] - A[3]) * s) >> 8;
      r = menor((L & 255) * vr, (u32)63231) | menor((L >> 16 & 255) * vb, (u32)63231) << 16;
      q = menor((L >> 8 & 255) * vg, (u32)64255);
    }
    *d = posa(z, L, r, q, rb0 + drb * (u32)n, gg0 + dgg * (u32)n, x & 3, !(z.densos >> (f[arr] >> 4) & 1));
  }
}

// De ocho en ocho: el cielo liso se copia, el interior de la materia va por un camino
// corto, y solo los bordes se miran uno a uno.
CALIENTE void Motor::pintaFila(int y, u16* d, bool inv) {
  if ((y & ~1) != filaLista) preparaFila(y);
  Brocha z;
  z.paleta = lut;
  z.ola = ola;
  z.densos = mascDensos;
  z.giro = inv ? 8 : 0;
  z.rb = cieloRB;
  z.gg = cieloG;
  for (int k = 0; k < 4; k++) {
    const u32 b = BAYER[(y & 3) * 4 + k];
    z.Drb[k] = b << 23 | b << 7;
    z.Dg[k] = b << 6;
    z.liso[k] = pixel(z.rb + z.Drb[k], z.gg + z.Dg[k], z.giro);
  }
  const u32 liso01 = z.liso[0] | (u32)z.liso[1] << 16, liso23 = z.liso[2] | (u32)z.liso[3] << 16;
  const u8* f = g + idx(0, y) + sacudeX;
  const u8* ang = gAng + (y >> 3) * nbx;
  const bool orilla = y == 0 || y == h - 1, parejo = !(((size_t)f | (size_t)d >> 1 << 1) & 3);
  const int* A = filaL;
  int x = menor(4, w);
  auto vecino = [&](int bx) { return orilla ? 0 : desp[(((ang[bx] + 16) >> 5) + 4) & 7]; };
  if (A[6] | A[NODO + 6]) mixtoColor(z, f, d, 0, x, A, A + NODO, 4, vecino(0));
  else mixtoBlanco(z, f, d, 0, x, A[0] * 16, 0, vecino(0));
  for (A += NODO; x < w; x += 8, A += NODO) {
    const int* const B = A + NODO;
    const bool color = A[6] | B[6];
    const u8* const q = f + x;
    const int fin = menor(x + 8, w);
    if (parejo && x + 8 <= w) {
      const u32a* p = (const u32a*)q;
      const u32 a = p[0], b = p[1];
      if (!((a | b) & ALTOS)) {
        if (!color) {
          u32a* k = (u32a*)(d + x);
          k[0] = k[2] = liso01;
          k[1] = k[3] = liso23;
          continue;
        }
      } else {
        const u32 id4 = (a & 0xF0u) * UNOS;
        const int arr = vecino(x >> 3);
        if (!(((a ^ id4) | (b ^ id4)) & ALTOS) && !(arr & 3)) {
          const u32a* s = (const u32a*)(q + arr);
          const u32* tono = lut + (a & 0xF0u);
          if (!(((s[0] ^ id4) | (s[1] ^ id4)) & ALTOS) && !(tono[0] & GASEOSO)) {
            const i8* o = tono[0] >> 24 & 63 ? ola + (x & 63) : nullptr;
            if (color || (tono[15] & EMITE)) llenoColor(tono, q, d + x, A, B, o, z.giro);
            else llenoBlanco(tono, q, d + x, A[0] * 16 + B[0] - A[0], (B[0] - A[0]) * 2, o, z.giro);
            continue;
          }
        }
      }
    }
    if (color) mixtoColor(z, q, d + x, x, fin, A, B, 0, vecino(x >> 3));
    else mixtoBlanco(z, q, d + x, x, fin, A[0] * 16 + B[0] - A[0], (B[0] - A[0]) * 2, vecino(x >> 3));
  }

  for (int k = 0; k < nEstrellas; k++)
    if (estrella[k][1] == y) {
      const int ex = estrella[k][0] - sacudeX;
      if (ex < 0 || ex >= w || g[idx(estrella[k][0], y)] > 15) continue;
      const float b = 0.55f + 0.45f * senoVueltas(t * (0.12f + (k & 7) * 0.05f) + k * 0.37f);
      mezcla(d[ex], inv, 255, 250 - (k & 3) * 8, 255 - (k & 1) * 40, (int)(b * ((k & 3) == 0 ? 235 : 130)));
    }
}

void Motor::mezcla(u16& d, bool inv, int r, int gg, int b, int a) {
  u32 v = d;
  if (inv) v = (v << 8 | v >> 8) & 0xFFFF;
  int R = v >> 11 << 3, G = (v >> 5 & 63) << 2, B = (v & 31) << 3;
  R += (r - R) * a >> 8;
  G += (gg - G) * a >> 8;
  B += (b - B) * a >> 8;
  v = (u32)entre(R, 0, 255) >> 3 << 11 | (u32)entre(G, 0, 255) >> 2 << 5 | (u32)entre(B, 0, 255) >> 3;
  d = (u16)(inv ? (v << 8 | v >> 8) : v);
}

// ---------------------------------------------------------------- criaturas
// Cada punto del cuerpo es un cuadrado con posición y giro continuos, repartido
// entre los píxeles que toca: se mueven por fracciones de píxel, sin saltos.
void Motor::pintaCriaturas(int y0, int filas, u16* d, bool inv, bool vuelta) {
  const int ya = vuelta ? h - y0 - filas : y0, yb = ya + filas;  // filas del mundo que tocan
  auto borron = [&](float x, float y, float s, const int* c, int a) {
    x -= sacudeX;
    const float xa = x - s * 0.5f, xb = xa + s, ta = y - s * 0.5f, tb = ta + s;
    const int ia = mayor((int)suelo(xa), 0), ib = menor((int)suelo(xb), w - 1);
    const int ja = mayor((int)suelo(ta), ya), jb = menor((int)suelo(tb), yb - 1);
    for (int j = ja; j <= jb; j++) {
      const float cy = menor(tb, j + 1.0f) - mayor(ta, (float)j);
      u16* fila = d + (vuelta ? h - 1 - j - y0 : j - y0) * w;
      for (int i = ia; i <= ib; i++) {
        const int k = (int)((menor(xb, i + 1.0f) - mayor(xa, (float)i)) * cy * a);
        if (k > 6) mezcla(fila[i], inv, c[0], c[1], c[2], menor(k, 256));
      }
    }
  };
  const int amb = luzAmbiente();
  for (int i = 0; i < nPart; i++) {
    const Part p = part[i];  // copia: el otro núcleo puede estar moviéndola
    if (p.esp == BALA) {
      if (p.y < ya - 5 || p.y > yb + 5) continue;
      const u32 L = lut[p.cel];
      int c[3] = {(int)(L & 255), (int)(L >> 8 & 255), (int)(L >> 16 & 255)};
      if (!(L & L_EMITE)) {
        const u8* q = luz + bloque(entre((int)p.x, 0, w - 1), entre((int)p.y, 0, h - 1)) * 3;
        for (int k = 0; k < 3; k++) c[k] = menor(255, c[k] * (amb + q[k] * 2) >> 8);
      }
      const float m = absf(p.vx) + absf(p.vy);
      if (m > 0.7f)  // estela, más larga cuanto más corre
        for (int k = menor(2 + (int)(m * 0.8f), 5); k > 0; k--) borron(p.x - p.vx * k * 0.75f, p.y - p.vy * k * 0.75f, 1, c, 190 / (k + 1));
      borron(p.x, p.y, L & L_EMITE ? 1.4f : 1.15f, c, 256);
      continue;
    }
    if (p.esp >= MAX_ESP) continue;
    const Especie& e = esp[p.esp];
    const float rad = e.radio + 2;
    if (p.y + rad < ya || p.y - rad > yb) continue;

    // Color según la luz que le llega.
    const int bl = bloque(entre((int)p.x, 0, w - 1), entre((int)p.y, 0, h - 1));
    int tono[4][3];
    for (int k = 0; k < 3; k++) {
      const int L = e.luz ? 256 : menor(350, (amb * (170 + cieloA[bl] * 110 / 255) >> 8) + luz[bl * 3 + k] * 2);
      tono[0][k] = menor(255, e.col[0][k] * L >> 8);
      tono[1][k] = menor(255, e.col[1][k] * L >> 8);
      tono[2][k] = menor(255, 245 * L >> 8);
      tono[3][k] = 12;
    }

    if (e.bola) {  // redonda y con volumen: el primer color le da de cara y el segundo es su sombra
      const float R = mayor(e.radio, 0.8f), q = 128.0f / R, cx = p.x - sacudeX, cy = p.y;
      const int ia = mayor((int)suelo(cx - R), 0), ib = menor((int)suelo(cx + R), w - 1);
      const int ja = mayor((int)suelo(cy - R), ya), jb = menor((int)suelo(cy + R), yb - 1);
      if (e.col[0][0] == e.col[1][0] && e.col[0][1] == e.col[1][1] && e.col[0][2] == e.col[1][2])
        for (int k = 0; k < 3; k++) tono[1][k] = tono[0][k] / 2;
      for (int j = ja; j <= jb; j++) {
        const float dy = j + 0.5f - cy;
        u16* fila = d + (vuelta ? h - 1 - j - y0 : j - y0) * w;
        for (int i = ia; i <= ib; i++) {
          const float dx = i + 0.5f - cx;
          const int k = (int)((R * R - dx * dx - dy * dy) * q) + 128;
          if (k <= 6) continue;
          const int s = entre((int)((dx * 0.4f + dy) * q) + 128, 0, 256);
          mezcla(fila[i], inv, tono[0][0] + ((tono[1][0] - tono[0][0]) * s >> 8), tono[0][1] + ((tono[1][1] - tono[0][1]) * s >> 8),
                 tono[0][2] + ((tono[1][2] - tono[0][2]) * s >> 8), menor(k, 256));
        }
      }
      continue;
    }

    // Ejes del cuerpo: hacia delante (ax, ay) y hacia el vientre (lx, ly).
    float px = p.x, py = p.y, ax = 1, ay = 0, lx = 0, ly = 1;
    const float ph = p.fase * (1.0f / 256.0f), esc = e.escala;
    if (e.modo == ANDA) {
      const u8 ga = gAng[bl];
      lx = senoVueltas(ga / 256.0f + 0.25f);
      ly = senoVueltas(ga / 256.0f);
      const float s = p.vx < 0 ? -1.0f : 1.0f;
      ax = ly * s;
      ay = -lx * s;
      if ((ga & 127) > 56 && (ga & 127) < 72) py = suelo(py) + 0.5f;
    } else if (e.modo != LIBRE) {
      const float m = raiz(p.vx * p.vx + p.vy * p.vy);
      if (m > 0.02f) ax = p.vx / m, ay = p.vy / m;
      const float s = ax < 0 ? -1.0f : 1.0f;
      lx = -ay * s;
      ly = ax * s;
    }
    const float aleteo = e.modo == VUELA ? 0.3f + 0.7f * absf(senoVueltas(ph)) : 1.0f;
    for (int k = 0; k < e.nPts; k++) {
      float a = e.pts[k][0] * 0.5f, l = (e.pts[k][1] - (e.modo == ANDA ? e.base : 0)) * 0.5f;
      if (e.modo == NADA && a < 0) l += senoVueltas(ph + a * 0.09f) * -a * 0.3f;  // colea
      else if (e.modo == VUELA) l *= aleteo;
      else if (e.modo == ANDA && l == 0 && e.nPts > 3) a += senoVueltas(ph + (k & 1) * 0.5f) * 0.8f;  // patas
      borron(px + (ax * a + lx * l) * esc, py + (ay * a + ly * l) * esc, esc, tono[e.pts[k][2] & 3], 300);
    }
  }
}

// ---------------------------------------------------------------- letras
int leeUtf8(const char*& s, const char* fin) {
  if (s >= fin || !*s) return 0;
  const u8 a = (u8)*s++;
  if (a < 0x80) return a;
  const int n = a >= 0xF0 ? 3 : a >= 0xE0 ? 2 : a >= 0xC0 ? 1 : 0;
  int c = a & (0x3F >> n);
  for (int k = 0; k < n; k++) {
    if (s >= fin || ((u8)*s & 0xC0) != 0x80) return '?';
    c = c << 6 | ((u8)*s++ & 0x3F);
  }
  return n ? c : '?';
}

const Glifo* glifo(int c) {
  if (c >= 33 && c <= 126) return &FUENTE[c - 33];
  switch (c) {  // parientes que no se han dibujado
    case 0x201C: case 0x201D: case 0xAB: case 0xBB: c = '"'; return &FUENTE['"' - 33];
    case 0x2018: case 0x2019: return &FUENTE['\'' - 33];
    case 0x2013: case 0x2212: return &FUENTE['-' - 33];
    default: break;
  }
  int a = 94, b = N_GLIFOS - 1;
  while (a <= b) {
    const int m = (a + b) / 2;
    if (FUENTE[m].codigo == c) return &FUENTE[m];
    if (FUENTE[m].codigo < c) a = m + 1;
    else b = m - 1;
  }
  return nullptr;
}

int Motor::anchoTexto(const char* s, int n, int esc) const {
  const char* fin = s + n;
  int a = 0, c;
  while ((c = leeUtf8(s, fin))) {
    const Glifo* q = glifo(c);
    a += (q ? q->ancho + 1 : 3) * esc;
  }
  return a > 0 ? a - esc : 0;
}

// Dibuja un renglón. Al ampliar, las esquinas se redondean con la regla EPX en vez
// de dejar cuadrados: letra grande y limpia a partir de una fuente de 5x8.
void Motor::letras(int y0, int filas, u16* d, bool inv, int x, int y, const char* s, int n, int esc, const int* color, int alfa) {
  if (y + 8 * esc + 1 < y0 || y >= y0 + filas || alfa <= 0) return;
  const char* fin = s + n;
  int c;
  while ((c = leeUtf8(s, fin))) {
    const Glifo* G = glifo(c);
    if (!G) {
      x += 3 * esc;
      continue;
    }
    auto bit = [&](int cx, int cy) { return cx >= 0 && cx < 5 && cy >= 0 && cy < 8 && (G->col[cx] >> cy & 1); };
    auto tinta = [&](int u, int v) {
      const int cx = u / esc, cy = v / esc;
      const bool P = bit(cx, cy);
      if (esc < 2) return P;
      const int su = u - cx * esc, sv = v - cy * esc, m = esc / 2;
      const bool izq = su < esc - su - 1 + (esc & 1), arr = sv < esc - sv - 1 + (esc & 1);
      const int du = izq ? su : esc - 1 - su, dv = arr ? sv : esc - 1 - sv;
      if (du + dv >= m) return P;
      const bool H = bit(cx + (izq ? -1 : 1), cy), V = bit(cx, cy + (arr ? -1 : 1));
      const bool Ho = bit(cx + (izq ? 1 : -1), cy), Vo = bit(cx, cy + (arr ? 1 : -1));
      return H == V && H != Vo && V != Ho ? H : P;
    };
    const int an = G->ancho * esc, al = 8 * esc;
    for (int q = mayor(y, y0); q < menor(y + al + 1, y0 + filas); q++) {
      u16* f = d + (q - y0) * w;
      for (int u = -1; u <= an; u++) {
        const int X = x + u;
        if (X < 0 || X >= w) continue;
        const int v = q - y;
        const bool en = u >= 0 && u < an && v < al;
        if (en && tinta(u, v)) mezcla(f[X], inv, color[0], color[1], color[2], alfa);
        else if (u > 0 && v > 0 && tinta(u - 1, v - 1)) mezcla(f[X], inv, 0, 0, 0, alfa * 3 >> 2);  // sombra
      }
    }
    x += an + esc;
  }
}

// Parte un texto en renglones que quepan. Devuelve cuántos.
int Motor::renglones(const char* s, int n, int ancho, int esc, i16 (*r)[2], int maxR) const {
  int k = 0, i = 0;
  while (i < n && k < maxR) {
    while (i < n && s[i] == ' ') i++;
    if (i >= n) break;
    int fin = i, corte = -1;
    while (fin < n) {
      int sig_ = fin + 1;
      while (sig_ < n && ((u8)s[sig_] & 0xC0) == 0x80) sig_++;
      if (anchoTexto(s + i, sig_ - i, esc) > ancho) break;
      fin = sig_;
      if (fin >= n || s[fin] == ' ') corte = fin;
    }
    if (corte < 0) corte = mayor(fin, i + 1);
    r[k][0] = (i16)i;
    r[k][1] = (i16)corte;
    k++;
    i = corte;
  }
  while (i < n && s[i] == ' ') i++;
  return i < n ? maxR + 1 : k;  // no cabe
}

// El botón q va de x[q] a x[q+1]. Todos iguales si caben; si no, cada uno según su texto.
int Motor::botonera(int& ya, int& yb, int (&x)[4]) const {
  const int n = menor(nOpcion, 3);  // una copia: la persona puede contestar mientras se pinta
  yb = redonda ? h * 5 / 6 : h - 6;
  ya = yb - mayor(22, h / 8);
  x[0] = redonda ? w / 7 : 0;  // lo que deja libre el círculo a esa altura
  const int total = w - 2 * x[0];
  for (int esc = entre(menor(w, h) / 110, 1, 4); n > 0; esc--) {
    int quiere[3], suma = 0, ancho = 0;
    for (int q = 0; q < n; q++) {
      quiere[q] = anchoTexto(opcion[q], largo(opcion[q]), esc) + 20;
      suma += quiere[q];
      ancho = mayor(ancho, quiere[q]);
    }
    if (ancho * n > total && suma > total && esc > 1) continue;
    for (int q = 0; q < n; q++) x[q + 1] = x[q] + (ancho * n <= total ? total / n : quiere[q] * total / suma);
    break;
  }
  return n;
}

// Un cometa que da vueltas por el borde: hay alguien pensando al otro lado.
void Motor::pintaChispa(int y0, int filas, u16* d, bool inv) {
  constexpr int COLA = 44;
  const int lado = 2 * (w + h) - 4;
  const float vuelta = chispaS - suelo(chispaS), ro = menor(w, h) * 0.5f - 1.5f;
  auto punto = [&](int x, int y, int a) {
    if ((unsigned)x < (unsigned)w && y >= y0 && y < y0 + filas) mezcla(d[(y - y0) * w + x], inv, 255, 236, 190, a);
  };
  for (int k = 0; k < COLA; k++) {
    const int q = COLA - k, a = (int)(chispa * (q * q * 256 / (COLA * COLA)));
    if (redonda) {
      const float g_ = vuelta - k * (1.3f / lado);
      const int x = (int)(w * 0.5f + ro * senoVueltas(g_ + 0.25f)), y = (int)(h * 0.5f + ro * senoVueltas(g_));
      punto(x, y, a), punto(x + 1, y, a), punto(x, y + 1, a);
      continue;
    }
    int s = (int)(vuelta * lado) - k, x, y, dx = 0, dy = 0;
    if (s < 0) s += lado;
    if (s < w - 1) x = s, y = 0, dy = 1;
    else if ((s -= w - 1) < h - 1) x = w - 1, y = s, dx = -1;
    else if ((s -= h - 1) < w - 1) x = w - 1 - s, y = h - 1, dy = -1;
    else x = 0, y = h - 1 - (s - (w - 1)), dx = 1;
    punto(x, y, a), punto(x + dx, y + dy, a >> 1);
  }
}

void Motor::pintaTextos(int y0, int filas, u16* d, bool inv) {
  const int BLANCO[3] = {255, 255, 255}, SUAVE[3] = {205, 214, 235};
  const int escMax = entre(menor(w, h) / 110, 1, 4), margen = redonda ? w / 9 : mayor(4, w / 40);
  i16 r[5][2];
  auto velo = [&](int ya, int yb, int fuerza) {  // oscurece el fondo poco a poco hacia abajo
    const int sube = mayor((yb - ya) * 2 / 3, 1);
    for (int y = mayor(ya, y0); y < menor(yb, y0 + filas); y++) {
      const int a = fuerza * menor(y - ya + 1, sube) / sube;
      u16* f = d + (y - y0) * w;
      for (int x = 0; x < w; x++) mezcla(f[x], inv, 0, 0, 0, a);
    }
  };

  if (tituloT > 0 && titulo[0]) {
    const int n = largo(titulo), a = (int)(256 * entre(menor(tituloE * 1.6f, tituloT * 1.4f), 0.0f, 1.0f));
    int esc = mayor(escMax + 1, 2), k = 9;
    while (esc > 1 && (k = renglones(titulo, n, w - 2 * margen, esc, r, 2)) > 2) esc--;
    if (k > 2) k = renglones(titulo, n, w - 2 * margen, 1, r, 3);
    k = menor(k, 3);
    int y = h * 2 / 5 - k * 5 * esc;
    for (int q = 0; q < k; q++, y += 10 * esc) {
      const char* s = titulo + r[q][0];
      const int m = r[q][1] - r[q][0];
      letras(y0, filas, d, inv, (w - anchoTexto(s, m, esc)) / 2, y, s, m, esc, BLANCO, a);
    }
  }

  int ya, y1, corte[4];
  if (const int nBoton = pregunta[0] ? botonera(ya, y1, corte) : 0) {
    const int alto_ = y1 - ya;
    const int n = largo(pregunta);
    int esc = escMax, k = 9;
    while (esc > 1 && (k = renglones(pregunta, n, w - 2 * margen, esc, r, 2)) > 2) esc--;
    if (k > 2 || esc == 1) k = menor(renglones(pregunta, n, w - 2 * margen, 1, r, 4), 4);
    int y = ya - 6 - k * 10 * esc;
    velo(y - 12 * esc, h, 180);
    for (int q = 0; q < k; q++, y += 10 * esc) {
      const char* s = pregunta + r[q][0];
      const int m = r[q][1] - r[q][0];
      letras(y0, filas, d, inv, (w - anchoTexto(s, m, esc)) / 2, y, s, m, esc, BLANCO, 256);
    }
    int e2 = escMax;  // la misma letra en todos
    for (int q = 0; q < nBoton; q++)
      while (e2 > 1 && anchoTexto(opcion[q], largo(opcion[q]), e2) > corte[q + 1] - corte[q] - 14) e2--;
    for (int q = 0; q < nBoton; q++) {
      const int xa = corte[q] + 4, xb = corte[q + 1] - 4;
      for (int j = mayor(ya, y0); j < menor(y1, y0 + filas); j++) {
        u16* f = d + (j - y0) * w;
        const int dv = menor(j - ya, y1 - 1 - j), rec = dv == 0 ? 3 : dv == 1 ? 1 : dv == 2 ? 1 : 0;
        for (int x = xa + rec; x < xb - rec; x++) {
          const bool filo = dv == 0 || x < xa + rec + 1 || x >= xb - rec - 1;
          if (filo) mezcla(f[x], inv, 235, 240, 255, 210);
          else mezcla(f[x], inv, 40, 48, 70, 175);
        }
      }
      const char* s = opcion[q];
      const int m = largo(s);
      int kb = 1;
      r[0][0] = 0, r[0][1] = (i16)m;
      if (e2 == 1) {  // en varios renglones si hace falta
        const int tope = entre((alto_ - 2) / 9, 1, 3);
        kb = entre(renglones(s, m, xb - xa - 6, 1, r, tope), 1, tope);
      }
      for (int z = 0; z < kb; z++) {
        const char* const t_ = s + r[z][0];
        const int mm = r[z][1] - r[z][0];
        letras(y0, filas, d, inv, (xa + xb - anchoTexto(t_, mm, e2)) / 2, ya + (alto_ - (kb * 9 - 2) * e2) / 2 + z * 9, t_, mm, e2, BLANCO, 256);
      }
    }
    return;
  }

  if (narraT > 0 && narra[0]) {
    const int n = largo(narra), a = (int)(256 * entre(narraT * 2.0f, 0.0f, 1.0f));
    int esc = escMax, k = 9;
    while (esc > 1 && (k = renglones(narra, n, w - 2 * margen, esc, r, 3)) > 3) esc--;
    if (k > 3 || esc == 1) k = menor(renglones(narra, n, w - 2 * margen, 1, r, 5), 5);
    int y = h - (redonda ? h / 7 : 5) - k * 10 * esc;
    velo(y - 10 * esc, h, 185 * a >> 8);
    int quedan = narraN;  // máquina de escribir
    for (int q = 0; q < k; q++, y += 10 * esc) {
      const char *s = narra + r[q][0], *z = s, *fin = narra + r[q][1];
      const int m = r[q][1] - r[q][0], x = (w - anchoTexto(s, m, esc)) / 2;
      while (quedan > 0 && leeUtf8(z, fin)) quedan--;
      if (z > s) letras(y0, filas, d, inv, x, y, s, (int)(z - s), esc, SUAVE, a);
      if (quedan <= 0) break;
    }
  }
}

}  // namespace demiurgo
