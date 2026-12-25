// Demiurgo · motor.cpp — la materia: átomos que caen, fluyen, flotan y reaccionan.
#include "motor.h"

namespace demiurgo {

// Vecinos en orden de giro: 0=E 1=SE 2=S 3=SO 4=O 5=NO 6=N 7=NE. "Abajo" es 2.
static const i8 DX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
static const i8 DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};

bool Motor::iniciar(int ancho, int alto, int maxParticulas, Reserva reserva) {
  w = ancho;
  h = alto;
  S = (w + 8 + 3) & ~3;  // 4 átomos de margen a cada lado: filas alineadas a 32 bits
  nbx = (w + LADO - 1) / LADO;
  nby = (h + LADO - 1) / LADO;
  nb = nbx * nby;
  nfx = (w + LADO_F - 1) / LADO_F;
  nfy = (h + LADO_F - 1) / LADO_F;
  nf = nfx * nfy;
  ncx = (w + LADO_C - 1) / LADO_C;
  ncy = (h + LADO_C - 1) / LADO_C;
  maxPart = maxParticulas;
  for (int k = 0; k < 8; k++) desp[k] = DX[k] + DY[k] * S;

  bool ok = true;
  bytesUsados = 0;
  auto pide = [&](size_t n) -> void* {
    n = (n + 7) & ~(size_t)7;
    void* p = reserva(n);
    if (!p) ok = false;
    else pon(p, 0, n);
    bytesUsados += (int)n;
    return p;
  };
  const int celdas = S * (h + 2);
  g = (u8*)pide(celdas + 8);  // lo primero: es el bloque más grande
  palabrasMov = (celdas + 31) / 32;
  mov = (u32*)pide(palabrasMov * 4);
  T = (float*)pide(nb * 4);
  tAc = (float*)pide(nb * 4);
  ac = (u16*)pide(nb * 6);
  luz = (u16*)pide(nb * 6);
  cieloA = (u8*)pide(nb);
  opaco = (u8*)pide(nb);
  gAng = (u8*)pide(nb);
  vAng = (u8*)pide(nb);
  vMag = (u8*)pide(nb);
  ux = (float*)pide(nf * 4);
  uy = (float*)pide(nf * 4);
  pres = (float*)pide(nf * 4);
  aux = (float*)pide(nf * 4);
  auy = (float*)pide(nf * 4);
  fx = (float*)pide(nf * 4);
  fy = (float*)pide(nf * 4);
  part = (Part*)pide(maxPart * sizeof(Part));
  sigue = (u16*)pide(maxPart * 2);
  cabeza = (u16*)pide(ncx * ncy * 2);
  alturas = (i16*)pide(w * 2);
  filaL = (int*)pide((nbx + 2) * 6 * sizeof(int));
  if (!ok) return false;

  for (int k = 0; k < nPart; k++) part[k].esp = NADIE;
  nPart = 0;
  borraTodo();
  // El primer fotograma ya tiene el cielo puesto, sin fundido.
  copia(cielo, cieloMeta, sizeof cielo);
  ambiente = ambienteMeta;
  return true;
}

void Motor::ponHora(int h_, int m, int s) {
  hh = entre(h_, 0, 23);
  mm = entre(m, 0, 59);
  ss = entre(s, 0, 59);
  relojAc = 0;
  conHora = true;
}

