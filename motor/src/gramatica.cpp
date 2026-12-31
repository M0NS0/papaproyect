// Demiurgo · gramatica.cpp — inventar leyes.
//
// Un universo es un texto, así que inventarse uno es escribir. Aquí hay una gramática: normas que
// dicen de qué se compone un mundo, un cuadro o una catástrofe, con huecos que se rellenan al azar, y
// huecos dentro de los huecos. Lo que sale es Génesis, línea a línea, y el motor lo cumple según se
// escribe, igual que si lo dictara alguien. Con la misma semilla sale el mismo mundo; con otra, no.
//
// En una norma (repertorio.h):
//   [3~9] [0.2~0.9]      un número al azar         [a|b|c]     una de esas cosas, con más huecos dentro
//   &nombre              una línea de otra norma; sola en su línea, un bloque entero de ella
//   $A=…  $A             se apunta algo y lo usa    $1..$5     los colores vivos de hoy ($1+ claro, $1- oscuro)
//   $0 $6                tinta y papel              $7 $8 $9   el cielo, de arriba abajo
//   $P $Q $S             lo que más hay ahora, otra cosa que haya y algo sólido (si no hay, la línea se salta)
//   $T $x $y $N          los segundos que lleva el universo, dónde está quien vive aquí y cómo se llama
//   >nombre              una línea de otra norma, como orden
//   *4 línea             cuatro veces, y cada vez distinta        %30 línea   solo tres de cada diez veces
//   !palabra …           avisos para quien vive ahí (directiva)
// Los colores #rrggbb escritos a mano salen cada vez un poco cambiados.
#include "motor.h"
#include "mundos.h"

