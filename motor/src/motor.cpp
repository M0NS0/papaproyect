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
  for (int k = 0; k < 13; k++) giros[k] = desp[(k + 6) & 7];

  bool ok = true;
  bytesUsados = 0;
  auto pide = [&](size_t n, bool enteros = false) -> void* {
    n = (n + 7) & ~(size_t)7;
    void* p = reserva(n, enteros);
    if (!p) ok = false;
    else pon(p, 0, n);
    bytesUsados += (int)n;
    return p;
  };
  const int celdas = S * (h + 2);
  g = (u8*)pide(celdas + 8);  // lo primero: es el bloque más grande
  mascMov = 1023;
  while (mascMov < 25 * S) mascMov = mascMov * 2 + 1;
  mov = (u32*)pide((mascMov + 1) / 8, true);
  T = (Flot*)pide(nb * 4, true);
  ac = (u16*)pide(nb * 6);
  luz = (u8*)pide(nb * 3);
  cieloA = (u8*)pide(nb);
  opaco = (u8*)pide(nb);
  gAng = (u8*)pide(nb);
  vAng = (u8*)pide(nb);
  vMag = (u8*)pide(nb);
  ux = (Flot*)pide(nf * 4, true);
  uy = (Flot*)pide(nf * 4, true);
  pres = (Flot*)pide(nf * 4, true);
  aux = (Flot*)pide(nf * 4, true);
  auy = (Flot*)pide(nf * 4, true);
  fx = (Flot*)pide(nf * 4, true);
  fy = (Flot*)pide(nf * 4, true);
  part = (Part*)pide(maxPart * sizeof(Part), true);
  sigue = (u16*)pide(maxPart * 2);
  cabeza = (u16*)pide(ncx * ncy * 2);
  alturas = (i16*)pide(w * 2);
  filaL = (int*)pide((nbx + 2) * 7 * sizeof(int));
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
      quietoT = 0;
      toqueX = x * 100.0f / w;
      toqueY = y * 100.0f / h;
      // ¿Está contestando a una pregunta?
      if (nOpcion > 0) {
        int ya, yb, corte[4], k = 0;
        const int n_ = botonera(ya, yb, corte);
        if (y >= ya - 6) {
          while (k < n_ - 1 && x >= corte[k + 1]) k++;
          char b[sizeof(Evento::texto)];  // "opción|pregunta"
          copiaTexto(b, opcion[k], sizeof b);
          int n = largo(b);
          b[n++] = '|';
          copiaTexto(b + n, pregunta, (int)sizeof b - n);
          emite(E_RESPUESTA, b);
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

  pasoCorazon();
  pasoDedo();
  pasoEmisores();
  pasoAutomata();
  pasoPresion();
  pasoMateria();
  pasoCriaturas();
  pasoPiezas();
  pasoHabitante();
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
  chispa += ((pensando ? 1.0f : 0.0f) - chispa) * 0.12f;
  if (chispa > 0.01f) chispaS += 0.4f / TPS;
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
  pon(mov, 0, (mascMov + 1) / 8);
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
    auto fila = [&](int y, int s) {
      limpiaMov(y + 8 * s);
      if (haciaCentro) {
        tramo(y, cx, 0);
        if (cx + 1 < w) tramo(y, cx + 1, w - 1);
      } else {
        tramo(y, 0, cx);
        if (cx + 1 < w) tramo(y, w - 1, cx + 1);
      }
    };
    if (haciaCentro) {
      for (int y = cy; y >= 0; y--) fila(y, -1);
      for (int y = cy + 1; y < h; y++) fila(y, 1);
    } else {
      for (int y = 0; y <= cy; y++) fila(y, 1);
      for (int y = h - 1; y > cy; y--) fila(y, -1);
    }
    return;
  }
  const float sy = seno(gAngulo * 0.0245437f), sx = coseno(gAngulo * 0.0245437f);
  const bool sube = modoG == G_CERO ? lado : sy < -0.2f || (sy < 0.2f && lado);
  for (int k = 0; k < h; k++) {
    const int y = sube ? k : h - 1 - k;
    limpiaMov(sube ? y + 8 : y - 8);
    bool aIzq = sx > 0.2f ? true : sx < -0.2f ? false : (bool)((k ^ (int)nTick) & 1);
    if (aIzq) tramo(y, w - 1, 0);
    else tramo(y, 0, w - 1);
  }
}

