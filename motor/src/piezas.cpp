// Demiurgo · piezas.cpp — piezas rígidas que pesan, chocan, vuelcan y encajan, y un aprendiz que
// intenta hacer algo con ellas.
//
// Del aprendiz no hay ningún guion escrito. Sabe qué quiere (que las dos orillas se toquen) y nada
// de cómo se consigue. Hay dos cosas que tiene que descubrir equivocándose:
//   - hasta dónde puede volar una pieza sin volcar. Guarda, para cada largo y cada vuelo, cuántas
//     veces vio que aguantaba y cuántas que no, y con eso se lo juega: prefiere lo que llega más
//     lejos, pero prueba lo que aún no conoce (muestreo de Thompson).
//   - que su mano se desvía, siempre hacia el mismo lado. Compara dónde quería soltar con dónde cayó
//     y va corrigiendo.
// Quien decide si algo se cae es la física de aquí abajo, que él no ve.
#include "motor.h"

namespace demiurgo {

constexpr float G_PIEZA = 430, PASO = 1.0f / TPS;  // px/s²
constexpr int AGUANTE = 7;                         // fallos que caben en una época
constexpr float CERCA = 0.25f;                     // pivotes que el centro ha de quedar dentro del apoyo

static float normal(Azar& a) { return (a.real() + a.real() + a.real() + a.real() - 2.0f) * 1.732f; }

// ---------------------------------------------------------------- inventario
void Motor::quitaPiezas() {
  nPieza = 0;
  apr.fase = A_NADA;
  for (int k = 0; k < N_CUENTAS; k++) sig.pct[MAX_ELEM + MAX_ESP + k] = 0;
}

void Motor::ponPiezas(int n, const u8* largos, int nl, const u8 (*col)[3], int nc) {
  quitaPiezas();
  pivote = w * (9.0f / 320.0f);
  altoPieza = pivote * 1.25f;
  n = entre(n, 1, MAX_PIEZA);
  for (int k = 0; k < n; k++) {
    Pieza& p = pieza[k];
    pon(&p, 0, sizeof p);
    p.largo = largos[k % nl];
    for (int c = 0; c < 3; c++) p.col[c] = col[k % nc][c];
    p.estado = P_ESPERA;
  }
  // En filas, arriba, repartidas a lo ancho.
  for (int k = 0, fila = 0; k < n; fila++) {
    int q = k, suma = 0;
    while (q < n && (suma + pieza[q].largo) * pivote + (q - k) * 3 <= w - 6) suma += pieza[q++].largo;
    if (q == k) q++;
    const float hueco = (w - suma * pivote) / (q - k + 1);
    for (float x = hueco; k < q; k++) {
      const float l = pieza[k].largo * pivote;
      pieza[k].casaX = x + l * 0.5f;
      pieza[k].casaY = altoPieza * (1.1f + fila * 1.6f);
      pieza[k].x = pieza[k].casaX;
      pieza[k].y = -altoPieza * (1 + fila) - k * 3;
      x += l + hueco;
    }
  }
  nPieza = n;
}

// ---------------------------------------------------------------- choques
// ¿Está este punto dentro de algo firme? Dice hacia dónde se sale antes y cuánto falta.
bool Motor::choca(float x, float y, float& nx, float& ny, float& d) const {
  if (x < 0) return nx = 1, ny = 0, d = -x, true;
  if (x >= w) return nx = -1, ny = 0, d = x - w, true;
  for (int k = 0; k < nPieza; k++) {
    const Pieza& q = pieza[k];
    if (q.estado != P_PUESTA) continue;
    const float mx = q.largo * pivote * 0.5f, my = altoPieza * 0.5f, ex = x - q.obraX, ey = y - q.obraY;
    if (absf(ex) >= mx || absf(ey) >= my) continue;
    const float arriba = ey + my, abajo = my - ey, lado = mx - absf(ex);
    if (arriba < 4 || (arriba <= abajo && arriba <= lado)) return nx = 0, ny = -1, d = arriba, true;
    if (lado < abajo) return nx = ex < 0 ? -1.0f : 1.0f, ny = 0, d = lado, true;
    return nx = 0, ny = 1, d = abajo, true;
  }
  const int ix = (int)x, iy = (int)y;
  if (y < 0 || !suelo_(ix, iy, -1)) return false;
  for (int k = 1; k < 14; k++) {
    if (!suelo_(ix, iy - k, -1)) return nx = 0, ny = -1, d = y - (iy - k + 1), true;
    if (ix >= k && !suelo_(ix - k, iy, -1)) return nx = -1, ny = 0, d = x - (ix - k + 1), true;
    if (ix + k < w && !suelo_(ix + k, iy, -1)) return nx = 1, ny = 0, d = ix + k - x, true;
  }
  return nx = 0, ny = -1, d = 2, true;
}

// Un cuerpo rígido contra lo que ya está quieto. Devuelve cuántos puntos tocan.
int Motor::muevePieza(Pieza& p) {
  constexpr int SUB = 4, MAX_C = 20;
  constexpr float dt = PASO / SUB;
  const float mx = p.largo * pivote * 0.5f, my = altoPieza * 0.5f, inercia = 3.0f / (mx * mx + my * my);
  const int nx_ = mayor(2, (int)(mx * 2 / 3)), ny_ = 3;
  int toca = 0;
  for (int s = 0; s < SUB; s++) {
    p.vy += G_PIEZA * dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;
    p.a += p.va * dt;
    const float c = coseno(p.a), z = seno(p.a);
    struct {
      float rx, ry, nx, ny, d, jn;
    } C[MAX_C];
    int n = 0;
    auto mira = [&](float u, float v) {
      const float rx = u * c - v * z, ry = u * z + v * c;
      float nx, ny, d;
      if (p.y + ry > h + 2 || !choca(p.x + rx, p.y + ry, nx, ny, d)) return;
      if (n < MAX_C) C[n++] = {rx, ry, nx, ny, d, 0};
      else C[azar.hasta(MAX_C)] = {rx, ry, nx, ny, d, 0};
    };
    for (int k = 0; k <= nx_; k++) {
      const float u = mx * (2.0f * k / nx_ - 1);
      mira(u, my);
      if (absf(p.a) > 0.5f) mira(u, -my);
    }
    for (int k = 0; k < ny_; k++) {
      const float v = my * (2.0f * k / ny_ - 1);
      mira(-mx, v), mira(mx, v);
    }
    for (int v = 0; v < 6; v++)
      for (int k = 0; k < n; k++) {
        auto& q = C[k];
        const float ux = p.vx - p.va * q.ry, uy = p.vy + p.va * q.rx, vn = ux * q.nx + uy * q.ny;
        const float rn = q.rx * q.ny - q.ry * q.nx;
        float j = -(vn < -40 ? 1.18f : 1.0f) * vn / (1 + rn * rn * inercia);
        if (q.jn + j < 0) j = -q.jn;
        q.jn += j;
        p.vx += j * q.nx, p.vy += j * q.ny, p.va += j * rn * inercia;
        const float tx = -q.ny, ty = q.nx, rt = q.rx * ty - q.ry * tx;  // rozamiento
        const float vt = (p.vx - p.va * q.ry) * tx + (p.vy + p.va * q.rx) * ty;
        const float f = entre(-vt / (1 + rt * rt * inercia), -0.45f * q.jn, 0.45f * q.jn);
        p.vx += f * tx, p.vy += f * ty, p.va += f * rt * inercia;
      }
    float hx = 0, hy = 0;  // que no se hunda en lo que toca
    for (int k = 0; k < n; k++) {
      const float e = mayor(C[k].d - 0.2f, 0.0f) * 0.4f;
      if (absf(C[k].nx * e) > absf(hx)) hx = C[k].nx * e;
      if (absf(C[k].ny * e) > absf(hy)) hy = C[k].ny * e;
    }
    p.x += entre(hx, -1.5f, 1.5f);
    p.y += entre(hy, -1.5f, 1.5f);
    toca = n;
  }
  p.va *= 0.995f;
  return toca;
}

// ---------------------------------------------------------------- el aprendiz
// Las dos orillas: la tierra firme pegada a cada lado de la pantalla, y hasta dónde llega.
bool Motor::buscaOrillas() {
  for (int s = 0; s < 2; s++) {
    const int x0 = s ? w - 2 : 1, paso = s ? -1 : 1;
    int y = 0;
    while (y < h && !suelo_(x0, y, -1)) y++;
    int x = x0;
    while (x >= 0 && x < w && suelo_(x, y, -1) && !suelo_(x, y - 1, -1)) x += paso;
    if (y >= h || x < 0 || x >= w) return false;
    apr.orillaY[s] = (float)y;
    apr.orillaX[s] = (float)(s ? x + 1 : x);
  }
  const float hueco = apr.orillaX[1] - apr.orillaX[0];
  apr.ancho = (int)(hueco / pivote + 0.5f);
  if (apr.ancho < 2 || absf(apr.orillaY[0] - apr.orillaY[1]) > 2) return false;
  // Los pivotes se ajustan un pelo para que el hueco sea un número entero de ellos.
  const float k = hueco / (apr.ancho * pivote);
  if (k > 0.9f && k < 1.1f) pivote *= k;
  return true;
}

bool Motor::aprende() {
  if (!nPieza) return false;
  Aprendiz& a = apr;
  if (a.fase != A_NADA) {  // otra vez, con lo que ya sabe
    derrumba();
    return true;
  }
  if (!buscaOrillas()) return false;
  for (int l = 0; l < LARGO_MAX + 1; l++)
    for (int o = 0; o < LARGO_MAX; o++) a.si[l][o] = a.no[l][o] = 1;
  a.desvio = azar.rango(0.7f, 1.7f) * (azar.sig() >> 31 ? 1.0f : -1.0f);
  a.cree = 0;
  a.pulso = 0.8f;
  a.epoca = 1;
  a.intentos = a.fallos = a.puestas = a.seguidos = 0;
  a.nivel[0] = a.nivel[1] = a.punta[0] = a.punta[1] = 0;
  a.cual = -1;
  a.cerrado = false;
  a.fase = A_ELIGE;
  a.reloj = 1.6f;
  return true;
}

float Motor::fe(int l, int o) const { return apr.si[l][o] / (apr.si[l][o] + apr.no[l][o]); }
// De pivotes contados desde la orilla a píxeles.
float Motor::lugar(int s, float u) const { return s ? apr.orillaX[1] - u * pivote : apr.orillaX[0] + u * pivote; }

// Qué vuelos caben para una pieza, según lo que haya enfrente y detrás.
void Motor::cabe(int l, int s, int& o0, int& o1) const {
  const Aprendiz& a = apr;
  const int fondo = (int)((s ? w - a.orillaX[1] : a.orillaX[0]) / pivote);
  o1 = menor(l - 1, a.ancho - a.punta[0] - a.punta[1]);
  o0 = mayor(0, l - fondo - a.punta[s]);
}

void Motor::elige() {
  Aprendiz& a = apr;
  const int s = a.nivel[1] < a.nivel[0] ? 1 : a.nivel[0] < a.nivel[1] ? 0 : (int)(azar.sig() >> 31);  // el lado más bajo
  float mejor = -1e9f;
  a.cual = -1;
  for (int k = 0; k < nPieza; k++) {
    if (pieza[k].estado != P_ESPERA) continue;
    const int l = pieza[k].largo;
    int o0, o1;
    cabe(l, s, o0, o1);
    for (int o = o0; o <= o1; o++) {
      const float p = fe(l, o), n = a.si[l][o] + a.no[l][o];
      const float suerte = entre(p + normal(azar) * raiz(p * (1 - p) / (n + 1)), 0.0f, 1.0f);
      const bool cierra = a.nivel[1 - s] > a.nivel[s] && a.punta[0] + a.punta[1] + o == a.ancho;
      const float v = suerte * (o + (cierra ? 4.0f : 0.4f)) + azar.real() * 0.05f;
      if (v > mejor) mejor = v, a.cual = (i8)k, a.vuelo = (i8)o, a.lado = (u8)s;
    }
  }
  if (a.cual < 0) return;
  Pieza& p = pieza[a.cual];
  const float u = a.punta[a.lado] + a.vuelo - p.largo * 0.5f;
  a.metaX = lugar(a.lado, u);
  a.metaY = a.orillaY[a.lado] - a.nivel[a.lado] * altoPieza - altoPieza * 0.5f;
  a.manoX = a.metaX + (a.desvio - a.cree + normal(azar) * a.pulso) * pivote;
  a.duda = 1 - absf(fe(p.largo, a.vuelo) * 2 - 1) * 0.8f;
  p.estado = P_MANO;
  a.fase = A_LLEVA;
  a.reloj = 0;
  a.tocado = false;
  a.temblor = 0;
}

// Lo que ha visto vale también para lo más prudente (si aguantó) o lo más atrevido (si no).
void Motor::apunta(int l, int o, bool bien) {
  Aprendiz& a = apr;
  o = entre(o, 0, l - 1);
  for (int m = 1; m <= LARGO_MAX; m++)
    for (int q = 0; q < m; q++) {
      const int c = q * l - o * m;  // ¿es más atrevido que lo que ha probado?
      if (bien ? c > 0 : c < 0) continue;
      float& n = bien ? a.si[m][q] : a.no[m][q];
      n = menor(n + (m == l ? (q == o ? 1.0f : 0.4f) : 0.08f), 40.0f);
    }
}

void Motor::derrumba() {
  apr.fase = A_DERRUMBE;
  apr.reloj = 0;
  apr.cual = -1;
  apr.cerrado = false;
  apr.epoca++;
  apr.nivel[0] = apr.nivel[1] = apr.punta[0] = apr.punta[1] = 0;
  apr.puestas = apr.seguidos = 0;
  for (int k = 0; k < nPieza; k++) {
    Pieza& p = pieza[k];
    if (p.estado == P_ESPERA || p.estado == P_VUELVE) continue;
    p.estado = P_CAE;
    p.vx = azar.rango(-45, 45);
    p.vy = azar.rango(-70, 0);
    p.va = azar.rango(-3, 3);
  }
}

void Motor::pasoPiezas() {
  if (!nPieza) return;
  Aprendiz& a = apr;
  const float fin = h + altoPieza + LARGO_MAX * pivote * 0.5f;
  bool todas = true;
  for (int k = 0; k < nPieza; k++) {
    Pieza& p = pieza[k];
    p.brillo *= 0.88f;
    if (p.estado == P_VUELVE || p.estado == P_ESPERA) {
      p.x += (p.casaX - p.x) * 0.14f;
      p.y += (p.casaY - p.y) * 0.14f;
      p.a *= 0.8f;
      if (p.estado == P_VUELVE && absf(p.y - p.casaY) < 1) p.estado = P_ESPERA;
    } else if (p.estado == P_PUESTA) {
      p.x += (p.obraX - p.x) * 0.45f;
      p.y += (p.obraY - p.y) * 0.45f;
      p.a *= 0.5f;
    } else if (p.estado == P_CAE) {
      p.vy += G_PIEZA * PASO;
      p.x += p.vx * PASO, p.y += p.vy * PASO, p.a += p.va * PASO;
      if (p.y > fin) recoge(p);
    }
    todas &= p.estado == P_ESPERA;
  }
  if (a.fase == A_NADA) return;
  a.reloj += PASO;

  Pieza* const p = a.cual >= 0 ? &pieza[a.cual] : nullptr;
  const float tope = a.orillaY[0] - mayor(a.nivel[0], a.nivel[1]) * altoPieza;
  switch (a.fase) {
    case A_ELIGE:
      if (a.reloj < 0.25f) break;
      // Las ha gastado todas y no se tocan, o ha fallado demasiado: se viene abajo y vuelta a empezar.
      if (a.puestas == nPieza || a.seguidos >= AGUANTE) {
        if (a.reloj > 1.2f) derrumba();
      } else if (todas || a.reloj > 0.5f) {
        elige();
      }
      break;

    case A_LLEVA: case A_TANTEA: {
      // La mano es una fuerza que tira de la pieza hacia donde quiere soltarla, y tiembla mientras duda.
      const bool cerca = a.fase == A_TANTEA;
      const float dura = 0.35f + 1.1f * a.duda, resta = entre(1 - a.reloj / dura, 0.0f, 1.0f);
      const float tiembla = cerca ? senoVueltas(a.reloj * 7.5f) * pivote * (0.15f + 1.3f * a.duda) * resta : 0;
      p->x -= a.temblor;
      const float dx = a.manoX - p->x, dy = tope - altoPieza * 2.6f - p->y, k = cerca ? 260 : 90;
      p->vx += (dx * k - p->vx * raiz(k) * 1.8f) * PASO;
      p->vy += (dy * 90 - p->vy * 17) * PASO;
      if (dedoAbajo && absf(dedoX - p->x) < p->largo * pivote && absf(dedoY - p->y) < altoPieza * 3) p->vx += (p->x < dedoX ? -1 : 1) * 60.0f;
      p->vx = entre(p->vx, -900.0f, 900.0f);
      p->x += p->vx * PASO + tiembla, p->y += p->vy * PASO;
      a.temblor = tiembla;
      p->a += (entre(p->vx * -0.0006f, -0.2f, 0.2f) - p->a) * 0.3f;
      if (!cerca && absf(dx) < pivote * 0.4f && absf(dy) < 3) a.fase = A_TANTEA, a.reloj = 0;
      else if (cerca && a.reloj > dura) {
        p->estado = P_SUELTA;
        p->vx = p->vy = 0;
        p->va = 0;
        a.fase = A_CAE;
        a.reloj = 0;
        a.quieta = 0;
        a.intentos++;
      }
      break;
    }

    case A_CAE: {
      if (dedoAbajo) {  // el dedo la sopla
        const float ex = p->x - dedoX, ey = p->y - dedoY, r = raiz(ex * ex + ey * ey) + 1;
        if (r < p->largo * pivote) p->vx += ex / r * 22, p->vy += ey / r * 22, p->va += ex / r * 0.3f;
      }
      const int toca = muevePieza(*p);
      const int s = a.lado, l = p->largo;
      const float u = (s ? a.orillaX[1] - p->x : p->x - a.orillaX[0]) / pivote + l * 0.5f - a.punta[s];  // cuánto vuela de verdad
      if (!a.tocado && (toca || p->y > a.metaY + altoPieza)) {  // aquí ve dónde ha caído, y corrige la mano
        a.tocado = true;
        a.vuelo = (i8)entre((int)suelo(u + 0.5f), 0, l - 1);
        const float error = (p->x - a.metaX) / pivote;
        if (absf(error) < 4) a.cree += error * 0.2f;
        a.pulso = mayor(a.pulso * 0.95f, 0.07f);
      }
      const bool parada = toca && absf(p->vx) + absf(p->vy) < 9 && absf(p->va) < 0.12f;
      a.quieta = parada ? a.quieta + 1 : 0;
      if (parada && a.quieta >= 6 && absf(p->a) < 0.07f && absf(p->y - a.metaY) < altoPieza * 0.3f) {
        // Quieta y en su sitio. Si el centro no está bien dentro del apoyo, un soplo la tumba.
        int o0, o1;
        cabe(l, s, o0, o1);
        const int o = (int)suelo(u + 0.5f);
        float atras = -99;
        for (int k = 0; k < nPieza; k++)
          if (pieza[k].estado == P_PUESTA && pieza[k].lado == s && pieza[k].nivel == a.nivel[s] - 1) atras = -(float)pieza[k].largo;
        const float centro = o - l * 0.5f;
        if (o < o0 || o > o1) {  // no se cae, pero ahí no sirve
          suceso(false, false);
        } else if (centro > -CERCA || centro < atras + CERCA) {
          p->va += (centro > -CERCA) == (s == 0) ? 0.25f : -0.25f;
          a.quieta = 0;
        } else {
          a.vuelo = (i8)o;
          p->estado = P_PUESTA;
          p->lado = (u8)s;
          p->nivel = a.nivel[s];
          p->obraX = lugar(s, a.punta[s] + o - l * 0.5f);
          p->obraY = a.metaY;
          p->brillo = 1;
          a.punta[s] += (i8)o;
          a.nivel[s]++;
          a.puestas++;
          suceso(true, true);
        }
      } else if (p->y > fin || a.quieta > 24 || a.reloj > 7) {
        suceso(false, true);
      }
      break;
    }

    case A_DERRUMBE:
      if (todas) {
        a.fase = A_ELIGE;
        a.reloj = 0;
      }
      break;

    case A_HECHO:  // un brillo recorre lo que ha hecho
      for (int k = 0; k < nPieza; k++) {
        const float d = absf(pieza[k].x - (a.reloj * 260 - 40));
        if (d < 14) pieza[k].brillo = 0.8f;
      }
      break;
    default: break;
  }
  float* v = sig.pct + MAX_ELEM + MAX_ESP;
  v[0] = a.intentos, v[1] = a.fallos, v[2] = a.puestas, v[3] = a.epoca, v[4] = a.cerrado;
}

void Motor::recoge(Pieza& p) {  // a la fila de arriba; si se ha perdido de vista, entra por el techo
  p.estado = P_VUELVE;
  if (p.y > h) p.y = -altoPieza * 2, p.x = p.casaX;
  p.vx = p.vy = p.va = 0;
  p.a = 0;
}

void Motor::suceso(bool bien, bool aprendido) {
  Aprendiz& a = apr;
  Pieza& p = pieza[a.cual];
  if (aprendido) apunta(p.largo, a.vuelo, bien);
  if (!bien) {
    a.fallos++;
    a.seguidos++;
    recoge(p);
  }
  a.cual = -1;
  a.fase = A_ELIGE;
  a.reloj = 0;
  if (a.nivel[0] == a.nivel[1] && a.punta[0] + a.punta[1] == a.ancho) {
    a.cerrado = true;
    a.fase = A_HECHO;
  }
}

// ---------------------------------------------------------------- a la vista
void Motor::pintaPiezas(int y0, int filas, u16* d, bool inv, bool vuelta) {
  const int ya = vuelta ? h - y0 - filas : y0, yb = ya + filas;
  const int amb = menor(256, luzAmbiente() + 20);
  const Aprendiz a = apr;
  auto fila = [&](int j) { return d + (vuelta ? h - 1 - j - y0 : j - y0) * w; };

  // Lo que cree antes de soltar: una barra por cada sitio, más alta cuanto más se fía.
  if ((a.fase == A_LLEVA || a.fase == A_TANTEA) && a.cual >= 0) {
    const int l = pieza[a.cual].largo;
    int o0, o1;
    cabe(l, a.lado, o0, o1);
    const int base = (int)(a.metaY + altoPieza * 0.5f), ancho = mayor(2, (int)(pivote * 0.35f));
    for (int o = o0; o <= o1; o++) {
      const bool esta = o == a.vuelo;
      const float cx = lugar(a.lado, a.punta[a.lado] + o);
      const int alto = 1 + (int)(fe(l, o) * altoPieza * 1.7f), x0 = (int)(cx - ancho * 0.5f + (a.lado ? 1 : -1));
      for (int j = mayor(ya, base - alto); j < menor(yb, base); j++)
        for (int x = mayor(0, x0); x < menor(w, x0 + ancho); x++) mezcla(fila(j)[x], inv, esta ? 235 : 90, esta ? 90 : 104, esta ? 40 : 124, esta ? 215 : 95);
    }
  }

  const float tetonR = pivote * 0.30f, tetonH = mayor(1.6f, pivote * 0.26f);
  for (int k = 0; k < nPieza; k++) {
    const Pieza p = pieza[k];  // copia: el otro núcleo puede estar moviéndola
    const float mx = p.largo * pivote * 0.5f - 0.35f, my = altoPieza * 0.5f;
    const float c = coseno(p.a), z = seno(p.a), ex = absf(mx * c) + absf((my + tetonH) * z) + 1, ey = absf(mx * z) + absf((my + tetonH) * c) + 1;
    if (p.y + ey < ya || p.y - ey >= yb) continue;
    const int ia = mayor(0, (int)suelo(p.x - ex)), ib = menor(w - 1, (int)suelo(p.x + ex));
    const int ja = mayor(ya, (int)suelo(p.y - ey)), jb = menor(yb - 1, (int)suelo(p.y + ey));
    const float inv_ = 1.0f / pivote, brillo = p.brillo * 150;
    for (int j = ja; j <= jb; j++) {
      u16* f = fila(j);
      const float ry = j + 0.5f - p.y;
      for (int i = ia; i <= ib; i++) {
        const float rx = i + 0.5f - p.x, u = rx * c + ry * z, v = ry * c - rx * z;
        float cubre = menor(mx - absf(u), my - absf(v)) + 0.5f, tono;
        if (cubre > 0) {
          // Plástico: filo de luz arriba, cuerpo que se apaga hacia abajo y canto en sombra.
          const float q = (v + my) / altoPieza;
          tono = 1.10f - 0.26f * q;
          if (v < -my + 1.3f) tono = 1.36f;
          else if (v > my - 1.2f) tono = 0.62f;
          if (u < -mx + 1.1f) tono += 0.14f;
          else if (u > mx - 1.2f) tono -= 0.2f;
        } else {
          if (v > -my + 0.5f || v < -my - tetonH - 0.5f) continue;
          float g_ = (u + p.largo * pivote * 0.5f) * inv_;
          g_ = (g_ - suelo(g_) - 0.5f) * pivote;
          cubre = menor(tetonR - absf(g_), menor(v + my + tetonH, 1.0f)) + 0.5f;
          if (absf(u) > mx || cubre <= 0) continue;
          tono = v < -my - tetonH + 1 ? 1.32f : 1.06f - g_ * 0.32f / tetonR;
        }
        const int al = menor(256, (int)(cubre * 256));
        int k3[3];
        for (int q = 0; q < 3; q++) {
          const float t_ = p.col[q] * tono;
          k3[q] = menor(255, ((int)(t_ + (tono > 1 ? (tono - 1) * 90 : 0) + brillo) * amb) >> 8);
        }
        mezcla(f[i], inv, k3[0], k3[1], k3[2], al);
      }
    }
  }
}

}  // namespace demiurgo