namespace demiurgo {

static_assert(N_GESTOS <= MAX_GESTO && N_MUNDOS < 255, "no caben en los recuerdos");

static const char HEXA[] = "0123456789abcdef";
static const Norma* norma(const char* s, int n) {
  for (const Norma& q : NORMAS)
    if (largo(q.nombre) == n && cual(s, n, q.nombre) == 0) return &q;
  return nullptr;
}
// Una de las líneas de una norma. "3:texto" pesa por tres.
static const char* rama(const char* t, Azar& z, const char*& fin) {
  int total = 0, v = 0;
  for (int vuelta = 0; vuelta < 2; vuelta++) {
    if (vuelta) v = z.hasta(total);
    for (const char* p = t; *p;) {
      while (*p == '\n') p++;
      if (!*p) break;
      int peso = 1;
      if (p[0] >= '1' && p[0] <= '9' && p[1] == ':') peso = p[0] - '0', p += 2;
      fin = p;
      while (*fin && *fin != '\n') fin++;
      if (!vuelta) total += peso;
      else if ((v -= peso) < 0) return p;
      p = fin;
    }
  }
  return fin = t;
}

static void deTono(float h, float s, float v, u8* c) {
  h -= suelo(h);
  s = entre(s, 0.0f, 1.0f), v = entre(v, 0.0f, 1.0f);
  for (int k = 0; k < 3; k++) {
    const float q = absf((h + (3 - k) / 3.0f - suelo(h + (3 - k) / 3.0f)) * 6 - 3) - 1;
    c[k] = (u8)(255 * v * (1 - s + s * entre(q, 0.0f, 1.0f)));
  }
}

// Los colores de un mundo. Casi siempre salen de repartir el círculo de una forma u otra; a veces, de
// una lista de buenas compañías, girada un poco para que no sea nunca la misma.
void Motor::paleta(const char* tipo, int n) {
  Inventor& v = inventor;
  Azar& z = v.az;
  int modo = cual(tipo, n, "vivo,pastel,neon,tierra,mono,apagado");
  const int fondo = cual(tipo, n, "noche,dia,papel,ocaso,abismo");
  if (modo < 0) modo = z.hasta(6);
  float h0 = z.real();
  if (enSuCasa() && !n) {  // su humor también pinta
    if (hab.rabia > 0.45f) h0 = z.rango(-0.05f, 0.05f), modo = 0;
    else if (hab.animo < 0.3f && z.hasta(2)) modo = 5;
  }
  if (enSuCasa() && hab.r.etapa == E_COLOR) h0 = hab.r.etapaTono / 256.0f + z.rango(-0.05f, 0.05f), modo = z.hasta(3) ? 4 : modo;
  const int trato = z.hasta(7);
  float h1[5];
  for (int k = 0; k < 5; k++) switch (trato) {
      case 0: h1[k] = h0 + (k - 2) * 0.06f; break;                                 // vecinos
      case 1: h1[k] = h0 + (k & 1) * 0.5f + (k - 2) * 0.025f; break;               // opuestos
      case 2: h1[k] = h0 + (k % 3) / 3.0f + (k > 2 ? 0.04f : 0); break;             // tres
      case 3: h1[k] = h0 + (k == 0 ? 0 : k & 1 ? 0.42f : 0.58f) + k * 0.015f; break;  // uno y los de enfrente
      case 4: h1[k] = h0 + k / 5.0f; break;                                        // toda la rueda
      case 5: h1[k] = h0 + (k == 4 ? 0.5f : k * 0.035f); break;                    // una familia y un intruso
      default: h1[k] = z.real();
    }
  static const float SA[] = {0.8f, 0.38f, 0.95f, 0.55f, 0.6f, 0.35f}, VA[] = {0.88f, 0.96f, 1.0f, 0.62f, 0.8f, 0.7f};
  for (int k = 0; k < 5; k++) {
    if (modo == 4) h1[k] = h0 + z.rango(-0.02f, 0.02f);
    if (modo == 3) h1[k] = 0.06f + 0.09f * (h1[k] - suelo(h1[k])) + (k == 4 ? 0.35f : 0);
    const float claro = modo == 4 ? 0.3f + 0.17f * k : VA[modo] * (0.72f + 0.28f * ((k * 2 + 1) % 5) / 4);
    deTono(h1[k], SA[modo] * z.rango(0.8f, 1.1f), claro, v.pal[1 + k]);
  }
  if (modo < 3 && z.hasta(3) == 0) {
    const u32* c = COMPANIAS[z.hasta(N_COMPANIAS)];
    for (int k = 0; k < 5; k++)
      for (int q = 0; q < 3; q++) v.pal[1 + k][q] = (u8)entre((int)(c[k] >> (16 - 8 * q) & 255) + z.hasta(31) - 15, 0, 255);
  }
  for (int k = 4; k > 0; k--) {  // en qué papel cae cada uno también es azar
    const int j = z.hasta(k + 1);
    for (int q = 0; q < 3; q++) {
      const u8 o = v.pal[1 + k][q];
      v.pal[1 + k][q] = v.pal[1 + j][q], v.pal[1 + j][q] = o;
    }
  }
  deTono(h0 + 0.5f, 0.5f, 0.1f, v.pal[0]);
  deTono(h0 + z.rango(-0.1f, 0.1f), 0.1f, 0.96f, v.pal[6]);
  const int f = enSuCasa() && hab.r.etapa == E_NOCHE ? z.hasta(3) * 2 % 6 : fondo >= 0 ? fondo : modo == 2 ? 0 : z.hasta(9) < 5 ? 0 : 1 + z.hasta(3);
  const float hc = f == 3 ? 0.02f + 0.07f * z.real() : h0 + (z.hasta(2) ? 0.5f : 0) + z.rango(-0.08f, 0.08f);
  for (int k = 0; k < 3; k++) switch (f) {
      case 0: deTono(hc + k * 0.02f, 0.65f, 0.05f + 0.06f * k, v.pal[7 + k]); break;
      case 1: deTono(hc + k * 0.02f, 0.55f - 0.2f * k, 0.72f + 0.12f * k, v.pal[7 + k]); break;
      case 2: deTono(hc, 0.06f + 0.03f * k, 0.95f - 0.02f * k, v.pal[7 + k]); break;
      case 3: deTono(hc - 0.35f + k * 0.17f, 0.6f, 0.3f + 0.3f * k, v.pal[7 + k]); break;
      default: deTono(hc, 0.8f, 0.09f - 0.035f * k, v.pal[7 + k]);
    }
}

int Motor::expande(const char* s, const char* fin, char* d, int n, int tam, Azar& z, int prof) {
  Inventor& v = inventor;
  auto pega = [&](const char* q, int l) {
    while (l-- > 0 && *q && n < tam - 1) d[n++] = *q++;
  };
  auto numero = [&](float f, int dec) {
    char b[16];
    int k = 0;
    const int esc = dec > 1 ? 100 : dec ? 10 : 1;
    if (f < 0 && f * esc < -0.5f) pega("-", 1);
    int q = (int)(absf(f) * esc + 0.5f);
    for (int i = 0; i < menor(dec, 2); i++) b[k++] = HEXA[q % 10], q /= 10;
    if (dec) b[k++] = '.';
    do b[k++] = HEXA[q % 10], q /= 10;
    while (q && k < 15);
    while (k && n < tam - 1) d[n++] = b[--k];
  };
  auto color = [&](const u8* c, float f, float mas) {
    pega("#", 1);
    for (int k = 0; k < 3; k++) {
      const int q = entre((int)(c[k] * f + mas), 0, 255);
      const char b[2] = {HEXA[q >> 4], HEXA[q & 15]};
      pega(b, 2);
    }
  };
  if (prof > 9) return n;
  while (s < fin && n < tam - 1) {
    const char c = *s;
    if (c == '[') {
      const char *f = s + 1, *op[24];
      int hondo = 1, nop = 1;
      op[0] = f;
      bool cifras = false;
      for (; f < fin; f++) {
        if (*f == '[') hondo++;
        else if (*f == ']' && !--hondo) break;
        else if (*f == '|' && hondo == 1 && nop < 23) op[nop++] = f + 1;
        else if (*f == '~' && hondo == 1) cifras = true;
      }
      op[nop] = f + 1;
      if (cifras && nop == 1) {
        float lim[2] = {0, 0};
        int dec = 0, q = 0;
        for (const char* p = s + 1; p < f; q++, p++) {
          const bool menos = *p == '-';
          p += menos;
          float e = 1;
          int nd = -1;
          for (; p < f && *p != '~'; p++) {
            if (*p == '.') nd = 0;
            else if (nd < 0) lim[q & 1] = lim[q & 1] * 10 + (*p - '0');
            else lim[q & 1] += (*p - '0') * (e *= 0.1f), nd++;
          }
          if (menos) lim[q & 1] = -lim[q & 1];
          dec = mayor(dec, nd);
        }
        numero(dec > 0 ? z.rango(lim[0], lim[1]) : lim[0] + z.hasta((int)(lim[1] - lim[0]) + 1), dec);
      } else {
        const int k = z.hasta(nop);
        if ((n = expande(op[k], op[k + 1] - 1, d, n, tam, z, prof + 1)) < 0) return n;
      }
      s = f + 1;
    } else if (c == '&') {
      char nombre[24];
      const char* q = ++s;
      int l = 0;
      if (s < fin && *s == '[') {  // &[una|otra]
        int hondo = 0;
        do hondo += *s == '[' ? 1 : *s == ']' ? -1 : 0, s++;
        while (s < fin && hondo);
        l = mayor(expande(q, s, nombre, 0, sizeof nombre, z, prof + 1), 0), q = nombre;
      } else {
        while (s < fin && (esLetra(*s) || esCifra(*s))) s++;
        l = (int)(s - q);
      }
      if (cual(q, l, "nom") == 0) {  // un nombre que no exista todavía
        char b[14];
        int k = 0;
        for (int intento = 0; intento < 20; intento++) {
          const char* f;
          k = 0;
          for (int i = 2 + z.hasta(2); i--;) {
            const char* r = rama(SILABAS_, z, f);
            while (r < f && k < 11) b[k++] = *r++;
          }
          b[k] = 0;
          bool libre = buscaElem(b, k) < 0 && buscaEsp(b, k) < 0 && !Expresion::esFuncion(b, k) && cual(b, k, RESERVADAS) < 0;
          for (const char(&q2)[14] : v.var) libre &= !igual(q2, b);
          if (libre) break;
        }
        pega(b, k);
      } else if (cual(q, l, "cuerpo") == 0) {  // un bicho que nadie ha visto: simétrico, como casi todos
        const int L = 4 + z.hasta(4), A = 1 + z.hasta(3);
        char m_[4][8];
        int pintadas = 0;
        const float gordo = z.rango(0.6f, 1.1f), punta = z.rango(0.2f, 0.8f);
        for (int j = 0; j <= A; j++)
          for (int i = 0; i < L; i++) {
            const float x = absf(i / (L - 1.0f) - punta) * 1.5f, y = (float)j / A;
            const bool si = pintadas < 24 && (j ? m_[j - 1][i] != '.' || z.hasta(5) == 0 : true) && z.real() < gordo * (1.25f - x * 0.8f - y * 0.75f) + (j ? 0 : 0.35f);
            m_[j][i] = !si ? '.' : z.hasta(4) == 0 ? "+*@+"[z.hasta(4)] : '#';
            if (si) pintadas += j ? 2 : 1;
          }
        m_[0][(int)(punta * (L - 1))] = '#';
        pega("\"", 1);
        for (int j = -A; j <= A; j++) {
          if (j > -A) pega("|", 1);
          pega(m_[j < 0 ? -j : j], L);
        }
        pega("\"", 1);
      } else if (const Norma* q2 = norma(q, l)) {
        const char* f;
        const char* r = rama(q2->texto, z, f);
        if ((n = expande(r, f, d, n, tam, z, prof + 1)) < 0) return n;
      } else {
        char b[40];
        copiaTexto(b, "norma desconocida ", sizeof b);
        copiaTexto(b + 18, q, menor(l + 1, 20));
        emite(E_ERROR, b);
      }
    } else if (c == '$' && s + 1 < fin) {
      char q = s[1];
      s += 2;
      if (q == '[') {  // $[1~5]: uno de esos colores
        const char* f = s;
        while (f < fin && *f != ']') f++;
        char b[4];
        expande(s - 1, f + (f < fin), b, 0, sizeof b, z, prof + 1);
        q = b[0], s = f + (f < fin);
      }
      if (esCifra(q)) {
        const u8* c3 = v.pal[q - '0'];
        if (s < fin && *s == '+') color(c3, 0.72f, 72), s++;
        else if (s < fin && *s == '-') color(c3, 0.6f, 0), s++;
        else color(c3, 1, 0);
      } else if (q >= 'A' && q < 'A' + N_VAR) {
        pega(v.var[q - 'A'], 13);
      } else if (q == 'T') {
        numero(t, 1);
      } else if (q == 'X') {  // de lo que está hablando quien vive aquí
        if (!hab.cosa[0]) return -1;
        pega(hab.cosa, 13);
      } else if (q == 'N') {
        pega(hab.r.nombre[0] ? hab.r.nombre : "Demiurgo", 13);
      } else if (q == 'P' || q == 'Q' || q == 'S') {
        int e = 0;
        float m = 0;
        for (int k = 1; k < MAX_ELEM; k++) {
          if (!elem[k].usado || sig.pct[k] < 0.05f || (q == 'S' && elem[k].tipo != SOLIDO)) continue;
          const float g_ = q == 'P' ? sig.pct[k] : z.real();
          if (g_ > m && !(q == 'Q' && igual(v.primero, elem[k].nombre))) m = g_, e = k;
        }
        if (q == 'P') copiaTexto(v.primero, elem[e].nombre, sizeof v.primero);
        if (!e) return -1;  // no hay: esta línea sobra
        pega(elem[e].nombre, 13);
      } else if (q == 'x') numero(entre(hab.vivo ? hab.x * 100 / w : 50, 5.0f, 95.0f), 0);
      else if (q == 'y') numero(entre(hab.vivo ? hab.y * 100 / h : 50, 5.0f, 95.0f), 0);
      else pega("$", 1), s--;
    } else if (c == '#' && s + 6 < fin + 0 && prof < 9) {
      u8 q[3] = {0, 0, 0};
      int k = 1;
      for (; k < 7 && s + k < fin; k++) {
        const char e = s[k];
        const int val = esCifra(e) ? e - '0' : e >= 'a' && e <= 'f' ? e - 'a' + 10 : -1;
        if (val < 0) break;
        q[(k - 1) / 2] = (u8)(q[(k - 1) / 2] * 16 + val);
      }
      if (k < 7) pega("#", 1), s++;
      else {
        for (int e = 0; e < 3; e++) q[e] = (u8)entre(q[e] + (int)((v.semilla >> (e * 5 + 3) & 31) - 15) * (q[e] > 24 && q[e] < 240 ? 1 : 0), 0, 255);
        color(q, 1, 0), s += 7;
      }
    } else d[n++] = c, s++;
  }
  d[n] = 0;
  return n;
}

// Entra en un bloque: si tiene varios, separados por ~, en uno cualquiera.
void Motor::abre(const char* bloque) {
  Inventor& v = inventor;
  if (v.nivel >= N_NIVEL) return;
  int total = 1;
  for (const char* p = bloque; *p; p++) total += p[0] == '\n' && p[1] == '~';
  int k = v.az.hasta(total);
  const char* p = bloque;
  for (; k; p++) k -= p[0] == '\n' && p[1] == '~';
  if (p != bloque) p++;  // detrás de la ~
  v.donde[v.nivel] = p;
  v.veces[v.nivel++] = 0;
}

// Qué se puede pedir: una clase (arte, minimundo, casa, alquimia, sueno), un mundo por su nombre, un
// gesto sobre lo que hay, un final, o nada y que sea lo que sea.
static int mundoDe(const char* s, int n, Azar& z) {
  int cuantos = 0, e = -1;
  const int clase = cual(s, n, CLASES);
  for (int k = 0; k < N_MUNDOS; k++) {
    if (n && clase < 0 ? cual(s, n, MUNDOS[k].nombre) < 0 : clase >= 0 && MUNDOS[k].clase != clase) continue;
    if (z.hasta(++cuantos) == 0) e = k;
  }
  return e;
}
int Motor::claseMundo(int k) { return k >= 0 && k < N_MUNDOS ? MUNDOS[k].clase : -1; }
const char* Motor::nombreMundo(int k) { return k >= 0 && k < N_MUNDOS ? MUNDOS[k].nombre : ""; }
int Motor::cuantosMundos() { return N_MUNDOS; }
const char* Motor::nombreGesto(int k) { return GESTOS[k].nombre; }
int Motor::cuantosGestos() { return N_GESTOS; }
int Motor::buscaFinal(const char* s) {
  for (int i = 0; i < N_FINALES; i++)
    if (cual(s, largo(s), FINALES[i].nombre) == 0) return i;
  return -1;
}

static void olvida(Inventor& v, bool todo) {  // $G y $H se quedan: un gesto puede preguntar dónde estaba el volcán
  for (int k = 0; k < (todo ? N_VAR : 6); k++) v.var[k][0] = 0;
  v.primero[0] = 0;
}

void Motor::empiezaMundo(int k, u32 semilla_) {
  Inventor& v = inventor;
  v.semilla = semilla_ ? semilla_ : 1;
  v.az.semilla(revuelve(v.semilla));
  v.mundo = (i16)k;
  v.nivel = 0;
  v.gesto = false;
  olvida(v, true);
  paleta("", 0);
  abre(MUNDOS[k].leyes);
  v.pedido = deCola;
  v.vivo = true;
}

bool Motor::inventa(int que, const char* tema, int n, u32 semilla_) {  // que: 0 mundo, 1 gesto, 2 final, -1 no lo dice
  const bool dicha = semilla_ != 0;
  if (!dicha) semilla_ = azar.sig();
  Azar z;
  z.semilla(revuelve(semilla_ ^ 0x5bd1e995u));
  const int k = que > 0 ? -1 : mundoDe(tema, n, z);
  if (k < 0) {  // lo que se hace sobre lo que ya hay
    if (que == 0) return false;
    if (!n) return que == 1 ? haceGesto(-1, semilla_) : haceFinal(-1, semilla_);
    for (int i = 0; i < N_GESTOS && que != 2; i++)
      if (cual(tema, n, GESTOS[i].nombre) >= 0) return haceGesto(i, semilla_);
    for (int i = 0; i < N_FINALES && que != 1; i++)
      if (cual(tema, n, FINALES[i].nombre) >= 0) return haceFinal(i, semilla_);
    return false;
  }
  if (enSuCasa()) return imagina(k, semilla_);
  if (dicha) azar.semilla(revuelve(semilla_ + 9));
  pendiente[0] = 0;
  if (tejiendo && vivoUniverso) disolucion = 28;
  else nuevoUniverso();
  copiaTexto(pendiente, MUNDOS[k].nombre, sizeof pendiente);
  for (int i = 0; pendiente[i]; i++)
    if (pendiente[i] == '/') pendiente[i] = 0;
  pendiente[0] = (char)(pendiente[0] - 32);
  if (disolucion <= 0) copiaTexto(universo, pendiente, sizeof universo), pendiente[0] = 0;
  empiezaMundo(k, semilla_);
  return true;
}

// Un bloque suelto sobre lo que ya hay: los colores siguen siendo los de este mundo.
static bool vale(Motor& m, const char* si) { return !*si || m.cumple(si); }
int Motor::buscaGesto(const char* s, int n) {
  for (int i = 0; i < N_GESTOS; i++)
    if (cual(s, n, GESTOS[i].nombre) >= 0) return i;
  return -1;
}
int Motor::buscaMundo(const char* s, int n) {
  int k = 0;
  while (k < N_MUNDOS && cual(s, n, MUNDOS[k].nombre) < 0) k++;
  return k < N_MUNDOS ? k : -1;
}
// Cuánto le va cada gesto: nace con unas manías que no tiene nadie más, y encima aprende.
float Motor::simpatia(int gesto_) const {
  if (!enSuCasa()) return 1;
  u32 s = hab.r.tono * 131u + gesto_ * 977u;
  for (const char* q = hab.r.nombre; *q; q++) s = s * 31 + (u8)*q;
  return entre(0.2f + (revuelve(s) & 1023) / 640.0f + hab.r.mana[gesto_] / 50.0f, 0.1f, 3.5f);
}
int Motor::gestoDe(const char* solo, u32 semilla_) {
  Azar z;
  z.semilla(revuelve(semilla_ + 11));
  int k = -1;
  float suma = 0;
  // Lo que pega con este mundo, o a veces lo que pegaría con otro
  const char* suyos = inventor.mundo < 0 ? "" : MUNDOS[z.hasta(6) ? inventor.mundo : z.hasta(N_MUNDOS)].gestos;
  for (int i = 0; i < N_GESTOS; i++) {
    const char* n = GESTOS[i].nombre;
    float peso = solo ? (cual(n, largo(n), solo) >= 0 ? 3 : 0) : *suyos && cual(n, largo(n), suyos) >= 0 ? 7 : GESTOS[i].suelto;
    if (peso <= 0 || i == hecho || !vale(*this, GESTOS[i].si)) continue;
    suma += peso *= simpatia(i);
    if (z.real() * suma < peso) k = i;
  }
  return k;
}
// Las leyes de este bloque, ¿van a traer bichos?
static bool conBichos(const char* s) {
  for (; *s; s++)
    if ((s[0] == 'C' && s[1] == 'R' && s[2] == 'I') || (s[0] == 'N' && s[1] == 'A' && s[2] == 'C') || (s[0] == '&' && s[1] == 'f' && s[2] == 'a')) return true;
  return false;
}
bool Motor::haceGesto(int k, u32 semilla_) {
  Inventor& v = inventor;
  if ((v.vivo || pluma.viva) && !deCola) return false;
  if (k < 0 && (k = gestoDe(nullptr, semilla_)) < 0) return false;
  if (enSuCasa()) haceSitio(4, conBichos(GESTOS[k].leyes));
  v.semilla = semilla_ ? semilla_ : 1;
  v.az.semilla(revuelve(v.semilla + 3));
  v.nivel = 0;
  v.gesto = true;
  v.pedido = deCola;
  pluma.viva = false;
  olvida(v, false);
  abre(GESTOS[k].leyes);
  hecho = (i16)k;
  return v.vivo = true;
}
bool Motor::haceFinal(int k, u32 semilla_) {
  Inventor& v = inventor;
  Azar z;
  z.semilla(revuelve(semilla_));
  int cuantos = 0;
  if (k < 0)
    for (int i = 0; i < N_FINALES; i++) {
      const char* n = FINALES[i].nombre;
      if (hecho == 256 + i || !vale(*this, FINALES[i].si)) continue;
      const char* pega = !enSuCasa() ? "" : hab.rabia > 0.4f ? "terremoto,incendio,bombardeo,estalla,agujero,diluvio,acido" : hab.animo < 0.35f ? "olvido,ceniza,nevada,persiana,tinta,apaga,musgo" : "";
      const int peso = *pega && cual(n, largo(n), pega) >= 0 ? 8 : 1;
      cuantos += peso;
      if (z.hasta(cuantos) < peso) k = i;
    }
  if (k < 0) return false;
  if (enSuCasa()) haceSitio(3, conBichos(FINALES[k].leyes));
  pluma.viva = false;
  v.semilla = semilla_ ? semilla_ : 1;
  v.az.semilla(revuelve(v.semilla + 5));
  v.nivel = 0;
  v.gesto = true;
  v.pedido = deCola;
  olvida(v, false);
  abre(FINALES[k].leyes);
  hecho = (i16)(256 + k);
  return v.vivo = true;
}
const char* Motor::nombreHecho() const { return hecho < 0 ? "" : hecho < 256 ? GESTOS[hecho].nombre : FINALES[hecho - 256].nombre; }

bool Motor::di(const char* lineas, float dura) {
  char b[sizeof hab.voz];
  for (int v = 0;; v++) {
    if (v > 5) return false;
    const char* fin;
    const char* s = rama(lineas, azar, fin);
    bool ya = false;  // no se repite
    const u16 cual_ = (u16)revuelve((u32)(s - lineas) * 131u + (u32)largo(lineas));  // la misma en todas partes
    for (u16 q : hab.dichas) ya |= q == cual_;
    if (ya && v < 5) continue;
    if (expande(s, fin, b, 0, sizeof b, azar, 0) <= 0) continue;
    bool raro = false;  // nadie llama "t2" a una cosa
    for (const char* q = b; *q; q++) raro |= esCifra(*q);
    if (raro) continue;
    hab.dichas[hab.iDicha++ % 12] = cual_;
    break;
  }
  if (b[0] >= 'a' && b[0] <= 'z') b[0] = (char)(b[0] - 32);
  copiaTexto(hab.voz, b, sizeof b);
  hab.vozT = dura + menor(largo(b), 40) * 0.03f;  // lo largo tarda más en leerse
  return true;
}

void Motor::directiva(char* s) {
  int n = 0;
  while (s[n] && s[n] != ' ') n++;
  char* r = s + n;
  while (*r == ' ') r++;
  Habitante& a = hab;
  switch (cual(s, n, "suelo,mar,dia,dice,paleta,obra,mira,suya")) {
    case 0:  // de qué está hecha aquí la tierra firme
      a.suelo = 0;
      while (*r) {
        int l = 0;
        while (r[l] && r[l] != ' ') l++;
        const int id = buscaElem(r, l);
        if (id > 0) a.suelo |= (u16)(1u << id);
        r += l;
        while (*r == ' ') r++;
      }
      break;
    case 1: a.mar = true; break;
    case 2: a.conDia = true; break;
    case 3:
    case 5:  // el nombre de la obra
      if (a.vivo) {
        if (!a.fuera && *r) copiaTexto(a.voz, r, sizeof a.voz), a.vozT = 4;
      } else if (cual(s, n, "obra") == 0) copiaTexto(titulo, r, sizeof titulo), tituloE = 0, tituloT = 3.2f;
      break;
    case 4: paleta(r, largo(r)); break;
    default: break;
  }
}

void Motor::pasoInventor() {
  Inventor& v = inventor;
  for (int vuelta = 0; vuelta < 5 && v.vivo && !obraViva && !pluma.viva && pausa <= 0 && disolucion <= 0; vuelta++) {
    if (!v.nivel) {
      v.vivo = false;
      if (!v.gesto) {  // $7 $8 $9 pasan a ser el cielo que de verdad ha quedado
        for (int k = 0; k < 9; k++) v.pal[7 + k / 3][k % 3] = enSuCasa() ? hab.cielo[k / 3][k % 3] : (u8)cieloMeta[k / 3][k % 3];
        if (enSuCasa()) mundoListo();
      }
      break;
    }
    const int e = v.nivel - 1;
    const char* p = v.donde[e];
    while (*p == '\n') p++;
    if (!*p || *p == '~') {
      v.nivel--;
      continue;
    }
    const char* fin = p;
    while (*fin && *fin != '\n') fin++;
    v.donde[e] = fin;
    const char* s = p;
    char b[MAX_LINEA];
    if (*s == '%') {  // a veces no
      int k = 0;
      while (esCifra(*++s)) k = k * 10 + *s - '0';
      if (!v.veces[e] && v.az.hasta(100) >= k) continue;
      while (*s == ' ') s++;
    }
    if (*s == '*') {  // se repite: no se pasa de línea hasta gastar las veces
      const char* q = ++s;
      while (*s != ' ') s++;
      if (!v.veces[e]) {
        const int l = expande(q, s, b, 0, 8, v.az, 0);
        int k = 0;
        for (int i = 0; i < l; i++) k = k * 10 + b[i] - '0';
        v.veces[e] = (u8)(k + 1);
      }
      if (--v.veces[e] == 0) continue;
      v.donde[e] = p;
      s++;
    }
    if (*s == '$' && s[1] >= 'A' && s[1] < 'A' + N_VAR && s[2] == '=') {
      char(&var)[14] = v.var[(s[1] - 'A') & (N_VAR - 1)];
      const int l = expande(s + 3, fin, b, 0, sizeof b, v.az, 0);
      if (b[0] == '(') {  // entre paréntesis, se calcula ya
        Expresion f;
        Entorno en = entorno();
        en.azar = &v.az;  // para que con la misma semilla dé lo mismo
        const int c = f.compila(b, l, [](void*, const char*, int) { return -1; }, nullptr) ? (int)entre(f.evalua(en), 0.0f, 999.0f) : 0;
        int d = 0;
        if (c > 99) var[d++] = (char)('0' + c / 100);
        if (c > 9) var[d++] = (char)('0' + c / 10 % 10);
        var[d++] = (char)('0' + c % 10), var[d] = 0;
      } else copiaTexto(var, b, sizeof var);
      continue;
    }
    if (*s == '&') {  // el nombre del bloque también puede salir a suertes: &[lluvia|nieve]
      const int l = expande(s + 1, fin, b, 0, 24, v.az, 0);
      if (const Norma* q = norma(b, l)) abre(q->texto);
      else emite(E_ERROR, b);
      continue;
    }
    int l;
    if (*s == '>') {  // una línea cualquiera de esa norma, hecha orden
      char q[28] = "&";
      const int k = expande(s + 1, fin, q, 1, sizeof q, v.az, 0);
      l = expande(q, q + k, b, 0, sizeof b, v.az, 0);
    } else l = expande(s + (*s == '!'), fin, b, 0, sizeof b, v.az, 0);
    if (l < 0) continue;
    if (*s == '!') {
      directiva(b);
      continue;
    }
    tejiendo = true;
    deGesto = v.gesto;
    ejecuta(b, l);
    tejiendo = deGesto = false;
  }
}

}  // namespace demiurgo
