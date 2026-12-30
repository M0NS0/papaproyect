// Demiurgo · pluma.cpp — dibujar con materia, trazo a trazo.
//
// PINTA rellena; TRAZA recorre. Cada figura es una regla que dice dónde va el punto siguiente, y la
// pluma deja allí un poco de materia. Con unos pocos números al azar, la misma regla no da dos veces
// el mismo dibujo. `sim` lo repite en corona, como un mandala; `por` decide qué color toca en cada
// punto; y como lo que queda es materia, después puede arder, derretirse o crecer.
#include "motor.h"

namespace demiurgo {

constexpr float VUELTA = 6.2831853f;

const char* const FIGURAS =
    "espiral/caracol,rosa/flor,lisaju/curva,espiro/espirografo,girasol/semillas,flujo/corriente,atractor/polvo,dragon,helecho/hoja,laberinto,"
    "losetas/azulejos,cuerdas/hilos,goteo/salpica,burbujas/lunares,cuadros/rejilla,ondas/pulsar,circuito/pistas,mano/tuya,escritura/letras,pinceladas/pincel,"
    "raices/rayo,mosaico/teselas,estrella/poligono,cara/retrato,hilbert/tapiz,rayas/rayado";
enum : u8 {
  ESPIRAL, ROSA, LISAJU, ESPIRO, GIRASOL, FLUJO, ATRACTOR, DRAGON, HELECHO, LABERINTO, LOSETAS, CUERDAS, GOTEO, BURBUJAS, CUADROS, ONDAS, CIRCUITO, MANO,
  ESCRITURA, PINCELADAS, RAICES, MOSAICO, ESTRELLA, CARA, HILBERT, RAYAS
};

// Lo que se hace por paso y cuánto dura cada figura si nadie dice otra cosa
static const struct { u16 n; u8 ritmo; float g; } DE_SERIE[] = {
    {900, 7, 1.4f}, {900, 8, 1.2f}, {1400, 12, 0.8f}, {1600, 14, 0.8f}, {420, 3, 1.6f}, {4200, 40, 0.8f}, {9000, 110, 0.4f}, {2048, 20, 0.8f}, {7000, 80, 0.4f},
    {2600, 24, 1.0f}, {600, 6, 1.0f}, {160, 1, 0.5f}, {1500, 14, 1.0f}, {260, 2, 1.0f}, {90, 1, 0.9f}, {30, 1, 0.6f}, {2400, 20, 0.8f}, {600, 5, 1.2f},
    {900, 7, 0.8f}, {5200, 48, 1.0f}, {2200, 18, 0.8f}, {900, 10, 1.0f}, {420, 4, 1.0f}, {900, 7, 1.0f}, {1024, 10, 1.0f}, {120, 1, 1.0f},
};

void Motor::trazaYa(int fig, float x, float y, float r) {
  Pluma& p = pluma;
  p.fig = (u8)fig;
  p.x0 = x, p.y0 = y, p.r = r;
  p.n = DE_SERIE[fig].n;
  p.ritmo = DE_SERIE[fig].ritmo;
  p.g = DE_SERIE[fig].g;
  p.sim = 1, p.doble = false, p.por = 0, p.sobre = -1, p.nMat = p.tinta = 0, p.k = 0;
  p.az.semilla(azar.sig());
  for (float& q : p.a) q = p.az.real();
  p.x = p.y = p.vx = p.vy = 0;
}

int Motor::matPluma(float x, float y) {  // x, y desde el centro, en radios
  Pluma& p = pluma;
  if (p.nMat < 2) return p.mat[0];
  float v = 0;
  switch (p.por) {
    case 0: v = (float)p.k / p.n; break;
    case 1: v = raiz(x * x + y * y); break;
    case 2: v = arcotan2(y, x) / VUELTA + 0.5f; break;
    case 3: v = ruido(x * 2.2f + 9, y * 2.2f + 9, 77) * 1.5f - 0.25f; break;
    case 4: return p.mat[p.tinta % p.nMat];
    case 5: return p.mat[p.k % p.nMat];
    case 6: v = y * 0.5f + 0.5f; break;
    default: v = p.az.real();
  }
  return p.mat[entre((int)(v * p.nMat), 0, p.nMat - 1)];
}

void Motor::gota(float x, float y, float g_, int id) {
  const float r2 = g_ * g_ + 0.3f;
  const int R = (int)g_ + 1, cx = (int)suelo(x + 0.5f), cy = (int)suelo(y + 0.5f);
  for (int j = -R; j <= R; j++)
    for (int i = -R; i <= R; i++) {
      if (i * i + j * j > r2 || !dentro(cx + i, cy + j)) continue;
      u8& c = g[idx(cx + i, cy + j)];
      if (pluma.sobre < 0 || c >> 4 == pluma.sobre) c = nace(id);
    }
}
// Un punto o, si la pluma no se ha levantado, la raya desde el anterior; repetido en corona.
void Motor::moja(float x, float y, bool raya, float g_, int id) {
  Pluma& p = pluma;
  const float ax = p.px, ay = p.py;
  p.px = x, p.py = y;
  const int m = raya ? entre((int)(mayor(absf(x - ax), absf(y - ay)) * p.r / mayor(1.0f, g_)) + 1, 1, 400) : 1;
  for (int s = 0; s < p.sim * (p.doble ? 2 : 1); s++) {
    const float a = VUELTA * (s / (p.doble ? 2 : 1)) / p.sim, c = coseno(a) * p.r, z = seno(a) * p.r;
    const float e = s & 1 && p.doble ? -1.0f : 1.0f;
    for (int k = 1; k <= m; k++) {
      const float f = (float)k / m, u = (ax + (x - ax) * f) * e, v = ay + (y - ay) * f;
      gota(p.x0 + (raya ? u : x * e) * c - (raya ? v : y) * z, p.y0 + (raya ? u : x * e) * z + (raya ? v : y) * c, g_, id);
    }
  }
}

// Hacia dónde corre el río en cada sitio: ruido con dos o tres remolinos.
static float corriente(const Pluma& p, float x, float y) {
  float a = (ruido(x * (0.8f + p.a[0] * 2) + 20 + p.a[1] * 50, y * (0.8f + p.a[0] * 2) + 20, 5) - 0.5f) * 5 + p.a[2] * VUELTA * 0.2f;
  for (int k = 0; k < 3; k++) {
    const float dx = x - (p.a[k] * 2.4f - 1.2f), dy = y - (p.a[k + 3] * 1.6f - 0.9f), d = dx * dx + dy * dy, f = exponencial(-d * 7);
    const float q = arcotan2(dy, dx) + 1.5f + k * 0.1f;
    a += seno(q - a) * f * 1.6f + (q - a - suelo((q - a) / VUELTA + 0.5f) * VUELTA) * f;
  }
  return a;
}

void Motor::pasoPluma() {
  Pluma& p = pluma;
  if (!p.viva) return;
  Azar& z = p.az;
  const float R = p.r, K = menor(w, h) * 0.01f, g_ = p.g * K, W = w / R * 0.5f, H = h / R * 0.5f;
  const float cx = (w * 0.5f - p.x0) / R, cy = (h * 0.5f - p.y0) / R;  // el centro de la pantalla, visto desde la figura
  for (int v = 0; v < p.ritmo && p.viva; v++, p.k++) {
    if (p.k >= p.n) {
      p.viva = false;
      break;
    }
    const int k = p.k;
    const float f = (float)k / p.n;
    float x = 0, y = 0, ancho = g_;
    bool raya = k > 0;
    switch (p.fig) {
      case ESPIRAL: {
        const float a = f * VUELTA * (3 + suelo(p.a[0] * 9)), r = p.a[1] < 0.4f ? f : p.a[1] < 0.7f ? raiz(f) : exponencial((f - 1) * 3.5f);
        const float o = 1 + 0.18f * p.a[2] * seno(a * (3 + suelo(p.a[3] * 7)) + 0.4f);
        x = r * o * coseno(a), y = r * o * seno(a);
        ancho *= 0.5f + f;
        break;
      }
      case ROSA: {
        const int n = 2 + (int)(p.a[0] * 7), d = 1 + (int)(p.a[1] * 5);
        const float a = f * VUELTA * d, r = coseno(a * n / d) * (0.75f + 0.25f * coseno(a * (1 + (int)(p.a[2] * 12)) / d));
        x = r * coseno(a), y = r * seno(a);
        break;
      }
      case LISAJU: {
        const int n = 1 + (int)(p.a[0] * 7), m = 1 + (int)(p.a[1] * 7);
        const float a = f * VUELTA * (1 + 3 * p.a[4]), c = 1 - 0.55f * p.a[5] * f;
        x = seno(a * n + p.a[2] * 6) * c, y = seno(a * (m == n ? m + 1 : m) + p.a[3] * f * 9) * c;
        break;
      }
      case ESPIRO: {
        const int n = 3 + (int)(p.a[0] * 16), m = 2 + (int)(p.a[1] * 11);
        const float q = (float)m / n, d = q * (0.5f + 1.3f * p.a[2]), a = f * VUELTA * m, b = a * (1 - q) / q, e = 1 / (1 - q + d + 1e-3f);
        x = ((1 - q) * coseno(a) + d * coseno(b)) * absf(e), y = ((1 - q) * seno(a) - d * seno(b)) * absf(e);
        break;
      }
      case GIRASOL: {
        const float a = k * (2.39996f + (p.a[0] < 0.6f ? 0 : (p.a[1] - 0.5f) * 0.05f)), r = raiz(f);
        x = r * coseno(a), y = r * seno(a), raya = false;
        ancho *= p.a[2] < 0.5f ? 0.5f + f : 1.4f - f * 0.9f;
        break;
      }
      case FLUJO:
      case PINCELADAS: {
        const int L = p.fig == FLUJO ? 30 + (int)(p.a[5] * 60) : 5 + (int)(p.a[5] * 10);
        if (k % L == 0) p.x = cx + (z.real() * 2 - 1) * W, p.y = cy + (z.real() * 2 - 1) * H, p.tinta = (u8)z.sig(), raya = false;
        else {
          const float a = corriente(p, p.x, p.y), d = mayor(1.6f, g_) / R;
          p.x += coseno(a) * d, p.y += seno(a) * d;
        }
        x = p.x, y = p.y;
        if (p.fig == PINCELADAS) ancho *= 0.7f + 0.6f * seno((k % L) * 3.14f / L);
        break;
      }
      case ATRACTOR: {
        const float A = 1.3f + p.a[0] * 1.3f, B = -2.4f + p.a[1] * 1.2f, C = 1.4f + p.a[2] * 1.2f, D = -2.3f + p.a[3] * 1.4f;
        const float nx = p.a[4] < 0.5f ? seno(A * p.y) - coseno(B * p.x) : seno(A * p.y) + (0.4f + p.a[5]) * coseno(A * p.x);
        const float ny = p.a[4] < 0.5f ? seno(C * p.x) - coseno(D * p.y) : seno(B * p.x) + (0.4f + p.a[6]) * coseno(B * p.y);
        p.x = nx, p.y = ny;
        x = nx * 0.48f, y = ny * 0.48f, raya = false;
        break;
      }
      case DRAGON: {  // hacia dónde gira en cada doblez lo dice el propio número
        const int q = k & -k;
        if (k) p.vy += ((k & (q << 1)) != 0 ? 1 : -1) * (p.a[0] < 0.65f ? 0.25f : 1 / 3.0f);
        const float d = 0.034f;
        p.x += senoVueltas(p.vy + 0.25f) * d, p.y += senoVueltas(p.vy) * d;
        x = p.x + 0.25f, y = p.y;
        break;
      }
      case HELECHO: {  // el juego del caos: unas pocas copias de sí mismo
        const float q = z.real();
        float X = p.x, Y = p.y;
        if (p.a[0] < 0.4f) {
          const float c = 0.04f * (p.a[1] - 0.5f) + 0.04f, s = 0.75f + 0.12f * p.a[2];
          if (q < 0.02f) x = 0, y = 0.16f * Y;
          else if (q < 0.86f) x = s * X + c * Y, y = -c * X + s * Y + 1.6f;
          else if (q < 0.93f) x = 0.2f * X - 0.26f * Y, y = 0.23f * X + 0.22f * Y + 1.6f;
          else x = -0.15f * X + 0.28f * Y, y = 0.26f * X + 0.24f * Y + 0.44f;
          p.x = x, p.y = y;
          x = x * 0.24f, y = 1 - y * 0.24f;
        } else {
          const int n = 3 + (int)(p.a[1] * 4), e = z.hasta(n);
          const float a = VUELTA * e / n - 1.571f, s = p.a[2] < 0.5f ? 0.5f : 0.36f + 0.2f * p.a[3], t_ = (p.a[4] - 0.5f) * (p.a[5] < 0.5f ? 0 : 1.6f);
          const float ux = X * s + coseno(a) * (1 - s), uy = Y * s + seno(a) * (1 - s);
          x = ux * coseno(t_) - uy * seno(t_), y = ux * seno(t_) + uy * coseno(t_);
          p.x = x, p.y = y;
        }
        raya = false;
        if (k < 12) continue;
        break;
      }
      case LABERINTO: {  // caza y mata: el propio dibujo dice por dónde ya se ha pasado
        const float c = mayor(5.0f, (3.4f + 3 * p.a[0]) * K) / R;
        const int nx = (int)(2 * W / c), ny = (int)(2 * H / c), i0 = (int)(p.vx), j0 = (int)(p.vy);
        auto en = [&](int i, int j, float& X, float& Y) { X = cx - W + (i + 0.5f) * 2 * W / nx, Y = cy - H + (j + 0.5f) * 2 * H / ny; };
        auto hay = [&](int i, int j) {
          if (i < 0 || j < 0 || i >= nx || j >= ny) return 1;
          float X, Y;
          en(i, j, X, Y);
          const u8 q = g[idx(entre((int)(p.x0 + X * R + 0.5f), 0, w - 1), entre((int)(p.y0 + Y * R + 0.5f), 0, h - 1))] >> 4;
          for (int m = 0; m < p.nMat; m++)
            if (q == p.mat[m]) return 2;
          return 0;
        };
        int i = i0, j = j0, d = z.hasta(4), hecho = 0;
        if (!k) p.vx = (float)(i = nx / 2), p.vy = (float)(j = ny / 2), en(i, j, x, y), raya = false, hecho = 1;
        for (int q = 0; q < 4 && !hecho; q++, d = (d + 1) & 3) {
          const int a = i + (d == 0) - (d == 2), b = j + (d == 1) - (d == 3);
          if (hay(a, b)) continue;
          en(i, j, p.px, p.py), en(a, b, x, y), p.vx = (float)a, p.vy = (float)b, hecho = 1;
        }
        for (int q = 0; q < 60 && !hecho; q++) {  // atascado: busca otro sitio desde el que seguir
          const int a = z.hasta(nx), b = z.hasta(ny);
          if (hay(a, b) != 2) continue;
          for (int e = 0; e < 4 && !hecho; e++)
            if (!hay(a + (e == 0) - (e == 2), b + (e == 1) - (e == 3))) p.vx = (float)a, p.vy = (float)b, en(a, b, x, y), raya = false, hecho = 1;
        }
        if (!hecho) continue;
        break;
      }
      case LOSETAS: {
        const float c = mayor(8.0f, (7 + 9 * p.a[0]) * K) / R;
        const int nx = (int)(2 * W / c) + 1, i = k % nx, j = k / nx, q = z.hasta(p.a[1] < 0.5f ? 2 : 4);
        if (j * c > 2 * H) {
          p.k = p.n;
          continue;
        }
        const float X = cx - W + i * c, Y = cy - H + j * c;
        p.tinta = (u8)z.sig();
        if (p.a[2] < 0.55f)
          for (int e = 0; e < 2; e++) {  // dos arcos en esquinas opuestas
            const float ex = X + ((q & 1) ^ e) * c, ey = Y + e * c;
            for (int s = 0; s <= 6; s++) {
              const float a = ((q & 1 ? (e ? 0.5f : 0.25f) : (e ? 0.75f : 0.0f)) + 0) + s / 24.0f;
              x = ex + senoVueltas(a + 0.25f) * c * 0.5f, y = ey + senoVueltas(a) * c * 0.5f;
              if (x >= X - 0.01f && y >= Y - 0.01f && x <= X + c * 1.01f && y <= Y + c * 1.01f) moja(x, y, s > 0, ancho, matPluma(x, y));
              else p.px = x, p.py = y;
            }
          }
        else if (p.a[2] < 0.8f) p.px = X + (q & 1) * c, p.py = Y, moja(X + (1 - (q & 1)) * c, Y + c, true, ancho, matPluma(X, Y));
        else  // medio cuadrado
          for (float s = 0; s < 1; s += 1.2f / (c * R)) {
            const float a = q == 0 || q == 3 ? s : 1 - s;
            p.px = X + (q < 2 ? 0 : a * c), p.py = Y + s * c;
            moja(X + (q < 2 ? a * c : c), Y + s * c, true, 0.5f, matPluma(X, Y));
          }
        continue;
      }
      case CUERDAS: {  // la tabla de multiplicar dibujada con hilos
        const float m = 2 + p.a[0] * 40, a = f * VUELTA, b = p.a[1] < 0.6f ? a * suelo(m) : a * m;
        const float q = p.a[2] < 0.7f ? 1 : 0.35f;
        p.px = coseno(a), p.py = seno(a);
        x = coseno(b) * q, y = seno(b) * q;
        break;
      }
      case GOTEO: {
        if (k == 0 || z.hasta(260) == 0) p.x = cx + (z.real() * 2 - 1) * W, p.y = cy + (z.real() * 2 - 1) * H, p.vx = z.real() - 0.5f, p.vy = z.real() - 0.5f, p.tinta = (u8)z.sig(), raya = false;
        p.vx += (z.real() - 0.5f) * 0.03f - (p.x - cx) * 0.004f, p.vy += (z.real() - 0.5f) * 0.03f - (p.y - cy) * 0.006f;
        p.vx *= 0.985f, p.vy *= 0.985f;
        p.x += p.vx * 0.12f, p.y += p.vy * 0.12f;
        x = p.x, y = p.y;
        ancho *= entre(1.5f - 7 * (absf(p.vx) + absf(p.vy)) * 0.3f, 0.3f, 1.8f);
        if (z.hasta(9) == 0) gota(p.x0 + (x + z.rango(-0.12f, 0.12f)) * R, p.y0 + (y + z.rango(-0.12f, 0.12f)) * R, ancho * z.real() * 1.3f, matPluma(x, y));
        break;
      }
      case BURBUJAS: {  // cada círculo crece hasta tocar a otro
        const float X = z.real() * w, Y = z.real() * h, tope = (4 + 14 * p.a[0]) * K * (0.3f + z.real());
        float r = 0;
        for (r = 2; r < tope; r += 1.5f)
          for (int s = 0; s < 12; s++) {
            const int i = (int)(X + coseno(s * 0.5236f) * (r + 2)), j = (int)(Y + seno(s * 0.5236f) * (r + 2));
            if (!dentro(i, j)) continue;
            const u8 q = g[idx(i, j)] >> 4;
            for (int m = 0; m < p.nMat; m++)
              if (q == p.mat[m]) goto choca;
          }
      choca:
        if (r < 3) continue;
        p.tinta = (u8)z.sig();
        const int id = p.nMat > 1 ? p.mat[p.tinta % p.nMat] : p.mat[0];
        if (p.a[1] < 0.35f) {  // solo el borde
          for (int s = 0; s < 40; s++) gota(X + coseno(s * 0.157f) * (r - 1), Y + seno(s * 0.157f) * (r - 1), mayor(0.5f, g_ * 0.5f), id);
        } else {
          gota(X, Y, r - 1, id);
          if (p.a[1] > 0.7f && p.nMat > 1) gota(X, Y, r * 0.5f, p.mat[(p.tinta + 1) % p.nMat]);
        }
        p.px = (X - p.x0) / R, p.py = (Y - p.y0) / R;
        continue;
      }
      case CUADROS: {  // parte la tela en dos una y otra vez; el primer color es la línea
        float a = 0, b = 0, c = (float)w, d = (float)h;
        u32 s = revuelve((u32)(p.a[0] * 1e6f));
        int q = k;
        for (int e = 0; e < 7 && c - a > 1 && d - b > 1; e++, q >>= 1) {
          s = revuelve(s * 2 + 1);
          const float t_ = 0.22f + 0.56f * (s & 255) / 255.0f;
          const bool v_ = (c - a) * (0.7f + (s >> 8 & 127) / 210.0f) > d - b;
          if ((v_ ? c - a : d - b) < (13 + 20 * p.a[1]) * K || (e > 2 && (s >> 20 & 7) < 2)) break;
          const float m = suelo(v_ ? a + (c - a) * t_ : b + (d - b) * t_);
          if (q & 1) (v_ ? a : b) = m;
          else (v_ ? c : d) = m;
          s = revuelve(s + (q & 1) * 77 + 13);
        }
        const int id = p.nMat > 2 ? p.mat[1 + ((s >> 11) % 5 < 2 ? 0 : (s >> 5) % (p.nMat - 1))] : p.mat[p.nMat - 1], L = mayor(1, (int)(g_ * 1.2f));
        for (int j = (int)b; j < (int)d; j++)
          for (int i = (int)a; i < (int)c; i++)
            if (dentro(i, j)) g[idx(i, j)] = nace(i < a + L || j < b + L ? p.mat[0] : id);
        p.px = ((a + c) * 0.5f - p.x0) / R, p.py = ((b + d) * 0.5f - p.y0) / R;
        continue;
      }
      case ONDAS: {  // montes de línea, cada uno tapa a los de detrás
        const float Y = h * (0.2f + 0.72f * f), A = h * (0.12f + 0.16f * p.a[0]);
        for (int i = 0; i < w; i++) {
          const float u = (i - w * 0.5f) / (w * (0.16f + 0.14f * p.a[1])), e = exponencial(-u * u);
          const float q = ruido(i * (5 + 9 * p.a[2]) / w + k * 3.7f, k * 0.6f, 31) * e + ruido(i * 34.0f / w, k * 2.0f, 9) * e * 0.35f;
          const int t_ = (int)(Y - A * q);
          for (int j = mayor(t_, 0); j < menor((int)(Y + h * 0.05f), h); j++) g[idx(i, j)] = j < t_ + mayor(1.0f, g_ * 1.6f) ? nace(p.mat[0]) : p.nMat > 1 ? nace(p.mat[1]) : (u8)0;
        }
        p.px = 0, p.py = (Y - p.y0) / R;
        continue;
      }
      case CIRCUITO: {
        const float d = mayor(4.0f, 3.2f * K) / R;
        if (k == 0 || (int)p.vy <= 0) {
          p.x = cx + suelo((z.real() * 2 - 1) * W / d) * d, p.y = cy + suelo((z.real() * 2 - 1) * H / d) * d;
          p.vx = (float)(z.hasta(4) * 2), p.vy = (float)(8 + z.hasta(26)), p.tinta = (u8)z.sig(), raya = false;
          ancho *= 2.2f;
        } else {
          if (z.hasta(4) == 0) p.vx += z.hasta(2) ? 1 : 7;
          const float a = p.vx * 0.125f;
          const float sx = suelo(senoVueltas(a + 0.25f) * 1.4f + 0.5f), sy = suelo(senoVueltas(a) * 1.4f + 0.5f);
          p.x += sx * d, p.y += sy * d, p.vy -= 1;
          if (absf(p.x - cx) > W || absf(p.y - cy) > H) p.vy = 0;
          if (p.vy < 1) ancho *= 2.2f;
        }
        x = p.x, y = p.y;
        break;
      }
      case MANO: {  // el último trazo de la persona, el que él se ha guardado
        const Recuerdos& r = hab.r;
        const int n = r.nTrazo;
        if (n < 3) {
          p.viva = false;
          break;
        }
        const float q = f * (n - 1), e = q - (int)q;
        const int i = menor((int)q, n - 2);
        x = (r.trazo[i][0] + (r.trazo[i + 1][0] - r.trazo[i][0]) * e) / 100.0f, y = (r.trazo[i][1] + (r.trazo[i + 1][1] - r.trazo[i][1]) * e) / 100.0f;
        break;
      }
      case ESCRITURA: {  // letras que no son de nadie, con su propia caligrafía
        const float c = (9 + 6 * p.a[0]) * K / R, nx = suelo(1.75f / c);
        const int l = k / 9, m = k % 9, col = l % (int)nx, fil = l / (int)nx;
        const u32 s = revuelve((u32)(revuelve(l + (u32)(p.a[1] * 1e6f)) % 22) + (hab.vivo ? hab.r.tono * 7919u + 5 : (u32)(p.a[2] * 1e6f)));  // 22 letras; quien vive aquí tiene las suyas
        if (fil * c * 1.5f > 1.8f) {
          p.k = p.n;
          continue;
        }
        if (revuelve(l * 7u + 3) % 6 == 0) continue;
        const float X = -0.87f + col * c, Y = -0.85f + fil * c * 1.5f;
        x = X + c * 0.75f * (float)(revuelve(s + m) % 4) / 3, y = Y + c * 1.1f * (float)(revuelve(s * 3 + m) % 4) / 3;
        raya = m > 0 && revuelve(s + m * 31u) % 5 != 0;
        if (m > 3 + (int)(s % 5)) continue;
        break;
      }
      case RAICES: {
        const int L = 24 + (int)(p.a[0] * 50);
        if (k % L == 0) {
          raya = false;
          if (k) {  // brota de algún punto ya dibujado
            bool ok = false;
            for (int q = 0; q < 200 && !ok; q++) {
              const int i = z.hasta(w), j = z.hasta(h);
              if (g[idx(i, j)] >> 4 == p.mat[0]) p.x = (i - p.x0) / R, p.y = (j - p.y0) / R, ok = true;
            }
            p.vx = z.real() * VUELTA;
          } else p.vx = p.a[1] * VUELTA;
        } else p.vx += (z.real() - 0.5f) * (0.6f + p.a[2] * 1.4f);
        const float d = 1.8f / R * mayor(1.0f, K);
        p.x += coseno(p.vx) * d, p.y += seno(p.vx) * d;
        x = p.x, y = p.y;
        ancho *= mayor(0.35f, 1.3f - f);
        break;
      }
      case MOSAICO: {
        const float c = mayor(4.0f, (3.2f + 4 * p.a[0]) * K);
        const int nx = (int)(w / c) + 1, i = k % nx, j = k / nx;
        if (j * c > h) {
          p.k = p.n;
          continue;
        }
        const float X = i * c + (p.a[1] < 0.4f && j & 1 ? c * 0.5f : 0), Y = j * c, u = (X + c * 0.5f - p.x0) / R, q = (Y + c * 0.5f - p.y0) / R;
        if (p.sobre >= 0 && dentro((int)(X + c / 2), (int)(Y + c / 2)) && g[idx((int)(X + c / 2), (int)(Y + c / 2))] >> 4 != p.sobre) continue;
        const int id = matPluma(u + z.rango(-0.06f, 0.06f), q + z.rango(-0.06f, 0.06f)), hueco = p.a[2] < 0.7f;
        for (int b = 0; b < (int)c - hueco; b++)
          for (int a = 0; a < (int)c - hueco; a++)
            if (dentro((int)X + a, (int)Y + b)) g[idx((int)X + a, (int)Y + b)] = nace(id);
        p.px = u, p.py = q;
        continue;
      }
      case ESTRELLA: {  // polígonos estrellados, uno dentro de otro
        const int n = 5 + (int)(p.a[0] * 8), s = 2 + (int)(p.a[1] * (n / 2 - 1)), anillos = 2 + (int)(p.a[2] * 5), por_ = p.n / anillos, l = k / por_;
        const float q = (float)(k % por_) / por_ * n, e = q - (int)q, a = VUELTA * s * (int)q / n, b = VUELTA * s * ((int)q + 1) / n, r = 1 - (float)l / anillos, t_ = l * (p.a[3] - 0.5f);
        x = r * (coseno(a + t_) + (coseno(b + t_) - coseno(a + t_)) * e), y = r * (seno(a + t_) + (seno(b + t_) - seno(a + t_)) * e);
        raya = k % por_ != 0;
        break;
      }
      case CARA: {  // un retrato: contorno, pelo, cejas, ojos, nariz y boca, cada vez de alguien
        const float t_ = f * 9;
        const int q = (int)t_;
        const float e = t_ - q, a = e * VUELTA, an = 0.55f + 0.2f * p.a[0], s = q == 2 || q == 4 || q == 6 ? -1.0f : 1.0f;
        raya = e > 9.5f / p.n;
        if (q == 0) x = an * coseno(a) * (1 - 0.18f * p.a[1] * seno(a)), y = 0.85f * seno(a) + 0.05f;
        else if (q == 1 || q == 2) x = s * (0.24f + 0.1f * coseno(a)), y = -0.12f + (0.05f + 0.05f * p.a[2]) * seno(a);
        else if (q == 3 || q == 4) x = s * 0.24f + 0.03f * coseno(a), y = -0.12f + 0.03f * seno(a);
        else if (q == 5 || q == 6) x = s * (0.12f + 0.24f * e), y = -0.3f - 0.07f * seno(e * 3.14f) * (0.3f + p.a[3]) + (p.a[4] - 0.5f) * 0.2f * e;
        else if (q == 7) x = (e < 0.7f ? e * 0.16f : (1 - e) * 0.37f) * (p.a[5] < 0.5f ? 1 : -1), y = -0.1f + menor(e, 0.7f) * 0.5f;
        else x = -0.2f + 0.4f * e, y = 0.45f + (p.a[6] - 0.5f) * 0.35f * seno(e * 3.14f);
        break;
      }
      case HILBERT: {
        int X = 0, Y = 0, q = k;
        for (int s = 1; s < 32; s *= 2) {
          const int rx = 1 & (q / 2), ry = 1 & (q ^ rx);
          if (!ry) {
            if (rx) X = s - 1 - X, Y = s - 1 - Y;
            const int u = X;
            X = Y, Y = u;
          }
          X += s * rx, Y += s * ry;
          q /= 4;
        }
        x = X / 15.5f - 1, y = Y / 15.5f - 1;
        break;
      }
      default: {  // RAYAS: a mano alzada, que el ruido engorda y afina
        const float a = p.a[0] < 0.4f ? 0 : p.a[0] * 1.57f, q = (f * 2 - 1) * 1.45f, c = coseno(a), s = seno(a);
        for (int m = -40; m <= 40; m++) {
          const float u = m / 40.0f * 1.45f, d = q + (ruido(u * 3 + 8, q * 4 + 8, 3) - 0.5f) * 0.22f * p.a[1];
          x = u * c - d * s, y = u * s + d * c;
          moja(x, y, m > -40, ancho * (0.4f + 1.3f * ruido(u * 2 + 30, q * 2 + 30, 12)), matPluma(x, y));
        }
        continue;
      }
    }
    if (!p.viva) break;
    moja(x, y, raya, ancho, matPluma(x, y));
  }
  // Por dónde va: quien la lleva la sigue con el cuerpo
  p.vaX = entre(p.x0 + p.px * R, 0.0f, w - 1.0f), p.vaY = entre(p.y0 + p.py * R, 0.0f, h - 1.0f);
}

// ---------------------------------------------------------------- AUTOMATA
// Celdas que nacen, siguen o mueren según cuántas vecinas vivas tienen. Va por franjas, unas cuantas
// filas por paso, y guarda en bits cómo estaba la fila de arriba antes de tocarla.
void Motor::pasoAutomata() {
  Automata& a = automata;
  if (!a.vivo || (a.resta > 0 && (a.resta -= 1.0f / TPS) <= 0 && !(a.vivo = false))) return;
  if (!elem[a.que].usado) {
    a.vivo = false;
    return;
  }
  const int L = a.lado, nx = menor(w / L, MAX_CELDAS), ny = h / L;
  auto viva = [&](int i, int j) { return g[idx(i * L + L / 2, j * L + L / 2)] >> 4 == a.que; };
  auto cambia = [&](int i, int j, bool si) {
    for (int y = j * L; y < j * L + L; y++)
      for (int x = i * L; x < i * L + L; x++) {
        u8& c = g[idx(x, y)];
        if (si ? (c >> 4 == a.en || (a.deja && c >> 4 == a.deja)) : c >> 4 == a.que) c = nace(si ? a.que : a.deja);
      }
  };
  if (a.reloj > 0) {
    a.reloj--;
    return;
  }
  if (a.linea) {  // de una dimensión: cada fila es hija de la anterior, como en un telar
    const int j = a.y + 1 >= ny ? 0 : a.y + 1;
    for (int i = 0; i < nx; i++) {
      const int v = viva((i + nx - 1) % nx, a.y) << 2 | viva(i, a.y) << 1 | viva((i + 1) % nx, a.y);
      const bool si = a.nacen >> v & 1;
      for (int y = j * L; y < j * L + L; y++)
        for (int x = i * L; x < i * L + L; x++) {
          u8& c = g[idx(x, y)];
          if (c >> 4 == a.que || c >> 4 == a.en || (a.deja && c >> 4 == a.deja)) c = nace(si ? a.que : a.deja);
        }
    }
    a.y = (i16)j;
    a.reloj = a.cada;
    return;
  }
  auto lee = [&](u8* f, int j) {
    pon(f, 0, MAX_CELDAS / 8);
    for (int i = 0; i < nx; i++)
      if (viva(i, j)) f[i >> 3] |= (u8)(1 << (i & 7));
  };
  auto bit = [&](const u8* f, int i) { return f[(i + nx) % nx >> 3] >> ((i + nx) % nx & 7) & 1; };
  if (a.y == 0) lee(a.primera, 0), lee(a.antes, ny - 1);
  u8 esta[MAX_CELDAS / 8], sigue_[MAX_CELDAS / 8];
  for (int v = mayor(1, ny / mayor(1, (int)a.cada)); v-- && a.y < ny; a.y++) {
    lee(esta, a.y);
    if (a.y + 1 < ny) lee(sigue_, a.y + 1);
    else copia(sigue_, a.primera, sizeof sigue_);
    for (int i = 0; i < nx; i++) {
      const int n = bit(a.antes, i - 1) + bit(a.antes, i) + bit(a.antes, i + 1) + bit(esta, i - 1) + bit(esta, i + 1) + bit(sigue_, i - 1) + bit(sigue_, i) + bit(sigue_, i + 1);
      const bool era = bit(esta, i), es = (era ? a.siguen : a.nacen) >> n & 1;
      if (era != es) cambia(i, a.y, es);
    }
    copia(a.antes, esta, sizeof esta);
  }
  if (a.y >= ny) a.y = 0;
}

}  // namespace demiurgo
