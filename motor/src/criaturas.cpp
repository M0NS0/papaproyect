// Demiurgo · criaturas.cpp — seres con posición continua que viven entre los átomos.
#include "motor.h"

namespace demiurgo {

constexpr float DT = 1.0f / TPS;
constexpr u16 FIN = 0xFFFF;

int Motor::nuevaPart(float x, float y, float vx, float vy, u8 especie, u8 cel) {
  if (nPart >= maxPart) return -1;
  Part& p = part[nPart];
  p.x = x;
  p.y = y;
  p.vx = vx;
  p.vy = vy;
  p.esp = especie;
  p.cel = cel;
  p.ener = 0;
  p.fase = (u8)azar.sig();
  // Una bala nacida dentro de la materia (el fondo de un cráter) la atraviesa hasta salir.
  if (especie == BALA) p.fase = dentro((int)x, (int)y) && !(mascGases >> (g[idx((int)x, (int)y)] >> 4) & 1) ? 0 : 40;
  return nPart++;
}

// Muere: deja su materia y queda marcada; se retira al final del paso.
void Motor::matar(int i) {
  Part& p = part[i];
  const Especie& e = esp[p.esp];
  if (e.muere != NADIE) {
    const int n = 1 + (int)e.radio;
    for (int k = 0; k < n; k++) {
      int x = (int)p.x + azar.hasta(3) - 1, y = (int)p.y + azar.hasta(3) - 1;
      if (dentro(x, y) && (g[idx(x, y)] == 0 || (e.en >> (g[idx(x, y)] >> 4) & 1))) g[idx(x, y)] = nace(e.muere);
    }
  }
  p.esp = NADIE;
}

void Motor::pasoCriaturas() {
  if (!nPart) return;
  const int nc = ncx * ncy;
  for (int c = 0; c < nc; c++) cabeza[c] = FIN;
  for (int i = 0; i < nPart; i++) {
    const Part& p = part[i];
    if (p.esp >= MAX_ESP) continue;
    const int c = entre((int)p.y / LADO_C, 0, ncy - 1) * ncx + entre((int)p.x / LADO_C, 0, ncx - 1);
    sigue[i] = cabeza[c];
    cabeza[c] = (u16)i;
  }
  // Quien ni se junta, ni caza, ni siente atracción por nadie solo se fija en no chocar.
  lejos = 0;
  for (int k = 0; k < MAX_ESP; k++) {
    bool mira = esp[k].junta > 0 || esp[k].caza;
    for (int o = 0; o < MAX_ESP; o++) mira |= esp[k].atrae[o] != 0;
    lejos |= mira << k;
  }
  const int total = nPart;  // las que nazcan ahora esperan al paso siguiente
  for (int i = 0; i < total; i++) {
    if (part[i].esp == BALA) {
      if (!bala(i)) part[i].esp = NADIE;
    } else if (part[i].esp < MAX_ESP) {
      criatura(i);
    }
  }
  for (int i = 0; i < nPart;) {
    if (part[i].esp == NADIE) part[i] = part[--nPart];
    else i++;
  }
}

// Vuelve a ser un átomo del mundo, en el hueco más cercano.
void Motor::posaBala(const Part& p) {
  const int i = idx(entre((int)suelo(p.x), 0, w - 1), entre((int)suelo(p.y), 0, h - 1));
  for (int q = 0; q < 9; q++) {
    const int j = i + (q ? desp[(q - 1 + 6) & 7] : 0);
    if (g[j] == 0) {
      g[j] = p.cel;
      return;
    }
  }
}

// Un átomo lanzado por el aire: vuela en parábola y vuelve a ser materia al chocar.
bool Motor::bala(int i) {
  Part& p = part[i];
  const int px = entre((int)p.x, 0, w - 1), py = entre((int)p.y, 0, h - 1), b = bloque(px, py);
  const u8 id = p.cel >> 4;
  const Elem& e = elem[id];
  if (modoG != G_CERO) {
    const float v = gAng[b] * (1.0f / 256.0f), k = (e.dens < AIRE_DENS ? 0.03f : 0.11f) * gFuerza;
    p.vx += senoVueltas(v + 0.25f) * k;
    p.vy += senoVueltas(v) * k;
  }
  if (vMag[b] > 4 && e.dens < 60) {
    float vx, vy;
    vientoEn(p.x, p.y, vx, vy);
    p.vx += (vx - p.vx) * 0.04f;
    p.vy += (vy - p.vy) * 0.04f;
  }
  const float roce = e.dens < 40 ? 0.955f : 0.992f;  // lo ligero se frena: así se abren los fuegos artificiales
  p.vx *= roce;
  p.vy *= roce;
  if (e.vidaP && (azar.sig() >> 16) < e.vidaP) {
    int en = (p.cel & 15) - e.vidaN;
    if (en < 0) return false;
    p.cel = (u8)(id << 4 | en);
  }
  if (e.luz) {
    u16* a = ac + b * 3;
    const int L = e.luz * ((p.cel & 15) + 6) >> 2;
    a[0] = (u16)menor(65535, a[0] + e.lr * L);
    a[1] = (u16)menor(65535, a[1] + e.lg * L);
    a[2] = (u16)menor(65535, a[2] + e.lb * L);
  }
  const float m = mayor(absf(p.vx), absf(p.vy));
  const int n = entre((int)m + 1, 1, 10);
  const float sx = entre(p.vx / n, -1.0f, 1.0f), sy = entre(p.vy / n, -1.0f, 1.0f);
  for (int k = 0; k < n; k++) {
    const float nx = p.x + sx, ny = p.y + sy;
    const int x = (int)suelo(nx), y = (int)suelo(ny);
    if (!dentro(x, y)) {
      if (borde == ABIERTO) return false;
      if (borde == ENVUELVE) {
        p.x = nx < 0 ? nx + w : nx >= w ? nx - w : nx;
        p.y = ny < 0 ? ny + h : ny >= h ? ny - h : ny;
        continue;
      }
      const bool lado = (unsigned)x >= (unsigned)w, techo = (unsigned)y >= (unsigned)h;
      if (modoG != G_CERO && p.fase >= 40) {  // el suelo del mundo también es suelo: ahí se posa
        const float a = gAng[b] * (1.0f / 256.0f), gx = senoVueltas(a + 0.25f), gy = senoVueltas(a);
        if ((lado && gx * p.vx > 0 && absf(gx) > 0.6f) || (techo && gy * p.vy > 0 && absf(gy) > 0.6f)) {
          posaBala(p);
          return false;
        }
      }
      if (lado) p.vx *= -0.4f;
      if (techo) p.vy *= -0.4f;
      break;
    }
    const u8 c = g[idx(x, y)];
    if (mascGases >> (c >> 4) & 1) {
      if (p.fase < 40) p.fase = 40;  // ya está al aire libre
    } else if (p.fase >= 40) {  // choca: se posa en el hueco más cercano
      posaBala(p);
      return false;
    }
    p.x = nx;
    p.y = ny;
  }
  cambios++;
  if (p.fase < 255) p.fase++;
  if (p.fase == 255) {
    const int j = idx(entre((int)p.x, 0, w - 1), entre((int)p.y, 0, h - 1));
    if (g[j] == 0) g[j] = p.cel;
    return false;
  }
  return true;
}

void Motor::criatura(int i) {
  Part& p = part[i];
  Especie& e = esp[p.esp];
  const int cx = entre((int)p.x, 0, w - 1), cy = entre((int)p.y, 0, h - 1), b = bloque(cx, cy);
  float ax = 0, ay = 0;
  // Nadie es igual a nadie: cada ejemplar tiene su prisa y su espacio vital, y así
  // los bancos no se ordenan como un cristal.
  const float yo = 0.78f + (float)(((u32)i * 2654435761u) >> 24) * (0.44f / 255.0f);
  const float vel = e.vel * yo;

  // --- edad y hambre
  if (e.vidaP > 0 && azar.real() < e.vidaP) {
    matar(i);
    return;
  }
  if (e.hambre && ((nTick + i) & 7) == 0 && ++p.cel >= e.hambre) {
    matar(i);
    return;
  }

  // --- los demás
  if (e.social) {
    const float rmin = (1.5f + e.radio * 1.5f) * yo * yo, ve = lejos >> p.esp & 1 ? e.ve : menor(rmin, e.ve), ve2 = ve * ve;
    float jx = 0, jy = 0;
    int nj = 0, cupo = 44;
    const int x0 = entre((int)(p.x - ve) / LADO_C, 0, ncx - 1), x1 = entre((int)(p.x + ve) / LADO_C, 0, ncx - 1);
    const int y0 = entre((int)(p.y - ve) / LADO_C, 0, ncy - 1), y1 = entre((int)(p.y + ve) / LADO_C, 0, ncy - 1);
    const int propia = entre((int)p.y / LADO_C, 0, ncy - 1) * ncx + entre((int)p.x / LADO_C, 0, ncx - 1);
    const int nx = x1 - x0 + 1, nTot = nx * (y1 - y0 + 1), giro = azar.hasta(nTot);
    for (int q = -1; q < nTot && cupo > 0; q++) {
      int c = propia;
      if (q >= 0) {
        const int r = (q + giro) % nTot;
        c = (y0 + r / nx) * ncx + x0 + r % nx;
        if (c == propia) continue;
      }
      for (int j = cabeza[c]; j != FIN && cupo > 0; j = sigue[j]) {
        if (j == i) continue;
        Part& o = part[j];
        if (o.esp >= MAX_ESP) continue;
        const float dx = o.x - p.x, dy = o.y - p.y, d2 = dx * dx + dy * dy;
        if (d2 > ve2 || d2 < 1e-4f) continue;
        cupo--;
        const float d = raiz(d2), inv = 1.0f / d;
        float f;
        const bool presa = e.caza >> o.esp & 1;
        if (presa && d < rmin + 1) {
          matar(j);
          p.cel = 0;
          if (p.ener < 255) p.ener++;
          continue;
        }
        if (d < rmin && !presa) {
          f = (d / rmin - 1) * 2.6f;
        } else {
          const float u = (d - rmin) / (ve - rmin + 0.01f);
          f = e.atrae[o.esp] * 0.012f * (1 - absf(2 * u - 1));
        }
        ax += dx * inv * f;
        ay += dy * inv * f;
        if (o.esp == p.esp) {
          jx += o.vx;
          jy += o.vy;
          nj++;
        }
      }
    }
    const float k = vel * 0.16f;
    ax *= k;
    ay *= k;
    if (nj && e.junta > 0) {
      ax += (jx / nj - p.vx) * e.junta;
      ay += (jy / nj - p.vy) * e.junta;
    }
  }

  // --- olfato: husmea puntos al azar delante de sí
  if ((e.busca < MAX_ELEM || e.evita < MAX_ELEM) && e.modo != ANDA) {
    const float rumbo = arcotan2(p.vy, p.vx);
    for (int q = 0; q < 3; q++) {
      const float a = rumbo + azar.rango(-1.5f, 1.5f), d = azar.rango(2, e.ve), ux_ = coseno(a), uy_ = seno(a);
      const int x = (int)(p.x + ux_ * d), y = (int)(p.y + uy_ * d);
      if (!dentro(x, y)) continue;
      const u8 id = g[idx(x, y)] >> 4;
      if (id == e.busca) ax += ux_ * vel * 0.22f, ay += uy_ * vel * 0.22f;
      if (id == e.evita) ax -= ux_ * vel * 0.35f, ay -= uy_ * vel * 0.35f;
    }
  }
  auto gradiente = [&](u8 que, float signo) {
    if (que != H_LUZ && que != H_CALOR) return;
    const int bx = cx >> 3, by = cy >> 3;
    const int l = by * nbx + mayor(bx - 1, 0), r = by * nbx + menor(bx + 1, nbx - 1);
    const int u = mayor(by - 1, 0) * nbx + bx, d = menor(by + 1, nby - 1) * nbx + bx;
    float gx, gy;
    if (que == H_LUZ) {
      auto L = [&](int q) { return (float)(luz[q * 3] + luz[q * 3 + 1] + luz[q * 3 + 2]); };
      gx = L(r) - L(l);
      gy = L(d) - L(u);
    } else {
      gx = T[r] - T[l];
      gy = T[d] - T[u];
    }
    const float m = raiz(gx * gx + gy * gy);
    if (m > 0.5f) ax += gx / m * vel * 0.14f * signo, ay += gy / m * vel * 0.14f * signo;
  };
  gradiente(e.busca, 1);
  gradiente(e.evita, -1);

  // --- figura: nadan hacia la curva f(x,y,t)=0 y la recorren. La fórmula es lo más caro de
  // una criatura, y hay que calcularla tres veces: se turnan, la mitad en cada paso.
  if (e.figura == 1 && ((nTick + i) & 1)) {
    const float esc = menor(w, h) * 0.5f, EPS = 0.015f;
    Entorno en = entorno();
    entornoEn(en, p.x, p.y);
    const float f0 = e.f.evalua(en);
    Entorno e2 = en;
    entornoEn(e2, p.x + EPS * esc, p.y);
    const float gx = (e.f.evalua(e2) - f0) / EPS;
    entornoEn(e2, p.x, p.y + EPS * esc);
    const float gy = (e.f.evalua(e2) - f0) / EPS;
    const float g2 = gx * gx + gy * gy + 1e-3f, m = raiz(g2);
    const float d = entre(-f0 / m, -1.0f, 1.0f) * esc;  // distancia con signo, en píxeles
    const float k = entre(absf(d) / 8.0f, 0.0f, 1.0f), s = d > 0 ? 1.0f : -1.0f;
    const float qx = gx / m, qy = gy / m;
    ax += (qx * s * k * vel * 1.5f - qy * (1 - k) * vel * 0.8f - p.vx) * 0.5f;
    ay += (qy * s * k * vel * 1.5f + qx * (1 - k) * vel * 0.8f - p.vy) * 0.5f;
  } else if (e.figura == 2 && nMetas > 0) {
    const u16* m = metas[(u32)i * 61u % (u32)nMetas];
    float dx = m[0] - p.x, dy = m[1] - p.y;
    const float d = raiz(dx * dx + dy * dy) + 0.01f, v = menor(d * 0.12f, vel * 2.2f);
    ax += (dx / d * v - p.vx) * 0.45f;
    ay += (dy / d * v - p.vy) * 0.45f;
  }

  // --- el dedo
  if (dedoAbajo && (dedoModo == D_MUEVE || dedoModo == D_ATRAE || dedoModo == D_EMPUJA)) {
    const float dx = dedoX - p.x, dy = dedoY - p.y, d = raiz(dx * dx + dy * dy) + 1, R = menor(w, h) * 0.35f;
    if (d < R) {
      const float f = (dedoModo == D_EMPUJA ? -0.6f : 0.32f) * vel * (1 - d / R);
      ax += dx / d * f;
      ay += dy / d * f;
    }
  }

  // --- luz propia
  if (e.luz) {
    u16* a = ac + b * 3;
    for (int c = 0; c < 3; c++) a[c] = (u16)menor(65535, a[c] + e.col[0][c] * e.luz * 2);
  }

  if (e.modo == ANDA) {
    anda(p, e, ax, ay);
    return;
  }

  // --- viento, caos, giro y crucero
  float vx, vy;
  vientoEn(p.x, p.y, vx, vy);
  const float lig = e.modo == NADA ? 0.03f : 0.06f;
  ax += vx * lig;
  ay += vy * lig;
  if (e.caos > 0) {
    ax += azar.rango(-1, 1) * e.caos * vel;
    ay += azar.rango(-1, 1) * e.caos * vel;
  }
  if (e.peso > 0 && modoG != G_CERO) {
    const float v = gAng[b] * (1.0f / 256.0f);
    ax += senoVueltas(v + 0.25f) * e.peso;
    ay += senoVueltas(v) * e.peso;
  }
  p.vx = p.vx * e.frena + ax;
  p.vy = p.vy * e.frena + ay;
  if (e.gira != 0) {
    const float s = e.gira, qx = p.vx - p.vy * s, qy = p.vy + p.vx * s;
    p.vx = qx;
    p.vy = qy;
  }
  const bool fuera = e.modo == NADA && !(e.en >> (g[idx(cx, cy)] >> 4) & 1);
  if (fuera && modoG != G_CERO) {  // un pez fuera del agua cae
    const float v = gAng[b] * (1.0f / 256.0f);
    p.vx += senoVueltas(v + 0.25f) * 0.14f;
    p.vy += senoVueltas(v) * 0.14f;
  }
  float m = raiz(p.vx * p.vx + p.vy * p.vy);
  const float tope = fuera ? 4.0f : (e.figura ? vel * 2.2f : vel);
  if (m > tope) {
    p.vx *= tope / m;
    p.vy *= tope / m;
  } else if (e.modo != LIBRE && !e.figura && !fuera && m < vel * 0.45f) {  // sigue nadando o volando
    if (m < 0.01f) {
      const float a = azar.rango(0, 6.28f);
      p.vx = coseno(a) * vel * 0.3f;
      p.vy = seno(a) * vel * 0.3f;
    } else {
      p.vx *= 1.08f;
      p.vy *= 1.08f;
    }
  }

  // --- moverse sin atravesar lo que no puede
  float nx = p.x + p.vx, ny = p.y + p.vy;
  if (nx < 1 || nx >= w - 1) {
    if (borde == ENVUELVE) nx = nx < 1 ? nx + w - 2 : nx - w + 2;
    else p.vx = -p.vx, nx = entre(nx, 1.0f, w - 1.01f);
  }
  if (ny < 1 || ny >= h - 1) {
    if (borde == ENVUELVE) ny = ny < 1 ? ny + h - 2 : ny - h + 2;
    else p.vy = -p.vy, ny = entre(ny, 1.0f, h - 1.01f);
  }
  const u8 medio = e.modo == NADA ? (u8)(e.en & ~1u ? __builtin_ctz(e.en & ~1u) : 0) : 0;
  if (e.modo != LIBRE) {
    const u16 puede = (u16)(e.en | mascGases | mascBlandos | (fuera ? 1u : 0u) | (e.come < MAX_ELEM ? 1u << e.come : 0u));
    auto libre = [&](float x, float y) { return dentro((int)x, (int)y) && (puede >> (g[idx((int)x, (int)y)] >> 4) & 1); };
    if (!libre(nx, ny)) {
      if (libre(nx, p.y)) {
        ny = p.y;
        p.vy *= -0.7f;
      } else if (libre(p.x, ny)) {
        nx = p.x;
        p.vx *= -0.7f;
      } else {
        nx = p.x;
        ny = p.y;
        const float a = azar.rango(-0.9f, 0.9f), c = coseno(a), s = seno(a), qx = -p.vx * c + p.vy * s;
        p.vy = -p.vx * s - p.vy * c;
        p.vx = qx;
        if (!libre(p.x, p.y)) {  // enterrada: se abre paso hacia arriba
          const float v = gAng[b] * (1.0f / 256.0f);
          nx = entre(p.x - senoVueltas(v + 0.25f), 1.0f, w - 1.01f);
          ny = entre(p.y - senoVueltas(v), 1.0f, h - 1.01f);
        }
      }
    }
  }
  p.fase += (u8)(5 + (int)(m * 9));
  const int colaX = cx, colaY = cy;
  p.x = nx;
  p.y = ny;

  // --- comer
  if (e.come < MAX_ELEM) {
    const int R = e.radio > 3 ? 2 : 1, ox = (int)p.x, oy = (int)p.y;
    int bocados = 2;
    for (int dy = -R; dy <= R && bocados; dy++)
      for (int dx = -R; dx <= R && bocados; dx++) {
        if (!dentro(ox + dx, oy + dy)) continue;
        u8& c = g[idx(ox + dx, oy + dy)];
        if (c && (c >> 4) == e.come) {
          c = nace(medio);
          bocados--;
          p.cel = 0;
          if (p.ener < 255) p.ener++;
        }
      }
  }
  // --- rastro
  if (e.deja != NADIE && e.deja) {
    const int R = (int)(e.radio * 0.45f);  // cuanto más grande, más ancha la estela
    for (int dy = -R; dy <= R; dy++)
      for (int dx = -R; dx <= R; dx++) {
        if (dx * dx + dy * dy > R * R || !dentro(colaX + dx, colaY + dy)) continue;
        u8& c = g[idx(colaX + dx, colaY + dy)];
        if (c == 0 || (c >> 4) == e.deja || (e.modo == NADA && (c >> 4) == medio)) c = nace(e.deja);
      }
  }
  // --- criar
  if (e.cria && p.ener >= e.cria) {
    p.ener = 0;
    nuevaPart(p.x, p.y, -p.vx, -p.vy, p.esp, 0);
  }
}

// Caminar: pegado al suelo, sea cual sea "abajo". Sirve en una llanura y en un planeta.
// vx guarda la velocidad a lo largo del suelo y vy la de caída.
void Motor::anda(Part& p, Especie& e, float ax, float ay) {
  const int cx = entre((int)p.x, 0, w - 1), cy = entre((int)p.y, 0, h - 1);
  const float v = gAng[bloque(cx, cy)] * (1.0f / 256.0f);
  const float gx = senoVueltas(v + 0.25f), gy = senoVueltas(v), tx = gy, ty = -gx;  // tx: "hacia la derecha"
  if (p.vx == 0) p.vx = (azar.sig() & 1) ? e.vel * 0.5f : -e.vel * 0.5f;

  if (!pasa(e, cx, cy) && !(e.come < MAX_ELEM && (g[idx(cx, cy)] >> 4) == e.come)) {  // enterrado: sube
    p.x = entre(p.x - gx * 1.5f, 1.0f, w - 1.01f);
    p.y = entre(p.y - gy * 1.5f, 1.0f, h - 1.01f);
    return;
  }
  const float fxs = p.x + gx, fys = p.y + gy;
  if (modoG != G_CERO && pasa(e, (int)fxs, (int)fys)) {  // en el aire
    p.vy = menor(p.vy + 0.13f * gFuerza, 4.0f);
    const int n = 1 + (int)absf(p.vy);
    const float s = p.vy / n;
    for (int k = 0; k < n; k++) {
      const float nx = p.x + gx * s + tx * p.vx * 0.5f / n, ny = p.y + gy * s + ty * p.vx * 0.5f / n;
      if (!pasa(e, (int)nx, (int)ny)) {
        p.vy = 0;
        break;
      }
      p.x = nx;
      p.y = ny;
    }
    return;
  }
  p.vy = 0;
  p.fase += (u8)(2 + (int)(absf(p.vx) * 22));

  // Decidir: comida o peligro a los lados, fuerzas de los demás, capricho.
  float tira = ax * tx + ay * ty;
  for (int q = 0; q < 2; q++) {
    const float d = azar.rango(-e.ve, e.ve), a = azar.rango(-3, 6);
    const int x = (int)(p.x + tx * d - gx * a), y = (int)(p.y + ty * d - gy * a);
    if (!dentro(x, y)) continue;
    const u8 id = g[idx(x, y)] >> 4;
    if (id == e.busca) tira += d > 0 ? e.vel * 0.3f : -e.vel * 0.3f;
    if (id == e.evita) tira -= d > 0 ? e.vel * 0.5f : -e.vel * 0.5f;
  }
  if (azar.real() < 0.004f + e.caos * 0.1f) p.vx = -p.vx;
  p.vx += tira;
  const float m = absf(p.vx);
  if (m > e.vel) p.vx *= e.vel / m;
  else if (m < e.vel * 0.5f) p.vx *= m < 0.02f ? 3.0f : 1.1f;

  float nx = p.x + tx * p.vx, ny = p.y + ty * p.vx;
  if (borde == ENVUELVE) {
    if (nx < 1) nx += w - 2;
    else if (nx >= w - 1) nx -= w - 2;
  }
  if (dentro((int)nx, (int)ny) && e.come < MAX_ELEM && e.come && (g[idx((int)nx, (int)ny)] >> 4) == e.come) {
    g[idx((int)nx, (int)ny)] = 0;  // come (o cava) lo que tiene delante
    p.cel = 0;
    if (p.ener < 255) p.ener++;
  }
  if (nx < 1 || ny < 1 || nx >= w - 1 || ny >= h - 1) {
    p.vx = -p.vx;
  } else if (pasa(e, (int)nx, (int)ny)) {
    p.x = nx;
    p.y = ny;
    for (int k = 0; k < 3 && pasa(e, (int)(p.x + gx), (int)(p.y + gy)); k++) p.x += gx, p.y += gy;  // baja la cuesta
  } else {
    bool sube = false;
    for (int k = 1; k <= 3 && !sube; k++)
      if (pasa(e, (int)(nx - gx * k), (int)(ny - gy * k))) {
        p.x = nx - gx * k;
        p.y = ny - gy * k;
        sube = true;
      }
    if (!sube) {
      if (e.caos > 0 && azar.real() < 0.25f) p.vy = -2.2f, p.x -= gx, p.y -= gy;  // salta
      else p.vx = -p.vx;
    }
  }
  p.x = entre((float)p.x, 1.0f, w - 1.01f);
  p.y = entre((float)p.y, 1.0f, h - 1.01f);
  if (e.deja != NADIE && e.deja && (azar.sig() & 3) == 0 && g[idx(cx, cy)] == 0) g[idx(cx, cy)] = nace(e.deja);
  if (e.cria && p.ener >= e.cria) {
    p.ener = 0;
    nuevaPart(p.x, p.y, -p.vx, 0, p.esp, 0);
  }
}

// ---------------------------------------------------------------- emisores
void Motor::pasoEmisores() {
  const float area = (float)(w * h) / 76800.0f, esc = menor(w, h) / 240.0f;
  for (int k = 0; k < MAX_EMISOR; k++) {
    Emisor& e = emisor[k];
    if (!e.vivo) continue;
    if (e.resta > 0 && (e.resta -= DT) <= 0) {
      e.vivo = false;
      continue;
    }
    e.acum += e.ritmo * DT * (e.criatura ? 1.0f : mayor(area, 0.25f));
    int n = menor((int)e.acum, 80);
    if (n <= 0) continue;
    e.acum = menor(e.acum - n, 1.0f);
    Entorno en = entorno();
    const float px = e.x.evalua(en) * w * 0.01f, py = e.y.evalua(en) * h * 0.01f;
    while (n--) {
      const float x = px + azar.rango(-0.5f, 0.5f) * e.ancho * w * 0.01f, y = py + azar.rango(-1, 1);
      if (e.criatura) {
        nuevaPart(entre(x, 1.0f, w - 1.01f), entre(y, 1.0f, h - 1.01f), (e.vx + azar.rango(-e.abre, e.abre)) * esc,
                  (e.vy + azar.rango(-e.abre, e.abre)) * esc, e.que, 0);
      } else if (e.vx != 0 || e.vy != 0 || e.abre != 0) {
        // dentro de un círculo, no de un cuadrado: los estallidos salen redondos
        const float a = azar.rango(0, 6.2832f), m = raiz(azar.real()) * e.abre;
        if (e.que) lanza(entre(x, 0.0f, w - 0.01f), entre(y, 0.0f, h - 0.01f), (e.vx + coseno(a) * m) * esc, (e.vy + seno(a) * m) * esc, nace(e.que));
      } else {
        const int ix = (int)suelo(x), iy = entre((int)suelo(y), 0, h - 1);
        if (!dentro(ix, iy)) continue;
        u8& c = g[idx(ix, iy)];
        if (e.que == 0) c = 0;
        else if (c == 0 || (mascGases >> (c >> 4) & 1)) c = nace(e.que);
      }
    }
  }
}

// ---------------------------------------------------------------- el dedo de la persona
void Motor::pasoDedo() {
  if (!dedoAbajo || quieta()) return;  // quieto del todo está dando un corazón, no vertiendo
  const int R = mayor(1, (int)(dedoR * menor(w, h) * 0.01f));
  const int dx = dedoX - dedoPX, dy = dedoY - dedoPY;
  const int pasos = 1 + (int)(raiz((float)(dx * dx + dy * dy)) / mayor(1, R));
  excita((float)dedoX, (float)dedoY, (float)R, -1);
  switch (dedoModo) {
    case D_VIERTE:
    case D_BORRA:
      for (int k = 0; k < menor(pasos, 24); k++) {
        const int x0 = dedoPX + dx * (k + 1) / pasos, y0 = dedoPY + dy * (k + 1) / pasos;
        for (int q = 0, n = 3 + R * R / 2; q < n; q++) {
          const int x = x0 + azar.hasta(2 * R + 1) - R, y = y0 + azar.hasta(2 * R + 1) - R;
          if (!dentro(x, y) || (x - x0) * (x - x0) + (y - y0) * (y - y0) > R * R) continue;
          u8& c = g[idx(x, y)];
          if (dedoModo == D_BORRA) c = 0;
          else if (c == 0 || (mascGases >> (c >> 4) & 1)) c = nace(dedoQue);
        }
      }
      break;
    case D_EXPLOTA:
      if ((nTick - dedoTick) % 12 == 0) explota((float)dedoX, (float)dedoY, (float)R * 1.6f, -1);
      break;
    case D_NACE:
      if (nTick % 4 == 0) nuevaPart((float)entre(dedoX, 1, w - 2), (float)entre(dedoY, 1, h - 2), azar.rango(-1, 1), azar.rango(-1, 1), dedoQue, 0);
      break;
    case D_MUEVE:
    case D_EMPUJA: {  // remover la materia como con una cuchara
      const int c = entre(dedoY / LADO_F, 0, nfy - 1) * nfx + entre(dedoX / LADO_F, 0, nfx - 1);
      ux[c] = entre(ux[c] + dx * 0.35f, -4.0f, 4.0f);
      uy[c] = entre(uy[c] + dy * 0.35f, -4.0f, 4.0f);
      if (dx || dy)
        for (int q = 0; q < 10 + R; q++) {
          const int x = dedoX + azar.hasta(2 * R + 1) - R, y = dedoY + azar.hasta(2 * R + 1) - R;
          if (!dentro(x, y)) continue;
          u8& a = g[idx(x, y)];
          if (a < 16 || elem[a >> 4].tipo == SOLIDO || elem[a >> 4].tipo == GAS || nPart > maxPart - 40) continue;
          lanza((float)x, (float)y, entre(dx * 0.4f, -4.0f, 4.0f) + azar.rango(-0.5f, 0.5f), entre(dy * 0.4f, -4.0f, 4.0f) - azar.rango(0, 1), a);
          a = 0;
        }
      break;
    }
    default: break;
  }
  dedoPX = dedoX;
  dedoPY = dedoY;
}

// ---------------------------------------------------------------- sucesos
void Motor::explota(float x, float y, float r, int que) {
  const int R = entre((int)r, 2, 90), cx = (int)x, cy = (int)y;
  if (que < 0) que = buscaElem("fuego", 5);
  for (int dy = -R; dy <= R; dy++)
    for (int dx = -R; dx <= R; dx++) {
      const int d2 = dx * dx + dy * dy, px = cx + dx, py = cy + dy;
      if (d2 > R * R || !dentro(px, py)) continue;
      u8& c = g[idx(px, py)];
      const float d = raiz((float)d2) + 0.5f, f = 1 - d / (R + 1);
      if (c && azar.real() < 0.3f + f) {
        if (!(mascGases >> (c >> 4) & 1) && nPart < maxPart * 3 / 4 && azar.real() < 0.45f) {
          const float v = (0.8f + 3.4f * azar.real()) * (0.4f + f);
          lanza((float)px, (float)py, dx / d * v, dy / d * v - 0.9f, c);
        }
        c = 0;
      }
      if (que > 0 && c == 0 && azar.real() < f * 0.8f) c = nace(que);
    }
  const int fr = R * 3 / LADO_F + 1, bx = entre(cx / LADO_F, 0, nfx - 1), by = entre(cy / LADO_F, 0, nfy - 1);
  for (int j = mayor(0, by - fr); j <= menor(nfy - 1, by + fr); j++)
    for (int i = mayor(0, bx - fr); i <= menor(nfx - 1, bx + fr); i++) {
      const float dx = (i + 0.5f) * LADO_F - x, dy = (j + 0.5f) * LADO_F - y, d = raiz(dx * dx + dy * dy) + 4;
      const float k = 40.0f * R / (d * d + 60);
      ux[j * nfx + i] = entre(ux[j * nfx + i] + dx / d * k, -5.0f, 5.0f);
      uy[j * nfx + i] = entre(uy[j * nfx + i] + dy / d * k, -5.0f, 5.0f);
    }
  if (que > 0 && dentro(cx, cy)) T[bloque(cx, cy)] += 25.0f * R;
  for (int i = 0; i < nPart; i++) {
    Part& p = part[i];
    if (p.esp >= MAX_ESP) continue;
    const float dx = p.x - x, dy = p.y - y, d = raiz(dx * dx + dy * dy) + 1;
    if (d < R * 2.5f) p.vx += dx / d * 4 * (1 - d / (R * 2.5f)), p.vy += dy / d * 4 * (1 - d / (R * 2.5f));
  }
  const float k = menor(1.0f, R / 28.0f);
  destello[0] = mayor(destello[0], 1.1f * k);
  destello[1] = mayor(destello[1], 0.75f * k);
  destello[2] = mayor(destello[2], 0.4f * k);
  if (R > 7) {
    temblor = mayor(temblor, 0.15f + R * 0.008f);
    temblorFuerza = mayor(temblorFuerza, R * 0.12f);
  }
  cambios += R * R;
}

void Motor::excita(float x, float y, float r, int que) {
  const int R = entre((int)r, 1, 200), cx = (int)x, cy = (int)y;
  for (int dy = -R; dy <= R; dy++)
    for (int dx = -R; dx <= R; dx++) {
      if (dx * dx + dy * dy > R * R || !dentro(cx + dx, cy + dy)) continue;
      u8& c = g[idx(cx + dx, cy + dy)];
      const int id = c >> 4;
      if (id && elem[id].pulso && (que < 0 || que == id)) c = (u8)(id << 4 | 15);
    }
}

}  // namespace demiurgo