// Ocho átomos rodeados de lo mismo no pueden moverse: su luz, su calor, su vida, sus
// latidos y sus cambios de estado se resuelven de una vez.
CALIENTE void Motor::interior(u8* q, const Elem& e, int b) {
  constexpr u32 BAJOS = 0x0F0F0F0Fu, UNOS = 0x01010101u;
  u32a* const p = (u32a*)q;
  const int i = (int)(q - g);
  if (e.pulso) {
    // Lo excitado se apaga poco a poco (cuatro células por cuenta)...
    const u32 a = p[0], c = p[1], k = (16u - e.pulso) * UNOS;
    u32 r = azar.sig();
    if ((a | c) & BAJOS) {
      p[0] = a - (~((r & BAJOS) + k) >> 4 & ((a & BAJOS) + BAJOS) >> 4 & UNOS);
      p[1] = c - (~((r >> 4 & BAJOS) + k) >> 4 & ((c & BAJOS) + BAJOS) >> 4 & UNOS);
    }
    // ...y lo que está en reposo se contagia, si hay alguien encendido cerca.
    auto vivo = [](u32 v) { return v & v << 1 & 0x08080808u; };  // bytes con energía > 11
    const u32a *u = (const u32a*)(q - S), *d = (const u32a*)(q + S);
    const u32 l1 = (u32)q[-1] | (u32)q[8] << 8 | (u32)q[-1 - S] << 16 | (u32)q[8 - S] << 24, l2 = (u32)q[S - 1] | (u32)q[S + 8] << 8;
    if (vivo(a) | vivo(c) | vivo(u[0]) | vivo(u[1]) | vivo(d[0]) | vivo(d[1]) | vivo(l1) | vivo(l2)) {
      for (int n = 0; n < 8; n++) {
        if (!(n & 3)) r = azar.sig();
        if (q[n] & 15) continue;
        for (int z = 0; z < 2; z++, r >>= 3) {
          const int dd = desp[r & 7];
          if ((q[n + dd] & 12) == 12 && !movido(i + n + dd)) {
            q[n] |= 15;
            marca(i + n);
            cambios++;
            break;
          }
        }
      }
    }
  }
  if (e.luz) {
    int L = e.luz * 8;
    if (e.vidaP || e.pulso) L = e.luz * ((int)(((p[0] & BAJOS) + (p[1] & BAJOS)) * UNOS >> 24) + 8) >> 4;
    u16* a = ac + b * 3;
    a[0] = (u16)menor(65535, a[0] + (e.lr * L >> 1));
    a[1] = (u16)menor(65535, a[1] + (e.lg * L >> 1));
    a[2] = (u16)menor(65535, a[2] + (e.lb * L >> 1));
  }
  if (e.conTemp) T[b] += ((float)e.temp - T[b]) * 0.04f;
  if (e.vidaP) {  // en promedio envejecen tantos como si se sorteara uno a uno
    u32 r = azar.sig();
    for (int n = (int)((e.vidaP * 8u + (r >> 16)) >> 16); n > 0; n--, r = r >> 3 | r << 29) {
      const int k = r & 7;
      if ((q[k] & 15) >= e.vidaN) q[k] = (u8)(q[k] - e.vidaN);
      else if ((q[k] >> 4) && &elem[q[k] >> 4] == &e) q[k] = nace(e.muere);
    }
  }
  if (e.cambia && ((e.calorEn != NADIE && T[b] > e.calorA - 15) || (e.frioEn != NADIE && T[b] < e.frioA + 15))) {
    const u32 r = azar.sig();
    if (!e.conTemp || !(r & 0x700)) {
      u8* z = q + (r & 7);
      if (&elem[*z >> 4] == &e) cambiaEstado(z, r);
    }
  }
}