void Motor::toque(int x, int y, bool pulsado) {
  x = entre(x, 0, w - 1);
  y = entre(y, 0, h - 1);
  if (pulsado) {
    if (!dedoAbajo) {
      dedoPX = x;
      dedoPY = y;
      toqueX = x * 100.0f / w;
      toqueY = y * 100.0f / h;
      // ¿Está contestando a una pregunta?
      if (nOpcion > 0) {
        const int alto_ = mayor(22, h / 8), y1 = h - 6, y0 = y1 - alto_;
        if (y >= y0 - 6) {
          int k = entre(x * nOpcion / w, 0, nOpcion - 1);
          emite(E_RESPUESTA, opcion[k]);
          nOpcion = 0;
          pregunta[0] = 0;
          preguntaT = 0;
          // Una respuesta también es un toque para los reflejos del universo.
        }
      } else {
        char b[24];
        int n = 0;
        auto num = [&](int v) {
          if (v >= 100) b[n++] = '1', v -= 100, b[n++] = '0' + v / 10, b[n++] = '0' + v % 10;
          else {
            if (v >= 10) b[n++] = '0' + v / 10;
            b[n++] = '0' + v % 10;
          }
        };
        num(entre((int)toqueX, 0, 100));
        b[n++] = ' ';
        num(entre((int)toqueY, 0, 100));
        b[n] = 0;
        emite(E_TOQUE, b);
      }
      for (int i = 0; i < MAX_REGLA; i++)
        if (regla[i].tipo == R_TOQUE && t - regla[i].cuando > 0.25f) {
          regla[i].cuando = t;
          regla[i].antes = true;  // se ejecuta en el próximo paso
        }
    }
    dedoX = x;
    dedoY = y;
    toqueX = x * 100.0f / w;
    toqueY = y * 100.0f / h;
    dedoTick = nTick;
  }
  dedoAbajo = pulsado;
}

// ---------------------------------------------------------------- un paso de universo
void Motor::tick() {
  nTick++;
  t += 1.0f / TPS;
  relojAc += 1.0f / TPS;
  if (conHora && relojAc >= 1) {
    relojAc -= 1;
    if (++ss > 59) {
      ss = 0;
      if (++mm > 59) {
        mm = 0;
        hh = (hh + 1) % 24;
      }
    }
  }

  if (disolucion > 0) {  // el universo anterior se deshace en polvo
    const u32 umbral = 0xFFFFFFFFu / (u32)(1 + disolucion);
    for (int y = 0; y < h; y++) {
      u8* f = g + idx(0, y);
      for (int x = 0; x < w; x++)
        if (f[x] && azar.sig() < umbral) f[x] = 0;
    }
    ambienteMeta = 1;
    if (--disolucion == 0) nuevoUniverso();
  } else {
    pasoCola();
    pasoReglas();
  }

  pasoDedo();
  pasoEmisores();
  pasoMateria();
  pasoCriaturas();
  pasoCalor();
  pasoAire();
  pasoLuz();
  censa();
  if ((nTick & 3) == 0) pasoCielo();
  calculaLut();
  if (nTick % TPS == 0) latido();

  // transiciones suaves de ambiente
  ambiente += (ambienteMeta - ambiente) * 0.06f;
  for (int i = 0; i < 3; i++)
    for (int c = 0; c < 3; c++) cielo[i][c] += (cieloMeta[i][c] - cielo[i][c]) * 0.06f;
  for (int c = 0; c < 3; c++) destello[c] *= 0.82f;
  if (temblor > 0) {
    temblor -= 1.0f / TPS;
    int a = 1 + (int)(temblorFuerza * 0.3f);
    sacudeX = entre(azar.hasta(2 * a + 1) - a, -3, 3);
    if (temblor <= 0) sacudeX = 0;
  }
  if (narraT > 0) {
    narraT -= 1.0f / TPS;
    if (narraN < 400) narraN++;
    if (narraT <= 0) narra[0] = 0;
  }
  if (tituloT > 0) {
    tituloT -= 1.0f / TPS;
    tituloE += 1.0f / TPS;
    if (tituloT <= 0) titulo[0] = 0;
  }
  if (preguntaT > 0) {
    preguntaT -= 1.0f / TPS;
    if (preguntaT <= 0) {
      nOpcion = 0;
      pregunta[0] = 0;
    }
  }
}

