// Demiurgo · pintor.cpp — convierte átomos, luz, criaturas y palabras en píxeles.
//
// Se pinta fila a fila (el ESP32 no tiene RAM para un fotograma entero) con
// enteros: la luz se interpola entre bloques y el color se trama a 16 bits con una
// matriz de Bayer, así que los degradados no hacen escalones en una pantalla SPI.
#include "motor.h"
#include "fuente.h"

namespace demiurgo {

static const u8 BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};

// ---------------------------------------------------------------- paleta
void Motor::calculaLut() {
  for (int id = 1; id < MAX_ELEM; id++) {
    const Elem& e = elem[id];
    if (!e.usado) continue;
    const bool vive = e.vidaP || e.pulso;
    const int ult = mayor(e.nCol - 1, 0);
    for (int n = 0; n < 16; n++) {
      const float u = (float)((vive ? 15 - n : n) * ult) * (1.0f / 15.0f);
      const int a = menor((int)u, mayor(ult - 1, 0)), b = menor(a + 1, ult);
      const float f = u - a;
      float k = 1;
      if (e.brilla) k += e.brilla * 0.026f * senoVueltas(t * 0.45f + n * 0.381966f);
      u32 v = 0;
      for (int q = 0; q < 3; q++) {
        const float c = (e.col[a][q] + (e.col[b][q] - e.col[a][q]) * f) * k;
        v |= (u32)entre((int)c, 0, 255) << (8 * q);
      }
      if (e.luz && !(e.pulso && n < 3)) v |= L_EMITE;
      if (e.tipo == GAS) {
        const int alfa = e.luz ? 26 + n * 4 : e.vidaP ? 8 + n * 3 : 34;
        v |= L_GAS | (u32)menor(alfa, 63) << 24;
      } else if (e.tipo == LIQUIDO && e.brilla) {
        v |= (u32)menor(63, e.brilla * 5) << 24;  // fuerza de las olas de luz
      }
      lut[id << 4 | n] = v;
    }
  }
}

// ---------------------------------------------------------------- átomos y cielo
void Motor::pintar(int y0, int filas, u16* d, bool inv) {
  if (espejo & 2) {
    const int na = entre((h + 1) / 2 - y0, 0, filas);
    if (na) pintaFranja(y0, na, d, inv, false);
    if (na < filas) pintaFranja(y0 + na, filas - na, d + na * w, inv, true);
  } else {
    pintaFranja(y0, filas, d, inv, false);
  }
  pintaTextos(y0, filas, d, inv);
}

void Motor::pintaFranja(int y0, int filas, u16* d, bool inv, bool vuelta) {
  for (int q = 0; q < filas; q++) pintaFila(vuelta ? h - 1 - (y0 + q) : y0 + q, d + q * w, inv);
  if (nPart) pintaCriaturas(y0, filas, d, inv, vuelta);
  if (espejo & 1)
    for (int q = 0; q < filas; q++) {
      u16* f = d + q * w;
      for (int x = 0, z = w - 1; x < z; x++, z--) f[z] = f[x];
    }
}