// Se lee la temperatura de un bloque elegido con un pequeño salto al azar: equivale
// a interpolarla y evita fronteras cuadradas.
bool Motor::cambiaEstado(u8* p, u32 r) {
  const Elem& e = elem[*p >> 4];
  const int i = (int)(p - g), fila = i / S - 1, col = i % S - 4;
  const int by = entre((fila + (int)(r >> 13 & 7) - 3) >> 3, 0, nby - 1);
  const int bx = entre((col + (int)(r >> 17 & 7) - 3) >> 3, 0, nbx - 1);
  const float q = T[by * nbx + bx];
  int en = NADIE;
  if (e.calorEn != NADIE && q > e.calorA) {
    if (azar.real() * 60.0f < q - e.calorA + 4) en = e.calorEn;
  } else if (e.frioEn != NADIE && q < e.frioA) {
    if (azar.real() * 30.0f < e.frioA - q + 2) en = e.frioEn;
  }
  if (en == NADIE) return false;
  const bool sube = en == e.calorEn && q > e.calorA;
  *p = nace(en);
  // Fundirse roba calor y helarse lo devuelve (80 °C por gramo, como el agua): el
  // hielo se deshace de fuera adentro y un lago se hiela desde la orilla.
  if (!elem[*p >> 4].conTemp) T[by * nbx + bx] += sube ? -1.25f : 1.25f;
  marca(i);
  cambios++;
  return true;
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
  const Reac* R = &reac[id][v >> 4];
  if (R->max > 15) {  // la pareja tiene varias: se echa a suertes, según la probabilidad de cada una
    u32 suma = 0;
    for (int q = R->max >> 4; q; q = otras[q - 1].max >> 4) suma += otras[q - 1].prob;
    u32 pica = (u32)((u64)azar.sig() * suma >> 32);
    for (int q = R->max >> 4; q; q = otras[q - 1].max >> 4) {
      R = &otras[q - 1];
      if (pica < R->prob) break;
      pica -= R->prob;
    }
  }
  if (R->dir) {
    int rel = (k - ((bAng + 16) >> 5) + 8) & 7;  // 0 = abajo, 4 = arriba
    if (!(R->dir >> rel & 1)) return false;
  }
  if (R->max & 15) {
    int n = 0;
    for (int q = 0; q < 8; q++) n += (g[j + desp[q]] >> 4) == id;
    if (n > (R->max & 15)) return false;
  }
  if (R->a != id) g[i] = nace(R->a);
  if (R->b != (v >> 4)) {
    u8 nuevo = nace(R->b);
    if (nuevo && elem[nuevo >> 4].pulso) nuevo |= 15;  // lo recién encendido nace excitado
    g[j] = nuevo;
  }
  marca(i);
  marca(j);
  cambios++;
  return true;
}

// Lo que no cambia en toda la fila, a mano: escribir un átomo no obliga a releerlo.
struct Motor::Fila {
  u32* const mov;
  const int masc;
  u8* const g;
  const int* const giros;  // giros[k] es el vecino k, con k de -2 a 10
  const bool aire;         // hay viento, o la gravedad es débil o nula: hay que mirarlo átomo a átomo
  bool movido(int i) const { return mov[(i & masc) >> 5] >> (i & 31) & 1; }
  void marca(int i) const { mov[(i & masc) >> 5] |= 1u << (i & 31); }
};