// ---------------------------------------------------------------- materia
// Recorre la pantalla de forma que lo que cae encuentre su sitio ya libre: en
// gravedad normal de abajo arriba; en un planeta, del centro hacia fuera.
void Motor::pasoMateria() {
  pon(mov, 0, palabrasMov * 4);
  const bool lado = azar.sig() >> 31;

  if (temblor > 0) {  // un terremoto levanta polvo y líquidos
    const int golpes = (int)(w * h * 0.004f * temblorFuerza);
    for (int k = 0; k < golpes; k++) {
      int x = azar.hasta(w), y = azar.hasta(h), i = idx(x, y);
      u8 c = g[i];
      if (c < 16 || elem[c >> 4].tipo == SOLIDO || elem[c >> 4].tipo == GAS) continue;
      int j = i + desp[((bAng >> 5) + 4 + azar.hasta(3) - 1) & 7];
      if (g[j] == 0) g[j] = c, g[i] = 0;
    }
  }

  if (modoG == G_CENTRO || modoG == G_FUERA) {
    const int cx = entre((int)gcx, 0, w - 1), cy = entre((int)gcy, 0, h - 1);
    const bool haciaCentro = modoG == G_CENTRO;
    auto fila = [&](int y) {
      if (haciaCentro) {
        tramo(y, cx, 0);
        if (cx + 1 < w) tramo(y, cx + 1, w - 1);
      } else {
        tramo(y, 0, cx);
        if (cx + 1 < w) tramo(y, w - 1, cx + 1);
      }
    };
    if (haciaCentro) {
      for (int y = cy; y >= 0; y--) fila(y);
      for (int y = cy + 1; y < h; y++) fila(y);
    } else {
      for (int y = 0; y <= cy; y++) fila(y);
      for (int y = h - 1; y > cy; y--) fila(y);
    }
    return;
  }
  const float sy = seno(gAngulo * 0.0245437f), sx = coseno(gAngulo * 0.0245437f);
  const bool sube = modoG == G_CERO ? lado : sy < -0.2f || (sy < 0.2f && lado);
  for (int k = 0; k < h; k++) {
    const int y = sube ? k : h - 1 - k;
    bool aIzq = sx > 0.2f ? true : sx < -0.2f ? false : (bool)((k ^ (int)nTick) & 1);
    if (aIzq) tramo(y, w - 1, 0);
    else tramo(y, 0, w - 1);
  }
}

CALIENTE void Motor::tramo(int y, int xa, int xb) {
  const int paso = xa <= xb ? 1 : -1;
  int n = (xb - xa) * paso + 1, x = xa, i = idx(xa, y);
  const int filaB = (y >> 3) * nbx;
  while (n > 0) {
    int m = paso > 0 ? 8 - (x & 7) : (x & 7) + 1;
    if (m > n) m = n;
    if (m == 8) {  // ocho vacíos seguidos: siguiente bloque
      const u32a* p = (const u32a*)(g + (paso > 0 ? i : i - 7));
      if (!(p[0] | p[1])) {
        x += 8 * paso;
        i += 8 * paso;
        n -= 8;
        continue;
      }
    }
    bi = filaB + (x >> 3);
    bAng = gAng[bi];
    bVAng = vAng[bi];
    bVMag = vMag[bi];
    for (int k = 0; k < m; k++, i += paso) {
      const u8 c = g[i];
      if (c > 15 && elem[c >> 4].activo) celda(i, c);
    }
    x += m * paso;
    n -= m;
  }
}

bool Motor::alBorde(int i, int j, u8 c) {
  if (borde == ABIERTO) {
    g[i] = 0;
    return true;
  }
  if (borde != ENVUELVE) return false;
  int y = j / S - 1, x = j % S - 4;
  if (x < 0) x += w;
  else if (x >= w) x -= w;
  if (y < 0) y += h;
  else if (y >= h) y -= h;
  if (!dentro(x, y)) return false;
  int q = idx(x, y);
  if (g[q]) return false;
  g[q] = c;
  g[i] = 0;
  marca(q);
  return true;
}

// Aplica la ley (elemento, vecino) si toca. i es el átomo, j su vecino en la dirección k.
bool Motor::reacciona(int i, u8 id, int j, u8 v, int k) {
  const Reac& R = reac[id][v >> 4];
  if (R.dir) {
    int rel = (k - ((bAng + 16) >> 5) + 8) & 7;  // 0 = abajo, 4 = arriba
    if (!(R.dir >> rel & 1)) return false;
  }
  if (R.max) {
    int n = 0;
    for (int q = 0; q < 8; q++) n += (g[j + desp[q]] >> 4) == id;
    if (n > R.max) return false;
  }
  if (R.a != id) g[i] = nace(R.a);
  if (R.b != (v >> 4)) {
    u8 nuevo = nace(R.b);
    if (nuevo && elem[nuevo >> 4].pulso) nuevo |= 15;  // lo recién encendido nace excitado
    g[j] = nuevo;
  }
  marca(i);
  marca(j);
  cambios++;
  return true;
}