// Unidades: la luz va en 1/4096 (4096 = plena); el cielo en 8.8; la salida en 8.4,
// que es lo que necesita el tramado para repartir el error entre 16 niveles.
CALIENTE void Motor::pintaFila(int y, u16* d, bool inv) {
  constexpr int TOPE = 3975, TOPE_G = 4035;  // el blanco, ya con el tramado, no desborda
  int* F = filaL + 6;
  {
    const int py = 2 * y + 1 - LADO, fy = py & 15;
    const int ba = entre(py >> 4, 0, nby - 1), bb = entre((py >> 4) + 1, 0, nby - 1);
    const float v = h > 1 ? 2.0f * y / (h - 1) : 0;
    const int tr = v >= 1 ? 1 : 0;
    int base[3], tinte[3];
    float m = 60;
    for (int c = 0; c < 3; c++) m = mayor(m, cielo[1][c]);
    for (int c = 0; c < 3; c++) {
      base[c] = (int)((cielo[tr][c] + (cielo[tr + 1][c] - cielo[tr][c]) * (v - tr)) * 256.0f);
      tinte[c] = (int)(256.0f * (0.78f + 0.22f * cielo[1][c] / m));
    }
    const int amb = (int)(entre(ambiente, 0.0f, 1.0f) * 256.0f);
    const u16 *la = luz + ba * nbx * 3, *lb = luz + bb * nbx * 3;
    const u8 *ca = cieloA + ba * nbx, *cb = cieloA + bb * nbx;
    for (int bx = 0; bx < nbx; bx++) {
      const int A = amb * (1024 + ((ca[bx] * (16 - fy) + cb[bx] * fy) * 193 >> 8)) >> 8;
      for (int c = 0; c < 3; c++) {
        const int L = la[bx * 3 + c] * (16 - fy) + lb[bx * 3 + c] * fy;
        F[bx * 6 + c] = (A * tinte[c] >> 8) + L;
        F[bx * 6 + 3 + c] = menor(base[c] + L * 4, c == 1 ? TOPE_G * 16 : TOPE * 16);
      }
    }
    for (int c = 0; c < 6; c++) F[c - 6] = F[c], F[nbx * 6 + c] = F[(nbx - 1) * 6 + c];
  }

  const u8* f = g + idx(0, y) + sacudeX;
  const u8* bay = BAYER + (y & 3) * 4;
  const u8* ang = gAng + (y >> 3) * nbx;
  const bool orilla = y == 0 || y == h - 1;
  const u32 densos = mascDensos;
  const int o1 = (int)(t * 15) + y * 6, o2 = (int)(t * 11) - y * 5;
  int x = 0;
  for (int col = -1; x < w; col++) {
    const int *A = F + col * 6, *B = A + 6;
    int n = col < 0 ? 4 : 8;
    if (x + n > w) n = w - x;
    int sr = A[3] * 16 + (B[3] - A[3]), sg = A[4] * 16 + (B[4] - A[4]), sb = A[5] * 16 + (B[5] - A[5]);
    const int dsr = 2 * (B[3] - A[3]), dsg = 2 * (B[4] - A[4]), dsb = 2 * (B[5] - A[5]);
    if (n == 8 && !((size_t)(f + x) & 3)) {  // ocho vacíos seguidos: solo cielo
      const u32a* p = (const u32a*)(f + x);
      if (!((p[0] | p[1]) & 0xF0F0F0F0u)) {
        for (int k = 0; k < 8; k++, x++) {
          const int bz = bay[x & 3];
          u32 v = (u32)((sr >> 8) + bz * 8) >> 7 << 11 | (u32)((sg >> 8) + bz * 4) >> 6 << 5 | (u32)((sb >> 8) + bz * 8) >> 7;
          d[x] = (u16)(inv ? (v << 8 | v >> 8) : v);
          sr += dsr;
          sg += dsg;
          sb += dsb;
        }
        continue;
      }
    }
    int vr = A[0] * 16 + (B[0] - A[0]), vg = A[1] * 16 + (B[1] - A[1]), vb = A[2] * 16 + (B[2] - A[2]);
    const int dvr = 2 * (B[0] - A[0]), dvg = 2 * (B[1] - A[1]), dvb = 2 * (B[2] - A[2]);
    // El vecino de "arriba" (contra la gravedad) decide qué átomos son superficie.
    const int arr = orilla ? 0 : desp[(((ang[menor(x >> 3, nbx - 1)] + 16) >> 5) + 4) & 7];
    for (int k = 0; k < n; k++, x++) {
      const u8 c = f[x];
      const int bz = bay[x & 3];
      int r = sr >> 8, gg = sg >> 8, b = sb >> 8;
      if (c > 15) {
        const u32 L = lut[c];
        int cr = L & 255, cg = L >> 8 & 255, cb = L >> 16 & 255;
        const int extra = L >> 24 & 63;
        if (L & L_EMITE) {
          cr <<= 4;
          cg <<= 4;
          cb <<= 4;
        } else {
          int m = 4;
          if (densos >> (c >> 4) & 1) {
            if (!(densos >> (f[x + arr] >> 4) & 1)) m = 6;  // filo de luz en la superficie
          }
          if (extra && !(L & L_GAS)) {  // luz que ondula dentro del agua
            const int q = (x * 2 + o1) & 63, z = (x * 3 + o2) & 63;
            const int ola = (q < 32 ? q : 63 - q) + (z < 32 ? z : 63 - z) - 31;  // -31..31
            const int k2 = 256 + (ola * extra >> 3);
            cr = cr * k2 >> 8;
            cg = cg * k2 >> 8;
            cb = cb * k2 >> 8;
          }
          cr = cr * (vr >> 4) >> 10;
          cg = cg * (vg >> 4) >> 10;
          cb = cb * (vb >> 4) >> 10;
          cr = cr * m;
          cg = cg * m;
          cb = cb * m;
        }
        if (L & L_GAS) {
          r += (cr - r) * extra >> 6;
          gg += (cg - gg) * extra >> 6;
          b += (cb - b) * extra >> 6;
        } else {
          r = cr;
          gg = cg;
          b = cb;
        }
        r = menor(r, TOPE);
        gg = menor(gg, TOPE_G);
        b = menor(b, TOPE);
      }
      u32 v = (u32)(r + bz * 8) >> 7 << 11 | (u32)(gg + bz * 4) >> 6 << 5 | (u32)(b + bz * 8) >> 7;
      d[x] = (u16)(inv ? (v << 8 | v >> 8) : v);
      sr += dsr;
      sg += dsg;
      sb += dsb;
      vr += dvr;
      vg += dvg;
      vb += dvb;
    }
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
  const int amb = (int)(entre(ambiente, 0.0f, 1.0f) * 256.0f);
  for (int i = 0; i < nPart; i++) {
    const Part& p = part[i];
    if (p.esp == BALA) {
      if (p.y < ya - 5 || p.y > yb + 5) continue;
      const u32 L = lut[p.cel];
      int c[3] = {(int)(L & 255), (int)(L >> 8 & 255), (int)(L >> 16 & 255)};
      if (!(L & L_EMITE)) {
        const u16* q = luz + bloque(entre((int)p.x, 0, w - 1), entre((int)p.y, 0, h - 1)) * 3;
        for (int k = 0; k < 3; k++) c[k] = menor(255, c[k] * (amb + q[k]) >> 8);
      }
      const float m = absf(p.vx) + absf(p.vy);
      if (m > 0.8f) {
        borron(p.x - p.vx * 0.9f, p.y - p.vy * 0.9f, 1, c, 70);
        borron(p.x - p.vx * 0.45f, p.y - p.vy * 0.45f, 1, c, 130);
      }
      borron(p.x, p.y, 1.15f, c, 256);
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
      const int L = e.luz ? 256 : menor(330, (amb * (90 + cieloA[bl] * 166 / 255) >> 8) + luz[bl * 3 + k]);
      tono[0][k] = menor(255, e.col[0][k] * L >> 8);
      tono[1][k] = menor(255, e.col[1][k] * L >> 8);
      tono[2][k] = menor(255, 245 * L >> 8);
      tono[3][k] = 12;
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

void Motor::pintaTextos(int y0, int filas, u16* d, bool inv) {
  const int BLANCO[3] = {255, 255, 255}, SUAVE[3] = {205, 214, 235};
  const int escMax = entre(menor(w, h) / 110, 1, 4), margen = mayor(4, w / 40);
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

  if (nOpcion > 0 && pregunta[0]) {
    const int alto_ = mayor(22, h / 8), y1 = h - 6, ya = y1 - alto_;  // igual que en toque()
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
    for (int q = 0; q < nOpcion; q++) {
      const int xa = q * w / nOpcion + 4, xb = (q + 1) * w / nOpcion - 4;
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
      int e2 = escMax;
      while (e2 > 1 && anchoTexto(s, m, e2) > xb - xa - 8) e2--;
      letras(y0, filas, d, inv, (xa + xb - anchoTexto(s, m, e2)) / 2, ya + (alto_ - 7 * e2) / 2, s, m, e2, BLANCO, 256);
    }
    return;
  }

  if (narraT > 0 && narra[0]) {
    const int n = largo(narra), a = (int)(256 * entre(narraT * 2.0f, 0.0f, 1.0f));
    int esc = escMax, k = 9;
    while (esc > 1 && (k = renglones(narra, n, w - 2 * margen, esc, r, 3)) > 3) esc--;
    if (k > 3 || esc == 1) k = menor(renglones(narra, n, w - 2 * margen, 1, r, 5), 5);
    int y = h - 5 - k * 10 * esc;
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