inline __attribute__((always_inline)) void Motor::celda(const Fila& z_, u8* p, u8 c, const Elem& e) {
  const int i = (int)(p - z_.g);
  if (z_.movido(i)) return;
  const u32 r = azar.sig();
  auto movido = [&](int q) { return z_.movido(q); };
  auto marca = [&](int q) { z_.marca(q); };

  if (e.raro & ~RARO_BRILLA) {
    if (e.raro & RARO_VIVE) {
      if (e.vidaP && (r >> 16) < e.vidaP) {  // el tiempo gasta la energía
        if ((c & 15) < e.vidaN) {
          *p = nace(e.muere);
          marca(i);
          return;
        }
        *p = c = (u8)(c - e.vidaN);
      }
      if (e.pulso) {  // medios excitables: neuronas, tejidos, circuitos
        if (c & 15) {
          if ((r & 15) < e.pulso) *p = c = c - 1;
        } else {
          for (int q = 0; q < 2; q++) {
            const int d = desp[(r >> (6 + 3 * q)) & 7];
            const u8 v = p[d];
            if ((v ^ c) < 16 && (v & 15) > 11 && !movido(i + d)) {
              *p = c = (u8)(c | 15);
              marca(i);
              cambios++;
              break;
            }
          }
        }
      }
    }
    if (e.raro & RARO_REACCIONA) {  // química: mira a un vecino al azar
      const int k = (r >> 6) & 7, d = desp[k];
      const u8 v = p[d];
      if ((e.quimica >> (v >> 4) & 1) && v != BORDE) {
        if ((azar.sig() >> 16) < reac[c >> 4][v >> 4].prob && !movido(i + d) && reacciona(i, c >> 4, i + d, v, k)) return;
      }
    }
    if ((e.raro & RARO_CAMBIA) && (r >> 9 & (e.conTemp ? 63u : 7u)) == 0 && cambiaEstado(p, r)) return;
    if (e.raro & RARO_SOLIDO) return;
    if ((e.raro & RARO_ESPESO) && (azar.sig() >> 24) < e.espesa) return;
  }

  // --- gas: viento, flotación y difusión se reparten el movimiento. En cada paso se
  // mueve la mitad (en damero), el doble de lejos: igual de vivo por la mitad de cálculo.
  if (e.tipo == GAS) {
    if ((i ^ bPar) & 1) return;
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
    const int d = desp[k];
    u8* z = p + d;
    if (*z == 0) {
      int pasos = 1 + (bVMag > 30) + (bVMag > 55) + (bVMag > 90);
      while (pasos-- && z[d] == 0) z += d;
      *z = c;
      *p = 0;
      marca((int)(z - g));
      return;
    }
    const u8 v = *z;
    if (v == BORDE) {
      alBorde(i, i + d, c);
      return;
    }
    if (movido(i + d)) return;
    const Elem& o = elem[v >> 4];
    // Burbujas: un gas atraviesa líquidos y polvo; dos gases se mezclan.
    if ((o.tipo == GAS && (v ^ c) > 15) || (o.tipo == LIQUIDO) || (o.tipo == POLVO && (r >> 27) < 6)) {
      *z = c;
      *p = v;
      marca(i + d);
      marca(i);
    }
    return;
  }

  if (z_.aire) {  // --- viento sobre polvo y líquidos: mueve más lo ligero
    if (bVMag > 6 && (r >> 24) * (u32)e.dens < (u32)bVMag * 55u) {
      const int d = desp[((bVAng + (r & 31)) >> 5) & 7];
      if (p[d] == 0) {
        p[d] = c;
        *p = 0;
        marca(i + d);
        cambios++;
        return;
      }
    }
    if (modoG == G_CERO || (gLenta && (azar.sig() >> 24) < gLenta)) return;
  }

  // --- caída
  const int* const D = z_.giros + (((bAng + (int)(r & 31)) >> 5) & 7);  // D[0] = abajo, D[±1] = en diagonal, D[±2] = a los lados
  const int d = D[0];
  u8 v = p[d];
  if (((v ^ c) | (p[D[-1]] ^ c) | (p[D[1]] ^ c)) < 16 && (e.tipo == POLVO || ((p[D[-2]] ^ c) | (p[D[2]] ^ c)) < 16)) return;  // rodeado de los suyos
  if (v == 0 && (r >> 17 & 7)) {  // uno de cada ocho se desvía: así nada cae en bloque
    u8* z = p + d;
    int pasos = e.cae - 1 + gExtra - (int)(r >> 20 & 1);
    while (pasos-- > 0 && z[d] == 0) z += d;
    *z = c;
    *p = 0;
    marca((int)(z - g));
    cambios++;
    return;
  }
  if (v == BORDE) {
    if (borde != CERRADO && alBorde(i, i + d, c)) return;
  } else if (v && (v ^ c) > 15) {  // hundirse en algo más ligero
    const Elem& o = elem[v >> 4];
    if (o.tipo != SOLIDO && o.dens < e.dens && !movido(i + d)) {
      if (o.tipo == GAS || (int)(r >> 24 & 63) < e.dens - o.dens + 6) {
        p[d] = c;
        *p = v;
        marca(i + d);
        marca(i);
        cambios++;
      }
      return;
    }
  }

  // Si lo de abajo aún va de paso, espera: si no, cada uno tropezaría con el vecino que
  // acaba de caer y la fila entera se escurriría en diagonal, como una persiana.
  if (movido(i + d)) return;

  // --- resbalar en diagonal
  int s = (r >> 5 & 1) ? 1 : -1;
  if (e.tipo == LIQUIDO || (r >> 9 & 255) < e.resbala) {
    for (int q = 0; q < 2; q++, s = -s) {
      const int dd = D[s];
      v = p[dd];
      if (v == 0) {
        p[dd] = c;
        *p = 0;
        marca(i + dd);
        cambios++;
        return;
      }
      if (v > 15 && (v ^ c) > 15) {
        const Elem& o = elem[v >> 4];
        if (o.tipo != SOLIDO && o.dens < e.dens && (o.tipo == GAS || (r >> 17 & 7) == 0) && !movido(i + dd)) {
          p[dd] = c;
          *p = v;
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
  const int dl = D[2 * s];
  if (p[dl] == 0 && e.fluye) {
    if (p[d] != BORDE && p[2 * d] == 0 && (r >> 22 & 3)) return;  // en plena caída no se abre en abanico
    u8* z = p + dl;
    for (int q = 1 + ((r >> 10 & 63) * e.fluye >> 6); --q > 0 && z[d] != 0 && z[dl] == 0;) z += dl;
    *z = c;
    *p = 0;
    marca((int)(z - g));
    return;
  }
  v = p[dl];
  if (v == BORDE) {
    if (borde != CERRADO) alBorde(i, i + dl, c);
  } else if (v > 15 && (v ^ c) > 15 && (r >> 27) == 0) {
    // dos líquidos distintos se cruzan despacio por los lados
    const Elem& o = elem[v >> 4];
    if (o.tipo == LIQUIDO && o.dens != e.dens && !movido(i + dl)) {
      p[dl] = c;
      *p = v;
      marca(i + dl);
    }
  }
}

// ---------------------------------------------------------------- presión
// Un líquido que solo sabe caer y correr unos pasos tarda un minuto en nivelar un
// mar. Aquí lo que está más alto empuja a lo más bajo a través del propio líquido,
// y de regalo salen los vasos comunicantes.
CALIENTE void Motor::pasoPresion() {
  if (modoG == G_CENTRO) return redondea();
  if (modoG != G_UNIFORME || !mascLiquidos) return;
  const int k = (((int)gAngulo + 16) >> 5) & 7, arriba = desp[(k + 4) & 7], lado = desp[(k + 2) & 7];
  const int tope = w * h / 1920 + 2;
  for (int n = 0, hechos = 0; n < tope * 3 && hechos < tope; n++) {
    const int i = idx(azar.hasta(w), azar.hasta(h));
    const u8 id = g[i] >> 4;
    if (!(mascLiquidos >> id & 1)) continue;
    hechos++;
    const Elem& e = elem[id];
    const u32 r = azar.sig();
    if ((r & 255) < e.espesa || (r >> 8 & 255) < e.espesa) continue;
    const int paso = r >> 16 & 1 ? lado : -lado;
    // Empuja a lo largo de su fila mientras tenga suelo: un chorro en el aire no aguanta presión.
    auto firme = [&](u8 v) { return v == BORDE || !(mascGases >> (v >> 4) & 1); };
    int a = i, b = i, ha = 0, hb = 0, q = 8 + (int)((r >> 17) * (u32)w >> 16);
    for (; q > 0 && (g[b + paso] >> 4) == id && firme(g[b + paso - arriba]); q--) b += paso;
    while ((g[a + arriba] >> 4) == id) a += arriba, ha++;
    if (q > 0 && !firme(g[b + paso])) {  // llega a una pared libre: el agua sale por ella
      b += paso - arriba;
      hb = -1;
    } else {
      while ((g[b + arriba] >> 4) == id) b += arriba, hb++;
    }
    if (hb > ha) {
      int z = a;
      a = b, b = z;
      z = ha, ha = hb, hb = z;
    }
    if (ha - hb < 2 + (hb < 0)) continue;
    for (q = menor((ha - hb + 2) >> 2, 4 + (ha - hb) / 8); q > 0; q--, a -= arriba) {
      b += arriba;
      const u8 v = g[b];
      if (firme(v)) break;
      g[b] = g[a];
      g[a] = v;
    }
  }
}

// En un planeta, lo suelto busca la esfera: lo que sobresale se corre hacia lo hundido.
void Motor::redondea() {
  const int cx = (int)suelo(gcx), cy = (int)suelo(gcy);
  if (!dentro(cx, cy) || !(mascSueltos >> (g[idx(cx, cy)] >> 4) & 1)) return;
  auto casilla = [&](float a, int r) {
    const int x = (int)suelo(gcx + senoVueltas(a + 0.25f) * r), y = (int)suelo(gcy + senoVueltas(a) * r);
    return dentro(x, y) ? idx(x, y) : -1;
  };
  auto radio = [&](float a) {
    int r = 0, j;
    while ((j = casilla(a, r + 1)) >= 0 && (mascSueltos >> (g[j] >> 4) & 1)) r++;
    return r;
  };
  for (int n = 0; n < 5; n++) {
    float a = azar.real(), b = azar.real();
    int ra = radio(a), rb = radio(b);
    if (rb > ra) {
      const float z = a;
      a = b, b = z;
      const int q = ra;
      ra = rb, rb = q;
    }
    const int alto = casilla(a, ra);
    if (alto < 0) continue;
    const Elem& e = elem[g[alto] >> 4];
    const int sobra = ra - rb - (e.tipo == POLVO ? 2 + rb / 6 : 1);  // la arena admite montañas
    if (sobra <= 0 || (azar.sig() >> 24) < e.espesa) continue;
    for (int q = menor(sobra / 2 + 1, 4); q > 0; q--) {
      const int o = casilla(a, ra--), z = casilla(b, ++rb);
      if (o < 0 || z < 0 || o == z || g[z] == BORDE || !(mascGases >> (g[z] >> 4) & 1)) break;
      const u8 v = g[z];
      g[z] = g[o];
      g[o] = v;
    }
  }
}

// Una fila, de ocho en ocho átomos. Ocho iguales rodeados de más de lo mismo se
// resuelven de una vez: en el interior de un mar o de una montaña no puede pasar
// nada nuevo, y así una pantalla llena de agua cuesta poco más que una vacía.
CALIENTE void Motor::tramo(int y, int xa, int xb) {
  const int paso = xa <= xb ? 1 : -1;
  int n = (xb - xa) * paso + 1, x = xa;
  u8* const fila = g + idx(0, y);
  const int filaB = (y >> 3) * nbx, S_ = S;
  bPar = (u8)((y + nTick) & 1);
  const Elem* const elem_ = elem;
  const bool ligera = modoG == G_CERO || gLenta;
  while (n > 0) {
    int m = paso > 0 ? 8 - (x & 7) : (x & 7) + 1;
    if (m > n) m = n;
    const int x0 = paso > 0 ? x : x - m + 1;
    u8* const q = fila + x0;
    x += m * paso;
    n -= m;
    if (m == 8) {
      const u32a* p = (const u32a*)q;
      const u32 a = p[0], b = p[1];
      if (!(a | b)) continue;
      const u32 id4 = (a & 0xF0u) * 0x01010101u;
      if (!(((a ^ id4) | (b ^ id4)) & 0xF0F0F0F0u)) {
        const Elem& e = elem[(a & 0xF0u) >> 4];
        if (!e.activo) continue;
        if (e.calma) {
          const u32a *u = (const u32a*)(q - S_), *d = (const u32a*)(q + S_);
          const u32 dist = ((u[0] ^ id4) | (u[1] ^ id4) | (d[0] ^ id4) | (d[1] ^ id4)) & 0xF0F0F0F0u;
          if (!dist) {
            const u32 lados = (q[-1] ^ id4) | (q[8] ^ id4) | (q[-1 - S_] ^ id4) | (q[8 - S_] ^ id4) | (q[S_ - 1] ^ id4) | (q[S_ + 8] ^ id4);
            if (!(lados & 0xF0u)) {
              if (e.interno) interior(q, e, filaB + (x0 >> 3));
              continue;
            }
          }
        }
      }
    }
    const int b = filaB + (x0 >> 3);
    bi = b;
    bAng = gAng[b];
    bVAng = vAng[b];
    bVMag = vMag[b];
    int lr = 0, lg = 0, lb = 0, nT = 0, sT = 0;
    const Fila z = {mov, mascMov, g, giros + 2, ligera || bVMag > 6};
    u8* p = paso > 0 ? q : q + m - 1;
    for (; m > 0; m--, p += paso) {
      const u8 c = *p;
      if (c < 16) continue;
      const Elem& e = elem_[c >> 4];
      if (!e.activo) continue;
      if (e.raro == (RARO_REACCIONA | RARO_SOLIDO)) {  // solo puede reaccionar: por el camino corto
        const int k = (azar.sig() >> 6) & 7, d = desp[k];
        const u8 v = p[d];
        if (!(e.quimica >> (v >> 4) & 1) || v == BORDE || (azar.sig() >> 16) >= reac[c >> 4][v >> 4].prob) continue;
        const int i = (int)(p - z.g);
        if (!z.movido(i) && !z.movido(i + d)) reacciona(i, c >> 4, i + d, v, k);
        continue;
      }
      if (e.raro & RARO_BRILLA) {  // las emisiones cuentan aunque el átomo ya se haya movido en este paso
        if (e.luz) {
          int L = e.luz;
          if (e.vidaP || e.pulso) L = L * ((c & 15) + 1) >> 4;
          lr += e.lr * L;
          lg += e.lg * L;
          lb += e.lb * L;
        }
        if (e.conTemp) nT++, sT += e.temp;
      }
      celda(z, p, c, e);
    }
    if (lr | lg | lb) {
      u16* a = ac + b * 3;
      a[0] = (u16)menor(65535, a[0] + (lr >> 1));
      a[1] = (u16)menor(65535, a[1] + (lg >> 1));
      a[2] = (u16)menor(65535, a[2] + (lb >> 1));
    }
    if (nT) T[b] += ((float)sT - nT * T[b]) * 0.005f;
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
  sig.quieto = sig.cambio < 0.25f && vivos == 0 && !nPieza && !enSuCasa() ? sig.quieto + 1 : 0;
}

void Motor::colorElem(int i, u8* rgb) const {
  const Elem& e = elem[i];
  const int k = e.nCol > 1 ? e.nCol - 1 : 0;
  for (int c = 0; c < 3; c++) rgb[c] = i ? (u8)((e.col[0][c] + e.col[k][c]) / 2) : (u8)cielo[1][c];
}

bool Motor::siguienteEvento(Evento& e) {
  if (evIni == evFin) return false;
  e = evento[evIni];
  evIni = (evIni + 1) % MAX_EVENTO;
  return true;
}

void Motor::emite(TipoEvento tipo, const char* texto) {
  int sig_ = (evFin + 1) % MAX_EVENTO;
  if (sig_ == evIni) evIni = (evIni + 1) % MAX_EVENTO;  // lleno: se pierde el más viejo
  evento[evFin].tipo = tipo;
  copiaTexto(evento[evFin].texto, texto, sizeof evento[evFin].texto);
  evFin = sig_;
}

}  // namespace demiurgo