CALIENTE inline void Motor::celda(int i, u8 c) {
  const u8 id = c >> 4;
  const Elem& e = elem[id];

  // Emisiones: cuentan aunque el átomo ya se haya movido en este paso.
  if (e.luz) {
    int L = e.luz;
    if (e.vidaP || e.pulso) L = L * ((c & 15) + 1) >> 4;
    u16* a = ac + bi * 3;
    a[0] = (u16)menor(65535, a[0] + (e.lr * L >> 2));
    a[1] = (u16)menor(65535, a[1] + (e.lg * L >> 2));
    a[2] = (u16)menor(65535, a[2] + (e.lb * L >> 2));
  }
  if (e.conTemp) tAc[bi] += (float)e.temp - T[bi];
  if (movido(i)) return;

  const u32 r = azar.sig();

  // El tiempo gasta la energía.
  if (e.vidaP && (r >> 16) < e.vidaP) {
    int en = (c & 15) - e.vidaN;
    if (en < 0) {
      g[i] = nace(e.muere);
      marca(i);
      return;
    }
    g[i] = c = (u8)(id << 4 | en);
  }

  // Medios excitables: neuronas, tejidos, circuitos.
  if (e.pulso) {
    if (c & 15) {
      if ((r & 15) < e.pulso) g[i] = c = c - 1;
    } else {
      for (int q = 0; q < 2; q++) {
        int j = i + desp[(r >> (6 + 3 * q)) & 7];
        u8 v = g[j];
        if ((v >> 4) == id && (v & 15) > 11 && !movido(j)) {
          g[i] = c = (u8)(id << 4 | 15);
          marca(i);
          cambios++;
          break;
        }
      }
    }
  }

  // Química: mira a un vecino al azar.
  {
    const int k = (r >> 6) & 7;
    const int j = i + desp[k];
    const u8 v = g[j];
    if (v != BORDE) {
      const Reac& R = reac[id][v >> 4];
      if (R.prob && (azar.sig() >> 16) < R.prob && !movido(j) && reacciona(i, id, j, v, k)) return;
    }
  }

  // Cambios de estado. Se lee la temperatura de un bloque elegido con un pequeño
  // salto al azar: equivale a interpolarla y evita fronteras cuadradas.
  if ((e.calorEn != NADIE || e.frioEn != NADIE) && (r >> 9 & (e.conTemp ? 63u : 7u)) == 0) {
    const int fila = i / S - 1, col = i % S - 4;
    int by = entre((fila + (int)(r >> 13 & 7) - 3) >> 3, 0, nby - 1);
    int bx = entre((col + (int)(r >> 17 & 7) - 3) >> 3, 0, nbx - 1);
    float q = T[by * nbx + bx];
    if (e.calorEn != NADIE && q > e.calorA) {
      if (azar.real() * 60.0f < q - e.calorA + 4) {
        g[i] = nace(e.calorEn);
        marca(i);
        cambios++;
        return;
      }
    } else if (e.frioEn != NADIE && q < e.frioA) {
      if (azar.real() * 30.0f < e.frioA - q + 2) {
        g[i] = nace(e.frioEn);
        marca(i);
        cambios++;
        return;
      }
    }
  }

  if (e.tipo == SOLIDO) return;
  if (e.espesa && (azar.sig() >> 24) < e.espesa) return;

  // --- gas: viento, flotación y difusión se reparten el movimiento
  if (e.tipo == GAS) {
    const int flota = ((int)AIRE_DENS - e.dens) * 10;     // >0 sube
    const int empuje = modoG == G_CERO ? 0 : (flota < 0 ? -flota : flota);
    const int suma = bVMag * 3 + empuje + 34;
    int tiro = (int)((r >> 9 & 0xFFF) * (u32)suma >> 12), k;
    if (tiro < bVMag * 3) k = ((bVAng + (r & 31)) >> 5) & 7;
    else if (tiro < bVMag * 3 + empuje) {
      k = ((bAng + (r & 31)) >> 5) + (flota > 0 ? 4 : 0);
      if ((r >> 21 & 3) == 0) k += (r >> 23 & 1) ? 1 : -1;
      k &= 7;
    } else k = r >> 24 & 7;
    int pasos = 1 + (bVMag > 40) + (bVMag > 80), j = i;
    while (pasos-- && g[j + desp[k]] == 0) j += desp[k];
    if (j != i) {
      g[j] = c;
      g[i] = 0;
      marca(j);
      return;
    }
    j = i + desp[k];
    const u8 v = g[j];
    if (v == BORDE) {
      alBorde(i, j, c);
      return;
    }
    if (movido(j)) return;
    const Elem& o = elem[v >> 4];
    // Burbujas: un gas atraviesa líquidos y polvo; dos gases se mezclan.
    if ((o.tipo == GAS && (v >> 4) != id) || (o.tipo == LIQUIDO && (r >> 27 & 1)) || (o.tipo == POLVO && (r >> 27) < 3)) {
      g[j] = c;
      g[i] = v;
      marca(j);
      marca(i);
    }
    return;
  }

  // --- viento sobre polvo y líquidos: mueve más lo ligero
  if (bVMag > 6 && (r >> 24) * (u32)e.dens < (u32)bVMag * 55u) {
    const int d = desp[((bVAng + (r & 31)) >> 5) & 7];
    if (g[i + d] == 0) {
      g[i + d] = c;
      g[i] = 0;
      marca(i + d);
      cambios++;
      return;
    }
  }
  if (modoG == G_CERO || (gLenta && (azar.sig() >> 24) < gLenta)) return;

  // --- caída
  const int k = ((bAng + (int)(r & 31)) >> 5) & 7;
  const int d = desp[k];
  u8 v = g[i + d];
  if (v == 0) {
    int j = i + d, pasos = e.cae - 1 + gExtra;
    while (pasos-- > 0 && g[j + d] == 0) j += d;
    g[j] = c;
    g[i] = 0;
    marca(j);
    cambios++;
    return;
  }
  if (v == BORDE) {
    if (borde != CERRADO && alBorde(i, i + d, c)) return;
  } else if (v > 15) {  // hundirse en algo más ligero
    const Elem& o = elem[v >> 4];
    if (o.tipo != SOLIDO && o.dens < e.dens && !movido(i + d)) {
      if (o.tipo == GAS || (int)(r >> 24 & 63) < e.dens - o.dens + 6) {
        g[i + d] = c;
        g[i] = v;
        marca(i + d);
        marca(i);
        cambios++;
        return;
      }
      return;
    }
  }

  // --- resbalar en diagonal
  int s = (r >> 5 & 1) ? 1 : -1;
  if (e.tipo == LIQUIDO || (r >> 9 & 255) < e.resbala) {
    for (int q = 0; q < 2; q++, s = -s) {
      const int dd = desp[(k + s) & 7];
      v = g[i + dd];
      if (v == 0) {
        g[i + dd] = c;
        g[i] = 0;
        marca(i + dd);
        cambios++;
        return;
      }
      if (v > 15 && !movido(i + dd)) {
        const Elem& o = elem[v >> 4];
        if (o.tipo != SOLIDO && o.dens < e.dens && (o.tipo == GAS || (r >> 17 & 7) == 0)) {
          g[i + dd] = c;
          g[i] = v;
          marca(i + dd);
          marca(i);
          cambios++;
          return;
        }
      }
    }
  }
  if (e.tipo != LIQUIDO) return;

  // --- extenderse: corre hacia un lado hasta topar o encontrar por dónde caer
  const int dl = desp[(k + 2 * s) & 7];
  int j = i;
  for (int q = 0; q < e.fluye; q++) {
    if (g[j + dl] != 0) break;
    j += dl;
    if (g[j + d] == 0) break;
  }
  if (j != i) {
    g[j] = c;
    g[i] = 0;
    marca(j);
    return;
  }
  v = g[i + dl];
  if (v == BORDE) {
    if (borde != CERRADO) alBorde(i, i + dl, c);
  } else if (v > 15 && (r >> 27) == 0 && !movido(i + dl)) {
    // dos líquidos distintos se cruzan despacio por los lados
    const Elem& o = elem[v >> 4];
    if (o.tipo == LIQUIDO && o.dens != e.dens) {
      g[i + dl] = c;
      g[i] = v;
      marca(i + dl);
    }
  }
}

