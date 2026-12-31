// Demiurgo · visita.cpp — quien vive aquí, en los universos que no son suyos; y el corazón.
//
// En su casa manda (habitante.cpp). En un universo que ya tiene lo suyo está de visita: no
// construye, no cambia leyes ni borra nada. Mira lo que hay y lo nombra, coge un puñado de algo y lo
// deja en otro sitio, sigue a un bicho, se sienta donde encuentra apoyo, baila, duerme o se va. Y
// si hay una mente detrás (HABITANTE ve, dice, mira, coge...), es su cuerpo: hace lo que ella diga.
//
// El corazón es la manera de decirle a cualquiera de los dos que va por buen camino: el dedo quieto
// un par de segundos sobre lo que te gusta.
#include "motor.h"

namespace demiurgo {

constexpr float DT = 1.0f / TPS;

static const char LIQUIDA[] = "¿Cubre?\n$X. No me acerco mucho.\nMe veo la cara en $X.\nSe mueve solo.\n¿Adónde va todo esto?\nSuena a $X.";
static const char POLVO_[] = "$X. Se escurre.\nUn grano, otro grano.\nEsto lo ha puesto alguien aquí.\nTodo acaba en montones.\n¿Cuántos granos habrá?";
static const char GAS_[] = "No pesa nada.\nSi soplo, se va.\n$X. Ahora está, ahora no.\nSe me mete en los ojos.";
static const char QUIETA[] = "Esto aguanta.\n¿Qué habrá detrás de $X?\nEsto lleva aquí mucho tiempo.\n$X. No se mueve. Yo tampoco.\nBuen sitio para mirar.\n¿Quién hizo esto?";
static const char LUCE[] = "Cómo brilla.\nAquí soy de otro color.\n$X: una luz con nombre.\nNo mires fijo.\nMe calienta los ojos.";
static const char QUEMA[] = "Quema.\nDesde aquí ya lo noto.\nNi me acerco.\n$X. Mejor de lejos.";
static const char HIELA[] = "Qué frío.\nSe me congelan las ideas.\n$X. Brr.";
static const char BICHO[] = "¿Adónde vas?\nTe sigo.\nNo me hace ni caso.\nHola, $X.\nTú y yo, $X.\n¿Me ves?\n$X. Tiene prisa.";
static const char COGE[] = "Un poco de $X. Nadie se dará cuenta.\nMe llevo esto.\nPrestado.\n¿Y si pongo $X en otro sitio?\nPesa menos de lo que parece.";
static const char SUELTA[] = "Aquí queda mejor.\nYa está.\nDe nada.\nToma, $X.";
static const char SIENTA[] = "Desde aquí se ve todo.\nUn rato.\nQué bien se está.\nMe quedo mirando.";
static const char GUSTA[] = "¿Te gusta?\nMe lo apunto.\nEsto sí, ¿eh?\nLo sabía.\nMás de esto, entonces.\nA mí también.\nBien, bien, bien.\n¡Un corazón!";
static const char TE_GUSTO[] = "¿Yo?\nY tú a mí.\nMe pones colorado.\nOh.";

// ---------------------------------------------------------------- el corazón
void Motor::pasoCorazon() {
  corazonT = mayor(0.0f, corazonT - DT);
  if (!dedoAbajo || preguntando()) {
    quietoT = 0;
    if (!dedoAbajo) corazonDado = false;
    return;
  }
  const float dx = dedoX - quietoX, dy = dedoY - quietoY, holgado = mayor(4.0f, menor(w, h) * 0.055f);  // el cristal tiembla un poco
  if (quietoT <= 0 || dx * dx + dy * dy > holgado * holgado) quietoX = (i16)dedoX, quietoY = (i16)dedoY, quietoT = 0;
  if (quietoT < 60) quietoT += DT;
  if (corazonDado || quietoT < CORAZON_LLENO) return;
  corazonDado = true;
  corazonT = 1.6f;
  corazonX = quietoX, corazonY = quietoY;

  // Dónde y sobre qué: «48 62 agua»
  char b[40];
  int n = 0;
  auto cifra = [&](int v) {
    if (v > 99) b[n++] = '1', v -= 100, b[n++] = (char)('0' + v / 10);
    else if (v > 9) b[n++] = (char)('0' + v / 10);
    b[n++] = (char)('0' + v % 10);
    b[n++] = ' ';
  };
  cifra(entre(quietoX * 100 / w, 0, 100)), cifra(entre(quietoY * 100 / h, 0, 100));
  Habitante& a = hab;
  const bool esta = a.vivo && !a.fuera && a.visibleMeta > 0.5f, el = esta && absf(a.x - quietoX) + absf(a.y - quietoY) < w * 0.05f * a.zoom + 6;
  const char* que = el ? a.r.nombre : "cielo";
  if (!el) {
    float cerca = w * 0.05f;
    int bicho = NADIE;
    for (int k = 0; k < nPart; k++) {
      if (part[k].esp >= MAX_ESP) continue;
      const float d = absf(part[k].x - quietoX) + absf(part[k].y - quietoY);
      if (d < cerca) cerca = d, bicho = part[k].esp;
    }
    const int id = g[idx(entre((int)quietoX, 0, w - 1), entre((int)quietoY, 0, h - 1))] >> 4;
    if (bicho != NADIE) que = esp[bicho].nombre;
    else if (id) que = elem[id].nombre;
  }
  copiaTexto(b + n, que, (int)sizeof b - n);
  emite(E_GUSTA, b);

  if (!esta) return;
  a.animo = menor(1.0f, a.animo + 0.35f), a.confianza = menor(1.0f, a.confianza + 0.06f);
  a.rabia *= 0.3f, a.miedo = 0, a.solo *= 0.3f;
  a.late = 1, a.caricia = mayor(a.caricia, 0.8f);
  premia(2);
  if (a.toco >= 0 && a.casa[a.toco].viva) aprendeDeTi(a.casa[a.toco].idea, 1), a.casa[a.toco].orgullo = 1;
  if (!a.invitado) a.dura = mayor(a.dura, a.edad + 90);  // así no se da prisa en cambiarlo
  a.vozT = 0;
  di(el ? TE_GUSTO : GUSTA, 2);
}
void Motor::nogusta() {
  if (enSuCasa() && !hab.fuera && hab.edad < 70) premia(-0.8f);
}

// Un corazón encima del dedo, que si no lo taparía: se va llenando y, lleno, echa a volar.
void Motor::pintaCorazon(int y0, int filas, u16* d, bool inv) {
  const float dado = corazonT, q = quietoT;
  const bool crece = q > CORAZON_ASOMA && !corazonDado;
  if (!crece && dado <= 0) return;
  const float base = mayor(5.0f, menor(w, h) * 0.055f), sube = crece ? 0 : 1.6f - dado;
  const float r = crece ? base * (0.75f + 0.25f * menor(1.0f, (q - CORAZON_ASOMA) * 4)) : base * (1.25f + 0.35f * seno(menor(sube * 5, 3.1416f)));
  float cx = crece ? quietoX : corazonX + seno(sube * 5) * base * 0.35f, cy = (crece ? quietoY : corazonY) - base * 3.2f;
  if (cy < base * 1.3f) cy += base * 6.4f;  // arriba no cabe: por debajo
  cy -= sube * sube * h * 0.09f;
  cx = entre(cx, base * 1.5f, w - base * 1.5f);
  const float lleno = crece ? (q - CORAZON_ASOMA) / (CORAZON_LLENO - CORAZON_ASOMA) : 1, vela = crece ? 1 : menor(1.0f, dado * 2);
  const float R = r * 1.35f + 2, k = 1.2f / r;
  for (int y = mayor(y0, (int)(cy - R)); y < menor(y0 + filas, (int)(cy + R) + 1); y++) {
    if (y < 0 || y >= h) continue;
    u16* f = d + (y - y0) * w;
    const float v = (cy - y - 0.5f) * k + 0.08f;
    for (int x = mayor(0, (int)(cx - R)); x < menor(w, (int)(cx + R) + 1); x++) {
      const float u = (x + 0.5f - cx) * k, p = u * u + v * v - 1, z = p * p * p - u * u * v * v * v;
      if (z > 0.35f) continue;
      const float tinta = z < 0 ? 1 : 1 - z / 0.35f;
      const bool dentro_ = z < 0, agua = dentro_ && (0.95f - v) < lleno * 1.95f ? false : dentro_;
      if (!dentro_) mezcla(f[x], inv, 20, 4, 12, (int)(190 * tinta * vela));  // un filo oscuro: se ve sobre lo que sea
      else if (agua) mezcla(f[x], inv, 40, 12, 26, (int)(150 * vela));
      else {
        const float brilla = u < -0.25f && v > 0.35f && u > -0.75f ? 40 : 0;
        mezcla(f[x], inv, 255, (int)(54 + brilla), (int)(92 + brilla), (int)(250 * vela));
      }
    }
  }
}

// ---------------------------------------------------------------- de visita
void Motor::vieneDeVisita() {
  if (!compania || sinCompania || !vivoUniverso || !universo[0] || hab.vivo || t < 5 || ocupado() || azar.hasta(TPS * 4)) return;
  habita(true);
}
// Dónde puede sentarse en esa columna: encima de lo primero que aguante su peso.
int Motor::posadero(int x) const {
  x = entre(x, 0, w - 1);
  int aire = 0;
  for (int y = 0; y < h; y++) {
    const u8 id = g[idx(x, y)] >> 4;
    if (!id || (mascGases >> id & 1)) aire++;
    else if (aire > 14 && elem[id].tipo != LIQUIDO) return y;
    else aire = 0;
  }
  return h;
}

int Motor::escogeVisita() {
  Habitante& a = hab;
  const auto car = [&](int k) { return a.r.caracter[k] / 255.0f; };
  bool suelto_ = false;
  for (int k = 1; k < MAX_ELEM; k++) suelto_ |= elem[k].usado && sig.pct[k] > 0.6f && (elem[k].tipo == POLVO || elem[k].tipo == LIQUIDO) && !elem[k].conTemp;
  float u[N_VISITA];
  for (float& q : u) q = -9;
  u[V_CURIOSEA] = 0.45f + 0.35f * a.aburre;
  if (suelto_) u[V_COGE] = 0.25f + 0.35f * car(OSADIA);
  if (sig.vivos) u[V_SIGUE] = 0.3f + 0.4f * a.solo;
  u[V_POSA] = 0.25f + 0.5f * a.cansa;
  u[V_BAILA] = 0.55f * a.animo * (1 - a.cansa);
  u[P_MIRA] = 0.15f + 0.2f * a.confianza;
  u[P_DUERME] = 1.7f * (a.cansa - 0.6f) + 0.3f * a.noche * a.cansa + (sala < 15 ? 0.7f : 0.0f);
  if (a.solo > 0.35f && a.ausente > 40) u[P_LLAMA] = a.solo * (0.4f + 0.6f * car(SOCIABLE));
  if (a.presente > 40 && a.ausente < 60) u[P_ESCONDE] = 0.1f + 0.4f * a.animo * a.confianza;
  if (a.presente > 120) u[P_MUDA] = 0.1f + 0.2f * a.aburre;
  if (a.presente > a.vuelve) u[P_VETE] = 0.1f + 0.3f * a.aburre + 0.3f * (1 - car(SOCIABLE)) - (a.ausente < 25 ? 0.4f : 0);
  int e = P_MIRA;
  float m = -1;
  for (int k = 0; k < N_VISITA; k++) {
    if (u[k] < -5) continue;
    if (k < N_PROYECTO) u[k] += a.gusto[k] * 0.3f + a.ganas[k];
    else u[k] += a.juego[k - P_NADA] * 0.45f;
    u[k] += azar.real() * 0.45f - (k == a.ultimo ? 0.4f : 0) - (k == a.penultimo ? 0.15f : 0);
    if (u[k] > m) m = u[k], e = k;
  }
  if (e < N_PROYECTO) a.ganas[e] = 0;
  return e;
}

void Motor::empiezaVisita(int p) {
  Habitante& a = hab;
  a.cosa[0] = 0;
  switch (p) {
    case V_CURIOSEA:
    case V_COGE: {  // algo de lo que hay, a poder ser distinto de lo último
      a.id[0] = 0;
      int otro = 0;
      for (int v = 0; v < 90 && !a.id[0]; v++) {
        const int x = 6 + azar.hasta(mayor(w - 12, 1)), y = 6 + azar.hasta(mayor(h - 12, 1)), id = g[idx(x, y)] >> 4;
        if (!id || (p == V_COGE && ((elem[id].tipo != POLVO && elem[id].tipo != LIQUIDO) || elem[id].conTemp))) continue;
        a.sitioX = x, a.sitioY = y;
        if (id == a.id[1] && v < 60) otro = id;
        else a.id[0] = id;
      }
      if (!a.id[0]) a.id[0] = otro;
      if (!a.id[0]) return termina(0);
      a.id[1] = a.id[0];
      copiaTexto(a.cosa, elem[a.id[0]].nombre, sizeof a.cosa);
      a.nLleva = 0;
      a.tx = entre((float)a.sitioX, 14.0f, w - 14.0f), a.ty = mayor(a.sitioY - w * 0.055f - 8, 12.0f);
      break;
    }
    case V_SIGUE: {
      a.tras = -1;
      for (int v = 0; v < 40 && nPart && a.tras < 0; v++) {
        const int k = azar.hasta(nPart);
        if (part[k].esp < MAX_ESP) a.tras = (i16)k, copiaTexto(a.cosa, esp[part[k].esp].nombre, sizeof a.cosa);
      }
      if (a.tras < 0) return termina(0);
      break;
    }
    case V_POSA: {
      const int x = (int)azar.rango(w * 0.1f, w * 0.9f);
      a.tx = (float)x, a.ty = entre(posadero(x) - w * 0.024f, 10.0f, h - 6.0f);
      break;
    }
    default: break;
  }
}

void Motor::sueltaLoQueLleva() {
  Habitante& a = hab;
  if (!a.nLleva) return;
  if (!elem[a.lleva].usado) {
    a.nLleva = 0;
    return;
  }
  const int R = (int)(w * 0.03f) + 3;
  for (int v = 0; v < 12; v++) {
    const int x = (int)a.x + azar.hasta(9) - 4, y = (int)a.y + R + azar.hasta(4 + v);
    if (!dentro(x, y) || g[idx(x, y)] >> 4) continue;
    g[idx(x, y)] = nace(a.lleva);
    a.nLleva--;
    return;
  }
  if (a.reloj > 6) a.nLleva = 0;  // no hay hueco: se lo queda
}

void Motor::pasoVisita() {
  Habitante& a = hab;
  const float llega = absf(a.tx - a.x) + absf(a.ty - a.y);
  a.reloj += DT;
  switch (a.proyecto) {
    case V_CURIOSEA:
      a.mx = (float)a.sitioX, a.my = (float)a.sitioY;
      if (a.fase == 0 && (llega < 16 || a.reloj > 7)) {
        a.fase = 1, a.reloj = 0;
        const Elem& e = elem[a.id[0]];
        if (azar.hasta(100) < 62 && e.usado)
          di(e.conTemp && e.temp > 60 ? QUEMA : e.conTemp && e.temp < 4 ? HIELA : e.luz && azar.hasta(2) ? LUCE : e.tipo == LIQUIDO ? LIQUIDA : e.tipo == POLVO ? POLVO_ : e.tipo == GAS ? GAS_ : QUIETA, 2.2f);
      } else if (a.fase == 1) {
        if (a.reloj > 1.5f && azar.hasta(40) == 0) a.tx = entre(a.sitioX + azar.rango(-26, 26), 14.0f, w - 14.0f);  // lo mira desde otro lado
        if (a.reloj > 6) termina(0.25f);
      }
      break;

    case V_COGE:
      if (a.fase == 0) {
        a.mx = (float)a.sitioX, a.my = (float)a.sitioY;
        if (llega < 16 || a.reloj > 7) a.fase = 1, a.reloj = 0, a.vozT <= 0 && azar.hasta(2) ? di(COGE, 2.2f) : false;
      } else if (a.fase == 1) {
        for (int v = 0; v < 30 && a.nLleva < 16 && motasLibres() > 3; v++) {
          const int x = a.sitioX + azar.hasta(17) - 8, y = a.sitioY + azar.hasta(17) - 8;
          if (!dentro(x, y) || g[idx(x, y)] >> 4 != a.id[0]) continue;
          g[idx(x, y)] = 0;
          echaMota((float)x, (float)y, 0, 0, a.id[0], M_VUELVE);
          a.lleva = (u8)a.id[0], a.nLleva++;
          break;
        }
        if (a.nLleva >= 16 || a.reloj > 2.5f) {
          if (!a.nLleva) return termina(0);
          a.fase = 2, a.reloj = 0;
          if (!a.modo) a.tx = a.x < w * 0.5f ? azar.rango(w * 0.6f, w * 0.92f) : azar.rango(w * 0.08f, w * 0.4f), a.ty = entre(posadero((int)a.tx) - h * 0.2f, 16.0f, h * 0.8f);
        }
      } else if (a.fase == 2) {  // de camino; si es un encargo, espera a que le digan dónde
        a.mx = a.tx, a.my = a.ty + 20;
        if (a.modo ? a.reloj > 30 : llega < 14 || a.reloj > 8) a.fase = 3, a.reloj = 0;
      } else {
        a.mx = a.x, a.my = a.y + 30;
        sueltaLoQueLleva();
        if (!a.nLleva) {
          if (a.vozT <= 0 && azar.hasta(3) == 0) di(SUELTA, 2);
          termina(0.35f);
        }
      }
      break;

    case V_SIGUE: {
      if (a.tras >= nPart || part[a.tras].esp >= MAX_ESP || a.reloj > 11) return termina(0.3f);
      const Part& p = part[a.tras];
      a.tx = entre(p.x - 16.0f * (p.vx < 0 ? -1 : 1), 10.0f, w - 10.0f), a.ty = entre(p.y - 14.0f, 10.0f, h - 10.0f);
      a.mx = p.x, a.my = p.y;
      a.solo = mayor(0.0f, a.solo - DT / 25);
      if (a.fase == 0 && llega < 40) a.fase = 1, azar.hasta(100) < 60 ? di(BICHO, 2.2f) : false;
      break;
    }

    case V_POSA:
      if (a.fase == 0 && (llega < 5 || a.reloj > 8)) a.fase = 1, a.reloj = 0, a.modo = (u8)(8 + azar.hasta(10)), azar.hasta(100) < 45 ? di(SIENTA, 2.2f) : false;
      if (a.fase == 1) {
        if (azar.hasta(60) == 0) a.mx = w * azar.real(), a.my = h * azar.real();
        a.cansa = mayor(0.0f, a.cansa - DT / 90);
        if (a.reloj > a.modo) termina(0.2f);
      }
      break;

    case V_BAILA:
      a.tx = w * 0.5f + seno(a.reloj * 2.4f + a.r.tono) * w * 0.3f, a.ty = h * 0.32f + coseno(a.reloj * 4.8f) * h * 0.13f;
      a.mx = a.tx, a.my = a.ty;
      if (nTick % 20 == 0) a.late = 1;
      if (a.reloj > 6) a.animo = menor(1.0f, a.animo + 0.1f), termina(0.3f);
      break;

    case V_GUION:
      if ((a.guion -= DT) < 0) termina(0.2f);
      break;
    default: break;
  }
}

// ---------------------------------------------------------------- dirigido
// Una mente lo mueve. Lo que tuviera entre manos lo deja; al rato de no oír nada, vuelve a lo suyo.
void Motor::guion(int que, float x, float y, int id) {
  Habitante& a = hab;
  if (a.fuera) regresa();
  a.saluda = 0;
  a.visibleMeta = 1, a.zoomMeta = 1;
  a.guion = 14;
  if (que == V_COGE) {
    a.sitioX = -1;
    for (int v = 0; v < 400 && a.sitioX < 0; v++) {  // lo más a mano
      const float r = 12 + v * 0.8f;
      const int px = (int)(a.x + azar.rango(-r, r)), py = (int)(a.y + azar.rango(-r, r));
      if (dentro(px, py) && g[idx(px, py)] >> 4 == id) a.sitioX = px, a.sitioY = py;
    }
    if (a.sitioX < 0) return;
    a.proyecto = V_COGE, a.fase = 0, a.modo = 1, a.reloj = 0, a.nLleva = 0, a.id[0] = id;
    copiaTexto(a.cosa, elem[id].nombre, sizeof a.cosa);
    a.tx = entre((float)a.sitioX, 14.0f, w - 14.0f), a.ty = mayor(a.sitioY - w * 0.055f - 8, 12.0f);
    a.vozT = mayor((float)a.vozT, 0.01f);  // quien habla es la mente
    return;
  }
  if (que == V_SIGUE) {
    a.proyecto = V_SIGUE, a.fase = 1, a.reloj = -8, a.tras = -1;
    for (int k = 0; k < nPart && a.tras < 0; k++)
      if (part[k].esp == id) a.tras = (i16)k;
    if (a.tras < 0) a.proyecto = P_NADA;
    return;
  }
  const bool carga = a.proyecto == V_COGE && a.nLleva && a.fase == 2;
  if (que == V_COGE + 100) {  // suelta
    if (carga) a.fase = 3, a.reloj = 0;
    return;
  }
  if (carga && que == V_GUION) {  // va adonde le digan, con lo que lleva
    a.tx = x, a.ty = y, a.reloj = 0;
    return;
  }
  if (que == V_POSA) a.tx = x, a.ty = entre(posadero((int)x) - w * 0.024f, 10.0f, h - 6.0f);
  if (que == V_GUION) a.tx = x, a.ty = y;
  if (que == V_BAILA) {
    a.proyecto = V_BAILA, a.fase = 0, a.reloj = 0;
    return;
  }
  a.proyecto = V_GUION, a.fase = 0, a.reloj = 0;
}
void Motor::sienta(int que) {
  Habitante& a = hab;
  a.rabia = a.miedo = a.caricia = 0;
  a.sueno = 0;
  switch (que) {
    case 0: a.animo = 1, a.late = 1; break;                      // alegría
    case 1: a.animo = 0.02f; break;                              // tristeza
    case 2: a.rabia = 1, a.animo = 0.2f; break;                  // rabia
    case 3: a.miedo = 0.9f, a.animo = 0.3f; break;               // miedo
    case 4: a.caricia = 1.2f, a.animo = 0.9f; break;             // ternura
    case 5: a.miedo = 0.48f, a.late = 1, a.susto = 1; break;     // sorpresa
    case 6: a.sueno = 3, a.cansa = 0.9f; break;                  // sueño
    default: a.animo = 0.6f; break;                              // calma
  }
}

}  // namespace demiurgo