// ---------------------------------------------------------------- censo
// Cuenta la materia por franjas (una octava parte por paso) y de paso mide lo
// opaco que es cada bloque para la luz.
void Motor::censa() {
  const int porPaso = (nby + 7) / 8;
  for (int q = 0; q < porPaso; q++) {
    if (censoFila == 0) pon(censo, 0, sizeof censo);
    const int by = censoFila, ya = by * LADO, yb = menor(h, ya + LADO);
    for (int bx = 0; bx < nbx; bx++) {
      const int xa = bx * LADO, xb = menor(w, xa + LADO);
      int op = 0;
      for (int y = ya; y < yb; y++) {
        const u8* f = g + idx(xa, y);
        for (int x = xa; x < xb; x++, f++) {
          const int id = *f >> 4;
          if (!id) continue;
          censo[id]++;
          op += (mascDensos >> id & 1) ? ((mascLiquidos >> id & 1) ? 1 : 4) : 0;
        }
      }
      opaco[by * nbx + bx] = (u8)menor(255, op);
    }
    if (++censoFila >= nby) {
      censoFila = 0;
      const float k = 100.0f / (float)(w * h);
      u32 suma = 0;
      for (int id = 1; id < MAX_ELEM; id++) {
        sig.pct[id] = (float)censo[id] * k;
        suma += censo[id];
      }
      sig.pct[0] = 100.0f - (float)suma * k;
      break;
    }
  }
}

// Una vez por segundo: constantes vitales.
void Motor::latido() {
  const float porPaso = (float)cambios / TPS;
  cambios = 0;
  float materia = (100.0f - sig.pct[0]) * 0.01f * (float)(w * h);
  float v = materia > 1 ? porPaso * 100.0f / (materia + 200) : 0;
  cambioSuave += (menor(v, 100.0f) - cambioSuave) * 0.5f;
  sig.cambio = cambioSuave;

  float H = 0;
  for (int id = 0; id < MAX_ELEM; id++) {
    float p = sig.pct[id] * 0.01f;
    if (p > 0.0005f) H -= p * logBase2(p);
  }
  sig.variedad = menor(100.0f, H * 40.0f);

  float s = 0;
  for (int b = 0; b < nb; b++) s += T[b];
  sig.calor = s / nb;

  int n[MAX_ESP] = {0}, vivos = 0;
  for (int i = 0; i < nPart; i++)
    if (part[i].esp < MAX_ESP) n[part[i].esp]++, vivos++;
  for (int k = 0; k < MAX_ESP; k++) sig.pct[MAX_ELEM + k] = (float)n[k];
  sig.vivos = vivos;
  sig.quieto = sig.cambio < 0.25f && vivos == 0 ? sig.quieto + 1 : 0;
}

void Motor::colorElem(int i, u8* rgb) const {
  const Elem& e = elem[i];
  const int k = e.nCol > 1 ? e.nCol - 1 : 0;
  for (int c = 0; c < 3; c++) rgb[c] = i ? (u8)((e.col[0][c] + e.col[k][c]) / 2) : (u8)cielo[1][c];
}

bool Motor::siguienteEvento(Evento& e) {
  if (evIni == evFin) return false;
  e = evento[evIni];
  evIni = (evIni + 1) % 8;
  return true;
}

void Motor::emite(TipoEvento tipo, const char* texto) {
  int sig_ = (evFin + 1) % 8;
  if (sig_ == evIni) evIni = (evIni + 1) % 8;  // lleno: se pierde el más viejo
  evento[evFin].tipo = tipo;
  copiaTexto(evento[evFin].texto, texto, sizeof evento[evFin].texto);
  evFin = sig_;
}

}  // namespace demiurgo
