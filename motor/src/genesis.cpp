// Demiurgo · genesis.cpp — el lenguaje Génesis: el texto que crea y altera universos.
//
// Lo escribe una IA en streaming, así que el intérprete es tolerante: acepta
// tildes, mayúsculas, espacios de más, comillas tipográficas o el orden cambiado, y
// cuando no entiende algo lo cuenta (E_ERROR) y sigue con la línea siguiente.
#include "motor.h"
#include "fuente.h"
#include "materia.h"

namespace demiurgo {

constexpr u8 TARDIO = 0x80;  // 0x80|n: materia n de la biblioteca que aún no ha hecho falta

// ---------------------------------------------------------------- utilidades de texto
static bool es(const char* s, int n, const char* k) {
  int i = 0;
  while (i < n && k[i] && s[i] == k[i]) i++;
  return i == n && !k[i];
}
static char sinAcento(int c) {
  if (c < 128) return (char)(c >= 'A' && c <= 'Z' ? c + 32 : c);
  switch (c) {
    case 0xE1: case 0xC1: case 0xE0: case 0xC0: return 'a';
    case 0xE9: case 0xC9: case 0xE8: case 0xC8: return 'e';
    case 0xED: case 0xCD: return 'i';
    case 0xF3: case 0xD3: return 'o';
    case 0xFA: case 0xDA: case 0xFC: case 0xDC: return 'u';
    case 0xF1: case 0xD1: return 'n';
    case 0xD7: case 0xB7: return '*';
    case 0x2212: case 0x2013: case 0x2014: return '-';
    case 0x2264: return '<';
    case 0x2265: return '>';
    case 0x2192: return 1;  // flecha
    default: return 0;      // no significa nada: fuera
  }
}

static const char REGLAS_[] = "cada,tras,cuando,si,repite";

// ¿Lo que hay hasta el paréntesis de cierre son números separados por comas o espacios?
static bool soloNumeros(const char* s, const char* fin) {
  bool hay = false, sep = false;
  for (; s < fin && *s != ')'; s++) {
    if (esCifra(*s) || *s == '.' || *s == '%') hay = true;
    else if (*s == ',' || *s == ' ') sep |= hay;
    else if (*s != '-' || s + 1 >= fin || !(esCifra(s[1]) || s[1] == '.')) return false;
  }
  return s < fin && hay && sep;
}

// Deja una línea en su forma más simple: minúsculas sin tildes (salvo dentro de
// comillas), un espacio entre argumentos y ninguno alrededor de los operadores.
static int normaliza(const char* s, int n, char* d, int tam) {
  const char* fin = s + n;
  while (s < fin && (*s == ' ' || *s == '\t' || ((*s == '-' || *s == '*' || *s == '>') && s + 1 < fin && s[1] == ' '))) s++;
  const char* z0 = s;  // "1. PINTA ...", "2) PINTA ..."
  while (z0 < fin && esCifra(*z0)) z0++;
  if (z0 > s && z0 + 1 < fin && (*z0 == '.' || *z0 == ')') && !esCifra(z0[1]))
    for (s = z0 + 1; s < fin && (*s == ' ' || *s == '-');) s++;
  int k = 0, par = 0, cierre = 0;
  bool hueco = false, pega = false, haz = false, regla = false, prim = true, lista = false;
  char flecha = '>';
  auto echa = [&](char c) {
    if (k < tam - 1) d[k++] = c;
  };
  auto cierraPalabra = [&]() {
    if (!prim || !k) return;
    prim = false;
    regla = cual(d, k, REGLAS_) >= 0;
    if (cual(d, k, "reaccion/ley") >= 0) flecha = '=';
  };
  while (s < fin) {
    const char* ini = s;
    const int c = leeUtf8(s, fin);
    if (!c) break;
    if (cierre) {
      if (c == cierre || (cierre > 255 && c == '"')) {
        echa('"');
        cierre = 0;
        hueco = true;
      } else if (c == '"') {
        echa('\'');
      } else {
        for (const char* q = ini; q < s; q++) echa(*q);
      }
      continue;
    }
    if (c == '"' || c == 0x201C || c == 0xAB || (c == '\'' && (hueco || !k || d[k - 1] == '='))) {
      cierraPalabra();
      if (k && d[k - 1] != ' ' && d[k - 1] != '=') echa(' ');
      echa('"');
      cierre = c == 0x201C ? 0x201D : c == 0xAB ? 0xBB : c;
      hueco = false;
      continue;
    }
    if (c == ' ' || c == '\t' || c == '\r') {
      hueco = true;
      continue;
    }
    const char x = sinAcento(c), sg = s < fin ? *s : (char)0;
    if (!x) continue;
    if (x == '#' && (hueco || !k) && (sg == ' ' || !sg || !k)) break;  // comentario
    if (x == '/' && sg == '/' && (hueco || !k)) break;
    if (x == '`' && !k) return 0;
    if (x == '`' || x == '[' || x == ']' || x == '{' || x == '}') {
      hueco = true;
      continue;
    }
    if (hueco) cierraPalabra();
    if (x == ':') {
      cierraPalabra();
      if (regla && !haz) {
        haz = true;
        for (const char* q = " haz "; *q; q++) echa(*q);
      }
      hueco = true;
      continue;
    }
    // "circulo (50, 50, 20)": un paréntesis que solo agrupa números sobra
    if (x == '(' && !par && k && (hueco || esLetra(d[k - 1])) && soloNumeros(s, fin) && !Expresion::esFuncion(d, k)) {
      lista = hueco = true;
      continue;
    }
    if (x == ')' && lista) {
      lista = false;
      hueco = true;
      continue;
    }
    char o = x;
    if ((x == '<' || x == '>') && sg == '=') s++;  // "<=" vale por "<"
    else if (x == '=' && sg == '=') s++, o = '~';
    else if ((x == '-' || x == '=') && sg == '>') s++, o = flecha;
    else if (x == 1) o = flecha;
    if (o == ',') {
      while (s < fin && *s == ' ') s++;
      bool une = par > 0 || (s < fin && *s == '#');
      if (!une) {  // ¿lista dentro de clave=a,b o simple separador?
        bool clave = false, otra = false;
        for (int z = k - 1; z >= 0 && d[z] != ' '; z--) clave |= d[z] == '=';
        for (const char* z = s; z < fin && *z != ' ' && *z != ','; z++) otra |= *z == '=';
        une = clave && !otra;
      }
      if (une) echa(',');
      hueco = !une;
      continue;
    }
    if (hueco && k && d[k - 1] != ' ') {
      const char a = d[k - 1];
      const bool opA = pega || a == '=' || a == '+' || a == '*' || a == '/' || a == '<' || a == '>' || a == '~' || a == '(' || a == ',' ||
                       a == '&' || a == '|';
      const bool suelto = (o == '+' || o == '-') && sg == ' ';
      const bool opB = suelto || o == '=' || o == '*' || o == '/' || o == '<' || o == '>' || o == '~' || o == ')' || o == '&' || o == '|';
      if (par <= 0 && !opA && !opB) echa(' ');
      pega = suelto;
    } else {
      pega = false;
    }
    hueco = false;
    if (o == '(') par++;
    if (o == ')') par = mayor(0, par - 1);
    echa(o);
  }
  if (cierre) echa('"');
  while (k && (d[k - 1] == ' ' || d[k - 1] == ';')) k--;
  if (k > 1 && d[k - 1] == '.' && (d[k - 2] == ' ' || d[k - 2] == '"')) k--;
  while (k && d[k - 1] == ' ') k--;
  d[k] = 0;
  return k;
}

// Texto -> columnas de 8 bits, como en la fuente pero de un tirón.
static int columnas(const char* s, int n, u8* d, int tam) {
  const char* fin = s + n;
  int k = 0, c;
  while ((c = leeUtf8(s, fin))) {
    const Glifo* q = glifo(c);
    const int an = q ? q->ancho : 2;
    if (k + an + 1 > tam) break;
    for (int i = 0; i < an; i++) d[k++] = q ? q->col[i] : 0;
    d[k++] = 0;
  }
  return k ? k - 1 : 0;
}
// Lee ese dibujo en coordenadas continuas: las letras gigantes salen redondeadas.
static float muestra(const u8* col, int nc, float u, float v) {
  u -= 0.5f;
  v -= 0.5f;
  const int c = (int)suelo(u), f = (int)suelo(v);
  const float fu = u - c, fv = v - f;
  auto bit = [&](int cc, int ff) { return cc >= 0 && cc < nc && ff >= 0 && ff < 8 && (col[cc] >> ff & 1); };
  const bool A = bit(c, f), B = bit(c + 1, f), C = bit(c, f + 1), D = bit(c + 1, f + 1);
  if (A && D && !B && !C) return absf(fu - fv) < 0.55f ? 1.0f : 0.0f;  // trazo en diagonal: que no se estrangule
  if (B && C && !A && !D) return absf(fu + fv - 1) < 0.55f ? 1.0f : 0.0f;
  return A * (1 - fu) * (1 - fv) + B * fu * (1 - fv) + C * (1 - fu) * fv + D * fu * fv;
}

static int cifraHex(char c) {
  if (esCifra(c)) return c - '0';
  if (c >= 'A' && c <= 'F') c += 32;
  return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}
static bool leeColor(const char* s, int n, u8* rgb) {
  if (n && *s == '#') s++, n--;
  else
    for (const Naturaleza& c : COLORES)
      if (es(s, n, c.nombre)) {
        s = c.leyes;
        n = 6;
        break;
      }
  if (n != 3 && n != 6 && n != 8) return false;
  for (int k = 0; k < 3; k++) {
    const int a = cifraHex(s[n == 3 ? k : k * 2]), b = n == 3 ? a : cifraHex(s[k * 2 + 1]);
    if (a < 0 || b < 0) return false;
    rgb[k] = (u8)(a * 16 + b);
  }
  return true;
}
static int leeColores(const char* s, int n, u8 (*c)[3], int max) {
  int k = 0, i = 0;
  while (i < n && k < max) {
    int j = i;
    while (j < n && s[j] != ',') j++;
    if (leeColor(s + i, j - i, c[k])) k++;
    i = j + 1;
  }
  return k;
}
static int enBiblioteca(const char* s, int n) {
  for (int k = 0; k < N_MATERIAS; k++)
    if (es(s, n, MATERIAS[k].nombre)) return k;
  return -1;
}

// ---------------------------------------------------------------- intérprete de una orden
struct Trozo {
  const char *s, *v;  // argumento suelto (v nulo) o clave=valor
  i16 n, nv;
  bool texto, usado;
};

struct Interprete {
  static constexpr int MAX_T = 36;
  Motor& m;
  Trozo t[MAX_T];
  int nt = 0;
  const char* orden_ = "";
  int nOrden = 0;

  Interprete(Motor& mm, const char* s, int n) : m(mm) { trocea(s, n); }

  void trocea(const char* s, int n) {
    int i = 0;
    nt = 0;
    while (i < n && nt < MAX_T) {
      while (i < n && s[i] == ' ') i++;
      if (i >= n) break;
      Trozo& q = t[nt++];
      q.v = nullptr;
      q.nv = 0;
      q.usado = false;
      q.texto = s[i] == '"';
      if (q.texto) {
        const int a = ++i;
        while (i < n && s[i] != '"') i++;
        q.s = s + a;
        q.n = (i16)(i - a);
        i++;
        continue;
      }
      const int a = i;
      int ig = -1;
      bool simple = true;  // ¿lo de delante del "=" es una clave y no parte de una reacción?
      while (i < n && s[i] != ' ' && s[i] != '"') {
        if (s[i] == '=' && ig < 0) ig = i;
        if (ig < 0 && !esLetra(s[i]) && !esCifra(s[i]) && i > a) simple = false;
        i++;
      }
      q.s = s + a;
      q.n = (i16)(i - a);
      if (ig > a && simple) {
        q.n = (i16)(ig - a);
        if (ig == i - 1 && i < n && s[i] == '"') {  // clave="texto"
          const int b = ++i;
          while (i < n && s[i] != '"') i++;
          q.v = s + b;
          q.nv = (i16)(i - b);
          q.texto = true;
          i++;
        } else {
          q.v = s + ig + 1;
          q.nv = (i16)(i - ig - 1);
        }
      }
    }
  }

  // --- quejas: se las lee la IA, que se corrige sola
  bool fallo = false;
  void aviso(const char* que, const char* s = nullptr, int n = 0) {
    fallo = true;
    char b[96];
    int k = 0;
    auto mete = [&](const char* q, int l) {
      for (int i = 0; i < l && q[i] && k < 94; i++) b[k++] = q[i];
    };
    for (int i = 0; i < nOrden && k < 20; i++) b[k++] = (char)(orden_[i] >= 'a' && orden_[i] <= 'z' ? orden_[i] - 32 : orden_[i]);
    if (k) mete(": ", 2);
    mete(que, 90);
    if (s) {
      mete(" '", 2);
      mete(s, menor(n, 28));
      mete("'", 1);
    }
    b[k] = 0;
    m.emite(E_ERROR, b);
  }

  // --- números: cualquiera puede ser una fórmula
  static int nombres(void* yo, const char* s, int n) {
    Motor& m = *(Motor*)yo;
    char b[14] = {0};
    if (n > 13) n = 13;
    for (int i = 0; i < n; i++) b[i] = (char)(s[i] >= 'A' && s[i] <= 'Z' ? s[i] + 32 : s[i]);
    int k = m.buscaEsp(b, n);
    if (k >= 0) return MAX_ELEM + k;
    if (n == 1) {  // x, y, r, a, t mandan sobre la biblioteca
      k = m.buscaElem(b, n);
      return k > 0 ? k : -1;
    }
    k = m.buscaElem(b, n);
    if (k >= 0) return k;
    if (enBiblioteca(b, n) >= 0) {
      k = m.asegura(b, n);
      return k > 0 ? k : -1;
    }
    k = cual(b, n, "intentos,fallos,puestas,epoca,cerrado,animo,confianza,obras");
    return k >= 0 ? MAX_ELEM + MAX_ESP + k : -1;
  }
  bool formula(const char* s, int n, Expresion& e) {
    if (e.compila(s, n, nombres, &m)) return true;
    aviso("no entiendo la formula", s, n);
    return false;
  }
  float valor(const char* s, int n, float def) {
    Expresion e;
    if (!formula(s, n, e)) return def;
    return e.evalua(m.entorno());
  }
  Trozo* clave(const char* k) {
    for (int i = 1; i < nt; i++)
      if (t[i].v && !t[i].usado && cual(t[i].s, t[i].n, k) >= 0) {
        t[i].usado = true;
        return &t[i];
      }
    return nullptr;
  }
  Trozo* suelto() {
    for (int i = 1; i < nt; i++)
      if (!t[i].v && !t[i].usado) {
        t[i].usado = true;
        return &t[i];
      }
    return nullptr;
  }
  Trozo* mira() {
    for (int i = 1; i < nt; i++)
      if (!t[i].v && !t[i].usado) return &t[i];
    return nullptr;
  }
  // El argumento siguiente, o el mismo escrito como clave (x=50).
  float num(const char* k, float def, bool* hay = nullptr) {
    Trozo* q = k ? clave(k) : nullptr;
    if (hay) *hay = true;
    if (q) return valor(q->v, q->nv, def);
    q = suelto();
    if (q) return valor(q->s, q->n, def);
    if (hay) *hay = false;
    return def;
  }
  float numClave(const char* k, float def) {
    Trozo* q = clave(k);
    return q ? valor(q->v, q->nv, def) : def;
  }

  float X(float v) const { return entre(v, -400.0f, 500.0f) * m.w * 0.01f; }
  float Y(float v) const { return entre(v, -400.0f, 500.0f) * m.h * 0.01f; }
  float R(float v) const { return entre(v, 0.0f, 400.0f) * menor(m.w, m.h) * 0.01f; }

  int elem(const char* s, int n) {
    const bool nuevo = m.buscaElem(s, n) < 0;
    const int k = m.asegura(s, n);
    if (k < 0) aviso("ya hay 15 elementos; QUITA alguno antes de crear", s, n);
    // Si hay hielo o nieve y nadie ha dicho el clima, a 1 grado ni se funden ni se hiela el mar.
    else if (nuevo && !m.climaDicho && cual(s, n, "hielo/nieve") >= 0) m.ponClima(1);
    return k;
  }
  // Como elem(), pero lo que aún no existe y está en la biblioteca no gasta sitio.
  u8 futuro(const char* s, int n) {
    const int k = m.buscaElem(s, n);
    if (k >= 0) return (u8)k;
    const int b = enBiblioteca(s, n);
    if (b >= 0) return (u8)(TARDIO | b);
    const int q = elem(s, n);
    return (u8)(q < 0 ? 0 : q);
  }
  u8 futuro(const Trozo& q) { return cual(q.v, q.nv, "no/nada/ninguno") >= 0 ? NADIE : futuro(q.v, q.nv); }

  // "3>ceniza"  ->  3 y ceniza
  void cambio(const Trozo& q, float& v, u8& en) {
    int k = 0;
    while (k < q.nv && q.v[k] != '>') k++;
    v = valor(q.v, k, 0);
    en = k + 1 < q.nv ? futuro(q.v + k + 1, q.nv - k - 1) : 0;
  }

  static u8 cien(float v) { return (u8)entre((int)(v * 2.55f + 0.5f), 0, 255); }

  // ---------------------------------------------------------------- ELEMENTO
  static int tipoDe(const char* s, int n) { return cual(s, n, "solido/roca/solid,polvo/arena/powder,liquido/fluido/liquid,gas/gaseoso"); }

  static void ponTipo(Elem& e, Tipo q) {
    e.tipo = q;
    e.dens = q == SOLIDO ? 100 : q == POLVO ? 70 : q == LIQUIDO ? 50 : 4;
    e.cae = q == SOLIDO || q == GAS ? 1 : 3;
    e.fluye = q == LIQUIDO ? 5 : 0;
    e.espesa = 0;
    e.resbala = q == POLVO ? 170 : 0;
  }

  void defineElem(int id, int desde) {
    Elem& e = m.elem[id];
    for (int i = desde; i < nt; i++) {
      Trozo& q = t[i];
      if (q.usado) continue;
      q.usado = true;
      if (!q.v) {
        const int k = tipoDe(q.s, q.n);
        if (k >= 0) {
          if (e.tipo != (Tipo)k || e.provisional) ponTipo(e, (Tipo)k);
        } else if (cual(q.s, q.n, "blando/follaje") >= 0) {
          e.blando = true;
        } else if (cual(q.s, q.n, "duro") >= 0) {
          e.blando = false;
        } else if (q.n && (*q.s == '#' || esLetra(*q.s))) {
          u8 c[4][3];
          const int nc = leeColores(q.s, q.n, c, 4);
          if (nc) copia(e.col, c, sizeof c), e.nCol = (u8)nc;
          else aviso("no entiendo", q.s, q.n);
        }
        continue;
      }
      float v;
      switch (cual(q.s, q.n,
                   "c/color/colores/col,d/densidad/dens,cae/velocidad,fluye/fluidez,espesa/viscosidad/espeso,resbala,vida/dura,"
                   "luz/brillo,brilla/destella,pulso,temp/temperatura,calor/caliente,frio,tipo")) {
        case 0: {
          u8 c[4][3];
          const int nc = leeColores(q.v, q.nv, c, 4);
          if (nc) copia(e.col, c, sizeof c), e.nCol = (u8)nc;
          else aviso("color no valido", q.v, q.nv);
          break;
        }
        case 1: e.dens = (u8)entre(valor(q.v, q.nv, 50), 0.0f, 100.0f); break;
        case 2: e.cae = (u8)entre(valor(q.v, q.nv, 3), 1.0f, 8.0f); break;
        case 3: e.fluye = (u8)entre(valor(q.v, q.nv, 5), 0.0f, 12.0f); break;
        case 4: e.espesa = (u8)menor((int)cien(valor(q.v, q.nv, 0)), 252); break;
        case 5: e.resbala = cien(valor(q.v, q.nv, 60)); break;
        case 6: {
          if (cual(q.v, q.nv, "no/siempre/0") >= 0) {
            e.vidaP = 0;
            break;
          }
          cambio(q, v, e.muere);
          if (v <= 0) {
            e.vidaP = 0;
            break;
          }
          // nace con ~13.5 de energía: hacen falta 14.5/vidaN golpes para acabarla
          float p = 14.5f / (v * TPS);
          e.vidaN = 1;
          while (p > 0.9f && e.vidaN < 15) p = 14.5f / (v * TPS * ++e.vidaN);
          e.vidaP = (u16)entre(p * 65536.0f, 1.0f, 65535.0f);
          break;
        }
        case 7: e.luz = (u8)entre(valor(q.v, q.nv, 0), 0.0f, 10.0f); break;
        case 8: e.brilla = (u8)entre(valor(q.v, q.nv, 0), 0.0f, 10.0f); break;
        case 9: e.pulso = (u8)entre(valor(q.v, q.nv, 0), 0.0f, 15.0f); break;
        case 10:
          e.conTemp = cual(q.v, q.nv, "no") < 0;
          if (e.conTemp) e.temp = (i16)entre(valor(q.v, q.nv, 20), -270.0f, 4000.0f);
          break;
        case 11:
          cambio(q, v, e.calorEn);
          e.calorA = (i16)entre(v, -270.0f, 4000.0f);
          break;
        case 12:
          cambio(q, v, e.frioEn);
          e.frioA = (i16)entre(v, -270.0f, 4000.0f);
          break;
        case 13: {
          const int k = tipoDe(q.v, q.nv);
          if (k >= 0) ponTipo(e, (Tipo)k);
          break;
        }
        default: aviso("no conozco la clave", q.s, q.n);
      }
    }
    e.provisional = false;
    if (!e.nCol) e.nCol = 1;
    // Color de su luz: el de sus dos tonos más vivos, a plena intensidad.
    int c[3], mx = 1;
    for (int k = 0; k < 3; k++) c[k] = e.col[0][k] + e.col[menor(1, e.nCol - 1)][k], mx = mayor(mx, c[k]);
    e.lr = (u8)(c[0] * 255 / mx);
    e.lg = (u8)(c[1] * 255 / mx);
    e.lb = (u8)(c[2] * 255 / mx);
    m.refrescaMascaras();
  }

  // ---------------------------------------------------------------- REACCION a+b=c+d 10 [max=] [dir=] [tambien]
  bool reaccion(bool natural) {
    Trozo* q = natural ? &t[0] : suelto();
    if (!q) {
      aviso("falta a+b=c+d");
      return false;
    }
    q->usado = true;
    const char* p[4] = {nullptr, nullptr, "vacio", "vacio"};
    int l[4] = {0, 0, 5, 5}, k = 0, a = 0;
    bool igual_ = false;
    for (int i = 0; i <= q->n && k < 4; i++)
      if (i == q->n || q->s[i] == '+' || q->s[i] == '=') {
        if (i > a) p[k] = q->s + a, l[k] = i - a;
        if (i < q->n && q->s[i] == '=') {
          igual_ = true;
          k = mayor(k, 1);
        }
        k++;
        a = i + 1;
      }
    if (!p[0] || !p[1] || !igual_) {
      aviso("escribe a+b=c+d", q->s, q->n);
      return false;
    }
    bool suma = false;  // además de la que ya tenga la pareja, en vez de sustituirla
    for (int i = 1; i < nt; i++)
      if (!t[i].v && !t[i].usado && cual(t[i].s, t[i].n, "tambien/ademas/also") >= 0) suma = t[i].usado = true;
    const float pr = num("prob/p", 10);
    const int max = (int)numClave("max", 0);
    int dir = 0;
    if (Trozo* z = clave("dir/hacia")) {
      int i = 0;
      while (i < z->nv) {
        int j = i;
        while (j < z->nv && z->v[j] != ',') j++;
        static const u8 HACIA[] = {0x83, 0x38, 0x44, 0x11, 0};
        const int d = cual(z->v + i, j - i, "abajo,arriba,lados/lado,vertical,todas/todo");
        if (d >= 0) dir |= HACIA[d];
        i = j + 1;
      }
    }
    const u32 P = (u32)entre(pr * 655.35f, 0.0f, 65535.0f);
    const u16 prob = (u16)(pr > 0 ? mayor(P, (u32)1) : 0);
    // Comodines: acido+solido=..., virus+todo=...
    static const char COMODIN[] = "solido,polvo,liquido,gas,todo/cualquiera";
    if (natural) {
      const int ea = m.buscaElem(p[0], l[0]), eb = m.buscaElem(p[1], l[1]);
      if (ea < 0 || eb < 0 || m.reac[ea][eb].prob) return false;
      m.ponReaccion(ea, eb, futuro(p[2], l[2]), futuro(p[3], l[3]), prob, max, dir, false);
      return true;
    }
    int com = m.buscaElem(p[1], l[1]) < 0 ? cual(p[1], l[1], COMODIN) : -1;
    if (com < 0 && cual(p[0], l[0], COMODIN) >= 0 && m.buscaElem(p[0], l[0]) < 0) {  // el comodín, siempre segundo
      const char* z = p[0];
      p[0] = p[1], p[1] = z, z = p[2], p[2] = p[3], p[3] = z;
      int y = l[0];
      l[0] = l[1], l[1] = y, y = l[2], l[2] = l[3], l[3] = y;
      com = cual(p[1], l[1], COMODIN);
    }
    const int ea = elem(p[0], l[0]);
    if (ea < 0) return false;
    if (com >= 0) {
      const u8 cc = futuro(p[2], l[2]), cd = cual(p[3], l[3], COMODIN) >= 0 ? NADIE : futuro(p[3], l[3]);  // NADIE = se queda como está
      // El mismo comodín otra vez es un retoque: lo que puso antes se olvida.
      int k = 0;
      while (k < m.nComodin && !(m.comodin[k].a == ea && m.comodin[k].tipo == com && m.comodin[k].suma == suma &&
                                 (!suma || (m.comodin[k].c == cc && m.comodin[k].d == cd))))
        k++;
      if (k < m.nComodin && !suma) m.olvidaComodin(m.comodin[k]);
      else if (k == m.nComodin && k < MAX_COMODIN) m.nComodin++;
      Comodin& c = m.comodin[menor(k, MAX_COMODIN - 1)];
      c = {(u8)ea, (u8)com, cc, cd, (u8)max, (u8)dir, prob, suma};
      for (int k2 = 1; k2 < MAX_ELEM; k2++)
        if (m.elem[k2].usado) m.aplicaComodines(k2);
      m.refrescaMascaras();
      return true;
    }
    const int eb = elem(p[1], l[1]);
    if (eb < 0) return false;
    if (!m.ponReaccion(ea, eb, futuro(p[2], l[2]), futuro(p[3], l[3]), prob, max, dir, suma))
      aviso("demasiadas reacciones con tambien", q->s, q->n);
    m.refrescaMascaras();
    return true;
  }

  // ---------------------------------------------------------------- CRIATURA
  // Cuerpo a partir de un nombre o de un dibujo "..#|###|..#".
  bool ponForma(Especie& e, const char* s, int n) {
    bool hallada = false;
    for (const Naturaleza& f : FORMAS)
      if (es(s, n, f.nombre)) {
        s = f.leyes;
        n = largo(s);
        hallada = true;
        break;
      }
    const bool bola = hallada && s == FORMAS[1].leyes;  // la segunda de la lista
    int W = 0, H = 1, c = 0, llenos = 0;
    for (int i = 0; i < n; i++) {
      const char x = s[i];
      if (x == '|' || x == '/') {
        H++;
        c = 0;
        continue;
      }
      if (!hallada && !(x == '.' || x == ' ' || x == '#' || x == '+' || x == '*' || x == '@' || x == 'o' || x == 'x' || x == '-' || x == '_')) return false;
      c++;
      W = mayor(W, c);
      if (x != '.' && x != ' ' && x != '_') llenos++;
    }
    if (!llenos || W > 60 || H > 60) return false;
    e.bola = bola;
    e.nPts = 0;
    int x = 0, y = 0, k = 0;
    e.base = -127;
    int rad = 0;
    for (int i = 0; i < n; i++) {
      const char z = s[i];
      if (z == '|' || z == '/') {
        y++;
        x = 0;
        continue;
      }
      if (z != '.' && z != ' ' && z != '_') {
        // Si no caben todos los puntos se reparten los que haya.
        if (e.nPts < MAX_PUNTOS && k * MAX_PUNTOS / mayor(llenos, MAX_PUNTOS) >= e.nPts) {
          i8* p = e.pts[e.nPts++];
          p[0] = (i8)(2 * x - (W - 1));
          p[1] = (i8)(2 * y - (H - 1));
          p[2] = (i8)(z == '+' || z == 'o' ? 1 : z == '*' ? 2 : z == '@' ? 3 : 0);
          e.base = mayor(e.base, p[1]);
          rad = mayor(rad, mayor(p[0] < 0 ? -p[0] : p[0], p[1] < 0 ? -p[1] : p[1]));
        }
        k++;
      }
      x++;
    }
    e.medio = (u8)menor(rad + 1, 255);
    if (llenos > MAX_PUNTOS) aviso("cuerpo de mas de 26 puntos: lo simplifico");
    return true;
  }

  int listaElem(const Trozo& q) {
    int mas = 0, i = 0;
    while (i < q.nv) {
      int j = i;
      while (j < q.nv && q.v[j] != ',' && q.v[j] != '+') j++;
      if (cual(q.v + i, j - i, "todo") >= 0) mas |= 0xFFFF;
      else if (cual(q.v + i, j - i, "nada/no") < 0) {
        const int k = elem(q.v + i, j - i);
        if (k >= 0) mas |= 1 << k;
      }
      i = j + 1;
    }
    return mas;
  }
  u8 olfato(const Trozo& q) {
    if (cual(q.v, q.nv, "luz") >= 0) return H_LUZ;
    if (cual(q.v, q.nv, "calor") >= 0) return H_CALOR;
    return futuro(q);
  }

  // Aplica modo, forma y claves a una especie. Devuelve cuántos ejemplares pide.
  int defineEsp(int k, int desde) {
    Especie& e = m.esp[k];
    const float esc = menor(m.w, m.h) * 0.01f / TPS;
    int cuantos = -1;
    bool forma = false;
    for (int i = desde; i < nt; i++) {
      Trozo& q = t[i];
      if (q.usado) continue;
      q.usado = true;
      static const char MODOS[] = "libre/flota,vuela/volador/volar,nada/nadador/nadar,anda/camina/andar/terrestre";
      if (!q.v) {
        const int md = cual(q.s, q.n, MODOS);
        u8 c[2][3];
        if (md >= 0) e.modo = (ModoCriatura)md;
        else if (cuantos < 0 && q.n && (esCifra(*q.s) || *q.s == '(')) cuantos = (int)entre(valor(q.s, q.n, 0), 0.0f, 2000.0f);
        else if (!forma && ponForma(e, q.s, q.n)) forma = true;
        else if (int nc = leeColores(q.s, q.n, c, 2)) copia(e.col[0], c[0], 3), copia(e.col[1], c[nc - 1], 3);
        else aviso("no entiendo", q.s, q.n);
        continue;
      }
      switch (cual(q.s, q.n,
                   "c/color/colores,vel/velocidad,inercia,caos,ve/vista,junta/alinea,gira,peso,modo,en/medio,come,deja/rastro,muere,"
                   "busca,evita/huye,caza,cria,hambre,vida,tam/tamano/escala,luz/brilla,forma/cuerpo,grupo,n/cuantos,social")) {
        case 0: {
          u8 c[2][3];
          const int nc = leeColores(q.v, q.nv, c, 2);
          if (nc) copia(e.col[0], c[0], 3), copia(e.col[1], c[nc - 1], 3);
          else aviso("color no valido", q.v, q.nv);
          break;
        }
        case 1: e.vel = entre(valor(q.v, q.nv, 12), 0.0f, 120.0f) * esc; break;
        case 2: e.frena = 0.7f + 0.298f * entre(valor(q.v, q.nv, 80), 0.0f, 100.0f) * 0.01f; break;
        case 3: e.caos = entre(valor(q.v, q.nv, 5), 0.0f, 100.0f) * 0.006f; break;
        case 4: e.ve = mayor(4.0f, R(entre(valor(q.v, q.nv, 14), 1.0f, 60.0f))); break;
        case 5: e.junta = entre(valor(q.v, q.nv, 0), 0.0f, 100.0f) * 0.0025f; break;
        case 6: e.gira = entre(valor(q.v, q.nv, 0), -100.0f, 100.0f) * 0.002f; break;
        case 7: e.peso = entre(valor(q.v, q.nv, 0), -100.0f, 100.0f) * 0.0012f * menor(m.w, m.h) / 240.0f; break;
        case 8: {
          const int md = cual(q.v, q.nv, MODOS);
          if (md >= 0) e.modo = (ModoCriatura)md;
          else aviso("modo no valido", q.v, q.nv);
          break;
        }
        case 9: e.en = (u16)listaElem(q); break;
        case 10: e.come = futuro(q); break;
        case 11: e.deja = futuro(q); break;
        case 12: e.muere = futuro(q); break;
        case 13: e.busca = olfato(q); break;
        case 14: e.evita = olfato(q); break;
        case 15: {
          int a = 0;
          e.caza = 0;
          while (a < q.nv) {
            int b = a;
            while (b < q.nv && q.v[b] != ',') b++;
            const int o = m.aseguraEsp(q.v + a, b - a);
            if (o >= 0 && o != k) {
              e.caza |= (u8)(1 << o);
              if (!e.atrae[o]) e.atrae[o] = 70;
              if (!m.esp[o].atrae[k]) m.esp[o].atrae[k] = -80;  // la presa huye
            }
            a = b + 1;
          }
          break;
        }
        case 16: e.cria = (u8)entre(valor(q.v, q.nv, 0), 0.0f, 250.0f); break;
        case 17: e.hambre = (u8)entre(valor(q.v, q.nv, 0) * 4, 0.0f, 250.0f); break;
        case 18: {
          const float s = valor(q.v, q.nv, 0);
          e.vidaP = s > 0 ? 1.0f / (s * TPS) : 0;
          break;
        }
        case 19: e.tam = entre(valor(q.v, q.nv, 1), 0.2f, 8.0f); break;
        case 20: e.luz = (u8)entre(valor(q.v, q.nv, 0), 0.0f, 10.0f); break;
        case 21:
          if (ponForma(e, q.v, q.nv)) forma = true;
          else aviso("forma desconocida (usa un dibujo \"..#|###\")", q.v, q.nv);
          break;
        case 22: e.atrae[k] = (i8)entre(valor(q.v, q.nv, 0), -100.0f, 100.0f); break;
        case 23: cuantos = (int)entre(valor(q.v, q.nv, 0), 0.0f, 2000.0f); break;
        case 24: break;
        default: aviso("no conozco la clave", q.s, q.n);
      }
    }
    if (e.modo == NADA && !(e.en & ~1u)) {
      const int a = elem("agua", 4);
      if (a > 0) e.en |= (u16)(1 << a);
    }
    e.escala = e.tam * entre(menor(m.w, m.h) / 240.0f, 0.7f, 4.0f);
    e.radio = e.medio * 0.5f * e.escala;
    return cuantos;
  }

  // ---------------------------------------------------------------- PINTA y DIBUJA
  void pinta() {
    static const char FORMAS_[] =
        "todo/fondo/pantalla,rect/rectangulo/caja/bloque,circulo/disco/bola,elipse/ovalo,anillo/aro,linea/raya,poligono/triangulo,"
        "terreno/suelo/colinas/montanas/montana/dunas,techo/cueva,manchas/mancha/rocas/islas,puntos/lluvia,texto/letras,formula,"
        "brotes/brote/cesped/matas,arbol/arboles";
    Trozo *a = suelto(), *b = mira();
    if (!a) return aviso("falta el elemento");
    if (a->texto) return aviso("primero el elemento, luego la forma");
    auto cifra = [](const Trozo* q) { return !q->texto && q->n && (esCifra(*q->s) || *q->s == '-' || *q->s == '('); };
    if (b && !b->texto && !cifra(b) && cual(b->s, b->n, FORMAS_) < 0 && cual(a->s, a->n, FORMAS_) >= 0 && m.buscaElem(a->s, a->n) < 0) {
      Trozo z = *a;  // PINTA circulo agua -> PINTA agua circulo
      *a = *b;
      *b = z;
      a->usado = true;
      b->usado = false;
    }
    b = mira();
    int id, f = cual(a->s, a->n, FORMAS_);
    if (f >= 7 && f != 12 && m.buscaElem(a->s, a->n) < 0 && (!b || cifra(b) || (f == 11 && b->texto))) {
      // PINTA arbol 20 40: la forma sola ya dice de qué está hecha
      static const char* const DE[] = {"tierra", "roca", "piedra", "agua", "oro", "", "hierba", "madera"};
      const char* q = a->s[0] == 'd' ? "arena" : a->s[0] == 'm' && a->s[1] == 'o' ? "piedra" : DE[f - 7];  // dunas, montañas
      id = elem(q, largo(q));
      if (id < 0) return;
      if (f == 11) b = suelto();
    } else {
      id = elem(a->s, a->n);
      if (id < 0) return;
      if (m.elem[id].provisional && id) aviso("elemento sin definir; usa ELEMENTO", a->s, a->n);
      b = suelto();
      f = b ? cual(b->s, b->n, FORMAS_) : 0;
      if (b && b->texto) f = 11;  // PINTA oro "HOLA" 50 50 30
      if (f < 0) {
        if (!cifra(b)) return aviso("no conozco la forma", b->s, b->n);
        f = 1;
        b->usado = false;
      }
    }
    Obra& o = m.pideObra();
    o.que = (u8)id;
    o.f.n = 0;
    float* p = o.p;
    o.x0 = 0;
    o.x1 = (i16)(m.w - 1);
    o.y0 = 0;
    o.y1 = (i16)(m.h - 1);
    auto caja = [&](float xa, float ya, float xb, float yb) {
      o.x0 = (i16)entre((int)suelo(menor(xa, xb)), 0, m.w - 1);
      o.x1 = (i16)entre((int)suelo(mayor(xa, xb)), 0, m.w - 1);
      o.y0 = (i16)entre((int)suelo(menor(ya, yb)), 0, m.h - 1);
      o.y1 = (i16)entre((int)suelo(mayor(ya, yb)), 0, m.h - 1);
    };
    auto zona = [&]() {  // x0 y0 x1 y1 opcionales
      bool hay;
      const float xa = num("x0", 0, &hay), ya = num("y0", 0), xb = num("x1", 100), yb = num("y1", 100);
      if (hay) caja(X(xa), Y(ya), X(xb) - 0.01f, Y(yb) - 0.01f);
    };
    switch (f) {
      case 0: o.forma = F_RECT; break;
      case 1: {
        o.forma = F_RECT;
        const float xa = num("x0/x", 0), ya = num("y0/y", 0), xb = num("x1", 100), yb = num("y1", 100);
        caja(X(xa), Y(ya), X(xb) - 0.01f, Y(yb) - 0.01f);
        break;
      }
      case 2: {
        o.forma = F_ELIPSE;
        p[0] = X(num("x", 50));
        p[1] = Y(num("y", 50));
        p[2] = p[3] = mayor(R(num("r/radio", 10)), 0.5f);
        caja(p[0] - p[2], p[1] - p[3], p[0] + p[2], p[1] + p[3]);
        break;
      }
      case 3: {
        o.forma = F_ELIPSE;
        p[0] = X(num("x", 50));
        p[1] = Y(num("y", 50));
        p[2] = mayor(R(num("rx", 20)), 0.5f);
        p[3] = mayor(R(num("ry", 10)), 0.5f);
        caja(p[0] - p[2], p[1] - p[3], p[0] + p[2], p[1] + p[3]);
        break;
      }
      case 4: {
        o.forma = F_ANILLO;
        p[0] = X(num("x", 50));
        p[1] = Y(num("y", 50));
        p[2] = R(num("r/radio", 30));
        p[3] = mayor(R(num("grosor/ancho", 3)), 1.0f) * 0.5f;
        const float q = p[2] + p[3];
        caja(p[0] - q, p[1] - q, p[0] + q, p[1] + q);
        break;
      }
      case 5: {
        o.forma = F_LINEA;
        p[0] = X(num("x0", 0));
        p[1] = Y(num("y0", 50));
        p[2] = X(num("x1", 100));
        p[3] = Y(num("y1", 50));
        p[4] = mayor(R(num("grosor/ancho", 1)), 1.0f) * 0.5f;
        caja(menor(p[0], p[2]) - p[4], menor(p[1], p[3]) - p[4], mayor(p[0], p[2]) + p[4], mayor(p[1], p[3]) + p[4]);
        break;
      }
      case 6: {
        o.forma = F_POLIGONO;
        o.n = 0;
        float xa = 1e6f, ya = 1e6f, xb = -1e6f, yb = -1e6f;
        while (o.n < 15 && mira()) {
          const float x = X(num(nullptr, 0)), y = Y(num(nullptr, 0));
          p[o.n * 2] = x;
          p[o.n * 2 + 1] = y;
          o.n++;
          xa = menor(xa, x), xb = mayor(xb, x), ya = menor(ya, y), yb = mayor(yb, y);
        }
        if (o.n < 3) return aviso("el poligono necesita 3 puntos o mas");
        caja(xa, ya, xb, yb);
        break;
      }
      case 7:
      case 8: {
        o.forma = f == 7 ? F_TERRENO : F_TECHO;
        const float y = Y(num("y", f == 7 ? 70 : 20)), alt = m.h * 0.01f * num("altura/alto/h", 15), rug = entre(num("rugosidad/rug", 40), 0.0f, 100.0f) * 0.01f;
        const u32 sem = (u32)entero(num("semilla", (float)m.azar.hasta(9999)));
        const float onda = 1.6f / menor(m.w, m.h);
        float a = 0, b2 = 0, lo = 9, hi = -9;
        for (int paso = 0; paso < 2; paso++)  // primero mide, luego coloca: la altura pedida se cumple
          for (int x = 0; x < m.w; x++) {
            float v = ruido(x * onda, 0.5f, sem) + ruido(x * onda * 2.3f, 9.5f, sem) * (0.15f + 0.5f * rug) + ruido(x * onda * 6.1f, 4.5f, sem) * 0.42f * rug +
                      ruido(x * onda * 17, 2.5f, sem) * 0.2f * rug * rug;
            if (!paso) lo = menor(lo, v), hi = mayor(hi, v);
            else m.alturas[x] = (i16)(y + ((v - a) * b2 - 0.5f) * alt);
            if (!paso && x == m.w - 1) a = lo, b2 = 1.0f / mayor(hi - lo, 0.01f);
          }
        const float ya = y - absf(alt) * 0.5f, yb = y + absf(alt) * 0.5f;
        if (f == 7) o.y0 = (i16)entre((int)ya - 1, 0, m.h - 1);
        else o.y1 = (i16)entre((int)yb + 1, 0, m.h - 1);
        break;
      }
      case 9: {
        o.forma = F_MANCHAS;
        p[0] = entre(num("n/cuantas", 8), 1.0f, 200.0f);
        p[1] = mayor(R(num("r/radio", 5)), 1.0f);
        zona();
        p[2] = (float)m.azar.hasta(1 << 20);
        break;
      }
      case 10: {
        o.forma = F_PUNTOS;
        p[0] = entre(num("n/cuantos", 60), 0.0f, 50000.0f);
        zona();
        break;
      }
      case 11: {
        o.forma = F_TEXTO;
        Trozo* q = b->texto ? b : suelto();
        if (!q) return aviso("falta el texto entre comillas");
        char z[96];
        const int n = m.interpola(q->s, q->n, z, sizeof z);
        o.cols = columnas(z, n, (u8*)o.txt, MAX_LINEA);
        if (!o.cols) return;
        const float x = X(num("x", 50)), y = Y(num("y", 50)), alto = R(num("alto/tam/h", 20));
        float esc = mayor(alto / 7.0f, 1.0f);
        if (esc * o.cols > m.w * 0.97f) esc = mayor(m.w * 0.97f / o.cols, 1.0f);  // que quepa
        if (esc < 1.7f) esc = 1;
        p[0] = suelo(x - o.cols * esc * 0.5f + 0.5f);
        p[1] = suelo(y - 3.5f * esc + 0.5f);
        p[2] = esc;
        caja(p[0], p[1], p[0] + o.cols * esc, p[1] + 8 * esc);
        break;
      }
      case 12: {
        o.forma = F_FORMULA;
        Trozo* q = suelto();
        if (!q) return aviso("falta la formula");
        if (!formula(q->s, q->n, o.f)) return;
        zona();
        break;
      }
      case 13: {  // brotes: tallos que nacen de cualquier suelo, contra la gravedad
        o.forma = F_BROTES;
        p[0] = mayor(R(num("alto/altura/h", 5)), 1.0f);
        const float xa = numClave("x0", 0), xb = numClave("x1", 100);
        caja(X(xa), Y(numClave("y0", 0)), X(xb) - 0.01f, Y(numClave("y1", 100)) - 0.01f);
        break;
      }
      case 14: {  // arbol x alto [y=] [hojas=] [tipo=redondo|pino|palmera]
        o.forma = F_ARBOL;
        const int x = entre((int)X(num("x", 50)), 0, m.w - 1);
        const float alto = mayor(R(num("alto/altura/h", 35)), 6.0f);
        Trozo* q = clave("y");
        int y = q ? (int)Y(valor(q->v, q->nv, 80)) : -1;
        if (y < 0) {  // el suelo que llega hasta el fondo; si no lo hay, lo primero firme desde arriba
          for (y = m.h; y > 0 && m.suelo_(x, y - 1, id);) y--;
          if (y >= m.h)
            for (y = 0; y < m.h - 1 && !m.suelo_(x, y, id);) y++;
        }
        y = entre(y, 0, m.h - 1);
        p[0] = x + 0.5f;
        p[1] = y + 1.5f;
        p[2] = alto;
        p[3] = (float)m.azar.hasta(1 << 20);
        p[4] = ((m.gAng[m.bloque(x, y)] + 128) & 255) * (6.2831853f / 256);  // hacia arriba
        q = clave("hojas/copa");
        o.n = NADIE;
        if (!q || cual(q->v, q->nv, "no/nada") < 0) o.n = (u8)mayor(q ? elem(q->v, q->nv) : elem("hojas", 5), 0);
        q = clave("tipo/clase");
        o.cols = q ? mayor(cual(q->v, q->nv, "redondo/roble,pino/abeto/cipres,palmera/palma"), 0) : 0;
        const float q2 = alto * 1.15f;
        caja(p[0] - q2, p[1] - q2, p[0] + q2, p[1] + q2);
        break;
      }
    }
    remata(o, id);
  }

  void remata(Obra& o, int id) {
    o.densidad = (u8)entre(numClave("densidad/dens", o.forma == F_BROTES ? 45 : 100), 0.0f, 100.0f);
    // Lo fluido rellena huecos; lo sólido tapa.
    const Tipo q = m.elem[id].tipo;
    o.sobre = (i8)(id && (q == LIQUIDO || q == GAS) ? -2 : -1);
    if (Trozo* z = clave("sobre/en")) {
      if (cual(z->v, z->nv, "todo") >= 0) o.sobre = -1;
      else {
        const int k = elem(z->v, z->nv);
        o.sobre = (i8)mayor(k, 0);
      }
    }
    if (o.forma == F_ARBOL && o.sobre == -1) o.sobre = 0;  // las ramas no muerden el paisaje
    if (o.sobre == -2 && o.forma != F_BROTES && !(o.x0 == 0 && o.x1 == m.w - 1)) {
      // ...pero una bolsa de lava pedida en plena roca es que la quiere excavar. (Lo que
      // va de lado a lado es un nivel, un mar: ese solo llena los huecos.)
      m.medida[0] = m.medida[1] = 0;
      m.midiendo = true;
      const int salto = mayor(1, (o.y1 - o.y0) / 24);
      for (int y = o.y0; y <= o.y1; y += salto) m.tejeFila(o, y);
      m.midiendo = false;
      if (m.medida[0] * 7 < m.medida[1]) o.sobre = -1;
    }
    o.y = o.y1;
    m.empiezaObra(o);
  }

  // DIBUJA x y ancho m=madera t=tela "..t..|mmmmm"
  void dibuja() {
    Trozo* d = nullptr;
    for (int i = 1; i < nt; i++)
      if (t[i].texto && !t[i].v) d = &t[i];
    if (!d) return aviso("falta el dibujo entre comillas");
    d->usado = true;
    Obra& o = m.pideObra();
    o.f.n = 0;
    const float x = X(num("x", 50)), y = Y(num("y", 50)), an = R(num("ancho", 40));
    int W = 0, H = 1, c = 0;
    for (int i = 0; i < d->n; i++) {
      if (d->s[i] == '|') {
        H++;
        c = 0;
      } else W = mayor(W, ++c);
    }
    if (!W || W * H > MAX_LINEA) return aviso("dibujo vacio o demasiado grande");
    u8 ley[128];
    pon(ley, NADIE, sizeof ley);
    int ultimo = 0;
    for (int i = 1; i < nt; i++)
      if (t[i].v && !t[i].usado && t[i].n == 1) {
        t[i].usado = true;
        const int k = elem(t[i].v, t[i].nv);
        if (k >= 0) {
          ley[(u8)t[i].s[0] & 127] = (u8)k;
          if (t[i].s[0] >= 'a' && t[i].s[0] <= 'z') ley[((u8)t[i].s[0] - 32) & 127] = (u8)k;
          ultimo = k;
        }
      }
    pon(o.txt, NADIE, W * H);
    int fx = 0, fy = 0;
    bool falta = false;
    for (int i = 0; i < d->n; i++) {
      const char z = d->s[i];
      if (z == '|') {
        fy++;
        fx = 0;
        continue;
      }
      const u8 k = ley[(u8)z & 127];
      if (z != '.' && z != ' ' && z != '_') {
        o.txt[fy * W + fx] = (char)k;
        falta |= k == NADIE;
      }
      fx++;
    }
    if (falta) aviso("hay letras del dibujo sin materia (m=madera)");
    o.forma = F_DIBUJO;
    o.cols = W;
    o.filas = H;
    o.p[2] = mayor(an / W, 1.0f);
    o.p[0] = suelo(x - W * o.p[2] * 0.5f + 0.5f);
    o.p[1] = suelo(y - H * o.p[2] * 0.5f + 0.5f);
    o.x0 = (i16)entre((int)o.p[0], 0, m.w - 1);
    o.x1 = (i16)entre((int)(o.p[0] + W * o.p[2]), 0, m.w - 1);
    o.y0 = (i16)entre((int)o.p[1], 0, m.h - 1);
    o.y1 = (i16)entre((int)(o.p[1] + H * o.p[2]), 0, m.h - 1);
    o.que = (u8)ultimo;
    remata(o, ultimo);
  }

  void emisor() {
    Trozo* q = suelto();
    if (!q) return aviso("falta que emite");
    int libre = -1;
    for (int k = MAX_EMISOR - 1; k >= 0; k--)
      if (!m.emisor[k].vivo) libre = k;
    if (libre < 0) return aviso("ya hay 12 emisores; QUITA emisores");
    Emisor& e = m.emisor[libre];
    const int sp = m.buscaElem(q->s, q->n) < 0 ? m.buscaEsp(q->s, q->n) : -1;
    e.criatura = sp >= 0;
    const int id = sp >= 0 ? sp : elem(q->s, q->n);
    if (id < 0) return;
    e.que = (u8)id;
    Trozo* z = clave("x");
    if (!z) z = suelto();
    if (!z) e.x.fija(50);
    else if (!formula(z->v ? z->v : z->s, z->v ? z->nv : z->n, e.x)) return;
    z = clave("y");
    if (!z) z = suelto();
    if (!z) e.y.fija(0);
    else if (!formula(z->v ? z->v : z->s, z->v ? z->nv : z->n, e.y)) return;
    constexpr float V = 0.075f;  // %/s -> px por paso (en 240 px)
    e.ritmo = entre(numClave("ritmo/r/n", e.criatura ? 1 : 60), 0.0f, 4000.0f);
    e.vx = entre(numClave("vx", 0), -400.0f, 400.0f) * V;
    e.vy = entre(numClave("vy", 0), -400.0f, 400.0f) * V;
    e.abre = entre(numClave("abre", 0), 0.0f, 400.0f) * V;
    e.ancho = entre(numClave("ancho", 0), 0.0f, 200.0f);
    e.resta = numClave("dura/s", 0);
    e.acum = 0;
    e.vivo = true;
  }

  void figura() {
    Trozo *a = suelto(), *q = suelto();
    if (!a || !q) return aviso("escribe FIGURA criatura \"formula\"");
    const int k = m.aseguraEsp(a->s, a->n);
    if (k < 0) return;
    Especie& e = m.esp[k];
    if (!q->texto && cual(q->s, q->n, "no/nada/libre") >= 0) {
      e.figura = 0;
      return;
    }
    const bool txt = !q->texto && cual(q->s, q->n, "texto") >= 0;
    if (txt || (!q->texto && cual(q->s, q->n, "formula") >= 0)) q = suelto();
    if (!q) return aviso("falta la figura");
    if (!txt) {
      if (formula(q->s, q->n, e.f)) e.figura = 1;
      return;
    }
    char z[64];
    u8 col[MAX_LINEA];
    const int nc = columnas(z, m.interpola(q->s, q->n, z, sizeof z), col, MAX_LINEA);
    if (!nc) return;
    const float x = X(num("x", 50)), y = Y(num("y", 45));
    float esc = R(num("alto/tam", 30)) / 7;
    if (esc * nc > m.w * 0.94f) esc = m.w * 0.94f / nc;
    int llenos = 0, cuantas = 0;
    for (int c = 0; c < nc; c++)
      for (int f = 0; f < 8; f++) llenos += col[c] >> f & 1;
    for (int i = 0; i < m.nPart; i++) cuantas += m.part[i].esp == k;
    cuantas = entre(cuantas, 20, MAX_META);
    float paso = mayor(raiz(llenos * esc * esc / cuantas), 1.0f);
    const float ox = x - nc * esc * 0.5f, oy = y - 3.5f * esc;
    for (int intento = 0; intento < 12; intento++, paso *= 1.08f) {
      m.nMetas = 0;
      bool cabe = true;
      for (float py = paso * 0.5f; py < 8 * esc && cabe; py += paso)
        for (float px = paso * 0.5f; px < nc * esc; px += paso)
          if (muestra(col, nc, px / esc, py / esc) > 0.5f) {
            if (m.nMetas >= MAX_META) {
              cabe = false;
              break;
            }
            m.metas[m.nMetas][0] = (u16)entre(ox + px, 1.0f, m.w - 2.0f);
            m.metas[m.nMetas][1] = (u16)entre(oy + py, 1.0f, m.h - 2.0f);
            m.nMetas++;
          }
      if (cabe) break;
    }
    if (m.nMetas) e.figura = 2;
  }

  void regla(int tipo, const char* s, int n) {  // s: la orden entera, ya normalizada
    // Todo lo que va detrás de HAZ es el cuerpo. Si falta HAZ, el cuerpo empieza tras la condición.
    int c0 = nOrden, c1 = -1, b0 = -1;
    bool com = false;
    for (int i = c0; i + 5 <= n && b0 < 0; i++) {
      if (s[i] == '"') com = !com;
      if (!com && s[i] == ' ' && s[i + 1] == 'h' && s[i + 2] == 'a' && s[i + 3] == 'z' && s[i + 4] == ' ') c1 = i, b0 = i + 5;
    }
    if (b0 < 0 && nt > 2 && !t[1].v) c1 = (int)(t[1].s - s) + t[1].n, b0 = c1 + 1;
    while (c0 < c1 && s[c0] == ' ') c0++;
    if (b0 < 0 || b0 >= n || c0 >= c1) return aviso("escribe CADA 2 HAZ orden; orden");
    if (s[c0] == '"' && c1 - c0 > 2 && s[c1 - 1] == '"') c0++, c1--;  // condición entre comillas
    for (int i = 1; i < nt; i++) t[i].usado = true;                      // sus claves son del cuerpo
    const char* cu = s + b0;
    const int nb_ = n - b0;

    const bool toque = tipo == 2 && cual(s + c0, c1 - c0, "toque/tocan/toca/tocar") >= 0;
    Expresion e;
    if (toque) e.fija(1);
    else if (!formula(s + c0, c1 - c0, e)) return;

    if (tipo == 3) {  // SI condicion HAZ ...
      if (e.evalua(m.entorno()) != 0) m.ejecuta(cu, nb_);
      return;
    }
    if (tipo == 4) {  // REPITE n HAZ ... (i = vuelta)
      const int v = (int)entre(e.evalua(m.entorno()), 0.0f, 64.0f);
      const float antes = m.vueltaRep;
      const bool tj = m.tejiendo;
      m.tejiendo = false;
      for (int i = 0; i < v; i++) {
        m.vueltaRep = (float)i;
        m.ejecuta(cu, nb_);
      }
      m.vueltaRep = antes;
      m.tejiendo = tj;
      return;
    }
    int k = -1;
    for (int i = MAX_REGLA - 1; i >= 0; i--)
      if (m.regla[i].tipo == R_LIBRE) k = i;
    if (k < 0 || m.usadoReglas + nb_ > Motor::TAM_REGLAS) return aviso("demasiados reflejos; QUITA reglas");
    Regla& r = m.regla[k];
    r.tipo = tipo == 0 ? R_CADA : tipo == 1 ? R_TRAS : toque ? R_TOQUE : R_CUANDO;
    r.cond = e;
    r.antes = false;
    r.gesto = m.deGesto;
    r.ini = (u16)m.usadoReglas;
    r.largo = (u16)nb_;
    copia(m.textoReglas + m.usadoReglas, cu, nb_);
    m.usadoReglas += nb_;
    const float v = e.evalua(m.entorno());
    r.cuando = r.tipo == R_CADA || r.tipo == R_TRAS ? m.t + mayor(v, 0.05f) : r.tipo == R_CUANDO ? m.t - 0.5f : m.t - 1;
  }

  void dedo() {
    Trozo* q = suelto();
    if (!q) return;
    const int k = m.buscaElem(q->s, q->n) > 0 ? -1 : cual(q->s, q->n, "mueve/remueve,empuja/aparta/sopla,atrae/iman,borra/vacio,explota/bomba,nace/crea,nada/no");
    static const ModoDedo MODO[] = {D_MUEVE, D_EMPUJA, D_ATRAE, D_BORRA, D_EXPLOTA, D_NACE, D_NADA};
    if (k == 5) {
      q = suelto();
      const int sp = q ? m.aseguraEsp(q->s, q->n) : -1;
      if (sp < 0) return aviso("DEDO nace criatura");
      m.dedoQue = (u8)sp;
    } else if (k < 0) {
      const int sp = m.buscaElem(q->s, q->n) < 0 ? m.buscaEsp(q->s, q->n) : -1;
      const int id = sp >= 0 ? sp : elem(q->s, q->n);
      if (id < 0) return;
      m.dedoQue = (u8)id;
      m.dedoModo = sp >= 0 ? D_NACE : D_VIERTE;
    }
    if (k >= 0) m.dedoModo = MODO[k];
    m.dedoR = entre(num("r/radio", m.dedoModo == D_VIERTE ? 4 : 7), 0.5f, 40.0f);
  }

  // PIEZAS 10 largo=4,6,8 c=#c91a09,#0055bf
  void piezas() {
    u8 l[MAX_PIEZA] = {4, 6, 8}, c[8][3] = {{201, 26, 9}, {0, 85, 191}, {242, 205, 55}, {35, 120, 65}, {254, 138, 24}};
    int nl = 3, nc = 5;
    if (Trozo* q = clave("largo/largos")) {
      nl = 0;
      for (int i = 0; i < q->nv && nl < MAX_PIEZA; i++) {
        int v = 0;
        const int a = i;
        while (i < q->nv && esCifra(q->v[i]) && v < 1000) v = v * 10 + q->v[i++] - '0';
        if (i == a || v < 2 || v > LARGO_MAX) return aviso("largo de 2 a 10 pivotes, separados por comas", q->v, q->nv);
        l[nl++] = (u8)v;
      }
      if (!nl) return aviso("faltan los largos");
    }
    if (Trozo* q = clave("c/color/colores")) {
      nc = leeColores(q->v, q->nv, c, 8);
      if (!nc) return aviso("color no valido", q->v, q->nv);
    }
    const float n = num("n", 10);
    if (n > MAX_PIEZA) aviso("caben 12 piezas");
    m.ponPiezas(entero(n), l, nl, c, nc);
  }
  void aprende() {
    Trozo* q = suelto();
    if (!q || cual(q->s, q->n, "puente") < 0) return aviso("de momento solo sabe intentar un puente: APRENDE puente");
    if (!m.nPieza) return aviso("antes pon las PIEZAS");
    if (!m.aprende()) aviso("no veo dos orillas a la misma altura, una a cada lado, con un hueco en medio");
  }

  // HABITANTE [nuevo] [nombre="Lumi"]. Sin nada, el de siempre, que se acuerda.
  // HABITANTE invitado: el mismo, pero sin tocar lo que hay. HABITANTE ve 30 40, dice "...", mira...: dirigido.
  void habitante() {
    char b[40];
    Trozo *q = suelto(), *z = q;
    if (z) {
      const int k = cual(z->s, z->n, "nuevo/otro,invitado/visita,ve/va/vuela,mira,dice/di/habla,siente,coge/agarra,suelta/deja,sigue,posa/sienta/sientate,baila,"
                                     "duerme,escondete/esconde/escondite,vete,ven/vuelve,muda/cuerpo,llama,talla/crece,despierta");
      if (k < 0) return aviso("HABITANTE no sabe hacer eso", z->s, z->n);
      if (k == 1) {
        m.habita(true);
        return;
      }
      if (k > 1) {
        if (!m.hab.vivo) m.habita(true);
        return dirige(k);
      }
    }
    if (z) m.hab.r.version = 0;
    q = clave("nombre");
    m.habita();
    if (q) {
      copiaTexto(b, q->v, menor(q->nv + 1, (int)sizeof b));
      int n = 0;
      for (const char* s = b; *s && n < (int)sizeof m.hab.r.nombre - 1; s++)
        if (esLetra(*s) && *s != '_') m.hab.r.nombre[n++] = *s;
      if (!n) return aviso("nombre de una a siete letras sin acentos");
      m.hab.r.nombre[n] = 0;
      if (m.hab.r.nombre[0] >= 'a') m.hab.r.nombre[0] = (char)(m.hab.r.nombre[0] - 32);
    }
  }
  void dirige(int k) {
    Habitante& a = m.hab;
    switch (k) {
      case 2: case 9: {
        const float x = X(num("x", 50)), y = Y(num("y", 40));
        return m.guion(k == 2 ? V_GUION : V_POSA, entre(x, 6.0f, m.w - 6.0f), entre(y, 6.0f, m.h - 6.0f), 0);
      }
      case 3: {
        const float x = X(num("x", 50)), y = Y(num("y", 50));
        if (a.proyecto != V_COGE) m.guion(V_GUION, a.tx, a.ty, 0);
        a.mx = x, a.my = y;
        return;
      }
      case 4: {
        const int l = texto(a.voz, sizeof a.voz);
        a.voz[l] = 0;
        a.vozT = l ? 1.8f + l * 0.07f : 0;
        if (a.fuera) m.regresa(), a.vozT += 1;
        return;
      }
      case 5: {
        Trozo* q = suelto();
        const int e = q ? cual(q->s, q->n, "alegria/alegre/contento,tristeza/triste,rabia/enfado,miedo/susto,ternura/amor/carino,sorpresa/asombro,sueno/cansancio,calma/tranquilo") : -1;
        if (e < 0) return aviso("siente alegria, tristeza, rabia, miedo, ternura, sorpresa, sueno o calma");
        return m.sienta(e);
      }
      case 6: {
        Trozo* q = suelto();
        const int id = q ? m.buscaElem(q->s, q->n) : -1;
        if (id <= 0) return aviso("que coge?", q ? q->s : nullptr, q ? q->n : 0);
        return m.guion(V_COGE, 0, 0, id);
      }
      case 7: return m.guion(V_COGE + 100, 0, 0, 0);
      case 8: {
        Trozo* q = suelto();
        const int id = q ? m.buscaEsp(q->s, q->n) : -1;
        if (id < 0) return aviso("a quien sigue?", q ? q->s : nullptr, q ? q->n : 0);
        return m.guion(V_SIGUE, 0, 0, id);
      }
      case 10: return m.guion(V_BAILA, 0, 0, 0);
      case 14: a.vuelve = menor(a.vuelve, 0.5f); return;
      case 17: a.zoomMeta = entre(num(nullptr, 1), 0.3f, 6.0f), a.guion = 14; return;
      case 18: a.despierta = true; return;
      default: {
        static const u8 QUE[] = {P_DUERME, P_ESCONDE, P_VETE, 0, P_MUDA, P_LLAMA};
        if (!a.fuera) a.saluda = 0, m.empieza(QUE[k - 11]);
      }
    }
  }
  // IDEA castillo marmol alto — una sugerencia: hará lo que quiera
  void idea() {
    if (!m.hab.vivo) return aviso("aqui no vive nadie a quien darle ideas");
    Trozo* q;
    bool algo = false;
    while ((q = suelto())) {
      const int k = cual(q->s, q->n,
                         "alto/grande,ancho,luz/ventanas,torre/casa,piramide,montana/cono,castillo/puerta,arco/puente,cupula/iglu,"
                         "terraza,tejado,almenas,boveda,aguja,faro,piedra,ladrillo,madera,marmol,metal,musgo,suya,oro/dorado,"
                         "construye/levanta,planta/arbol/jardin,llueve/lluvia/agua,vida/animales,derriba/rompe/destruye,juega/fiesta,duerme,llama/saluda,"
                         "mira,arregla/repara,mundo/empieza,recoge,cambia/haz,inventa/ley,dibuja/pinta/escribe,vete/largo,escondete/escondite,muda/cuerpo,"
                         "pueblo,escena/minimundo,arte/cuadro,alquimia/experimento,sueno");
      if (k >= 0) m.sugiere(k, 1), algo = true;
      else if (cual(q->s, q->n, "ven/vuelve") >= 0) m.hab.vuelve = menor(m.hab.vuelve, 2.0f), algo = true;
      else if (m.buscaMundo(q->s, q->n) >= 0) m.hab.antojo = (i16)m.buscaMundo(q->s, q->n), m.hab.ganas[P_MUNDO] = 0.9f, algo = true;
      else if (m.buscaGesto(q->s, q->n) >= 0) m.hab.antojoGesto = (i16)m.buscaGesto(q->s, q->n), m.hab.ganas[P_GESTO] = 0.9f, algo = true;
      else aviso("no conozco esa idea", q->s, q->n);
    }
    if (!algo && !fallo) aviso("que idea?");
  }

  // TRAZA oro,cristal rosa 50 50 40 n=900 grosor=1.4 sim=6 doble por=radio sobre=agua
  void traza() {
    Trozo* q = suelto();
    if (!q) return aviso("escribe TRAZA materia figura x y r");
    u8 mat[N_TINTA];
    int n = 0, fig = -1;
    for (; q && fig < 0; q = fig < 0 ? suelto() : q) {
      if (n && (fig = cual(q->s, q->n, FIGURAS)) >= 0) break;
      if (n && m.buscaElem(q->s, q->n) <= 0 && enBiblioteca(q->s, q->n) < 0) return aviso("no conozco esa figura", q->s, q->n);
      const int k = elem(q->s, q->n);
      if (k < 0) return;
      if (n < N_TINTA) mat[n++] = (u8)k;
    }
    if (fig < 0) return aviso("que figura?");
    if (!m.tejiendo && m.pluma.viva) {  // un reflejo no le quita la pluma a nadie
      for (int i = 1; i < nt; i++) t[i].usado = true;
      return;
    }
    const float x = X(num("x", 50)), y = Y(num("y", 50)), r = mayor(R(num("r/radio", 45)), 3.0f);
    m.trazaYa(fig, x, y, r);
    Pluma& p = m.pluma;
    for (int k = 0; k < n; k++) p.mat[k] = mat[k];
    p.nMat = (u8)n;
    p.n = (int)entre(numClave("n/puntos", (float)p.n), 2.0f, 20000.0f);
    p.ritmo = (u8)entre(numClave("ritmo/prisa", (float)p.ritmo), 1.0f, 200.0f);
    p.g = entre(numClave("g/grosor", p.g), 0.2f, 20.0f);
    p.sim = (u8)entre(numClave("sim/simetria/petalos", 1), 1.0f, 16.0f);
    if ((q = clave("por/color"))) {
      const int k = cual(q->v, q->nv, "paso/tiempo,radio,angulo,ruido,trazo,turno,alto,azar");
      if (k < 0) aviso("por: paso, radio, angulo, ruido, trazo, turno, alto o azar");
      else p.por = (u8)k;
    }
    if ((q = clave("sobre/en"))) p.sobre = (i8)elem(q->v, q->nv);
    if ((q = clave("semilla"))) {
      p.az.semilla(revuelve((u32)entero(valor(q->v, q->nv, 1)) + 77u));
      for (float& z : p.a) z = p.az.real();
    }
    if ((q = clave("variante"))) p.a[2] = entre(valor(q->v, q->nv, 50) * 0.01f, 0.0f, 0.999f);
    if ((q = suelto())) {
      if (cual(q->s, q->n, "doble/espejo") < 0) return aviso("no entiendo", q->s, q->n);
      p.doble = true;
    }
    p.pedida = m.deCola || (m.tejiendo && m.inventor.vivo && m.inventor.pedido);
    if (!fallo) p.viva = true;
  }

  // AUTOMATA musgo B3/S23 en=vacio deja=ceniza lado=2 cada=4 dura=20   ·   AUTOMATA cristal 110
  void automata() {
    Automata& a = m.automata;
    Trozo* q = suelto();
    if (!q) return aviso("escribe AUTOMATA materia B3/S23");
    if (cual(q->s, q->n, "no/nada") >= 0) {
      a.vivo = false;
      return;
    }
    const int que = elem(q->s, q->n);
    if (que <= 0) return;
    q = suelto();
    if (!q || q->texto || !q->n) return aviso("falta la regla: B3/S23, o de 0 a 255");
    u16 v[2] = {0, 0};
    bool linea = esCifra(*q->s);
    for (int i = 0; i < q->n; i++) linea |= q->s[i] == '(';  // rnd(18,254) también es un número
    if (linea) v[0] = (u16)entre(valor(q->s, q->n, 90), 0.0f, 255.0f);
    else {
      int s = -1;
      for (int i = 0; i < q->n; i++) {
        const char c = q->s[i];
        if (c == 'b') s = 0;
        else if (c == 's') s = 1;
        else if (c >= '0' && c <= '8' && s >= 0) v[s] |= (u16)(1u << (c - '0'));
        else if (c != '/') return aviso("la regla va como B3/S23", q->s, q->n);
      }
      if (s < 0) return aviso("la regla va como B3/S23", q->s, q->n);
    }
    a.vivo = false;
    a.linea = linea;
    a.que = (u8)que, a.nacen = v[0], a.siguen = v[1];
    a.en = a.deja = 0;
    if ((q = clave("en/sobre"))) a.en = (u8)mayor(elem(q->v, q->nv), 0);
    if ((q = clave("deja"))) a.deja = (u8)mayor(elem(q->v, q->nv), 0);
    const int minimo = mayor((m.w + MAX_CELDAS - 1) / MAX_CELDAS, (int)(menor(m.w, m.h) * 0.0042f + 0.5f));
    a.lado = (u8)entre((int)(numClave("lado/celda", 1) * menor(m.w, m.h) * 0.01f + 0.5f), minimo, 40);
    a.cada = (u8)entre(numClave("cada", linea ? 2 : 6), 1.0f, 200.0f);
    a.resta = entre(numClave("dura", 0), 0.0f, 3600.0f);
    a.y = 0, a.reloj = 0;
    if (a.que == a.en || a.que == a.deja) {
      if (!m.deGesto) aviso("en= y deja= tienen que ser otra materia");
      return;  // si se lo ha inventado el chip, esta vez no ha salido
    }
    if (!fallo) a.vivo = true;
  }

  // INVENTA [mundo|gesto|final] [cual] [semilla=n]
  void inventa() {
    Trozo* q = suelto();
    const int que = q ? cual(q->s, q->n, "mundo/escena,gesto/cambio,final/fin") : -1;
    if (que >= 0) q = suelto();
    const float s = numClave("semilla", 0);
    if (!m.inventa(que, q ? q->s : "", q ? q->n : 0, (u32)entero(absf(s)))) aviso("eso no se imaginarlo", q ? q->s : "", q ? q->n : 0);
  }

  void quita() {
    Trozo* q;
    bool algo = false;
    while ((q = suelto())) {
      algo = true;
      switch (cual(q->s, q->n, "reglas/reflejos/regla,emisores/emisor,criaturas/seres,fuerza/viento/fuerzas,textos/texto/narracion,todo/materia,figura/figuras,estrellas,piezas/pieza,habitante/alguien,automata/celulas,trazo/pluma")) {
        case 0:
          for (int i = 0; i < MAX_REGLA; i++)
            if (m.regla[i].gesto || !m.deGesto) m.quitaRegla(i);  // un gesto solo recoge lo suyo
          break;
        case 1:
          for (int i = 0; i < MAX_EMISOR; i++) m.emisor[i].vivo = false;
          break;
        case 2:
          for (int i = 0; i < m.nPart; i++)
            if (m.part[i].esp < MAX_ESP) m.part[i].esp = NADIE;
          break;
        case 3: m.quitaFuerza(); break;
        case 4:
          m.narraT = m.tituloT = m.preguntaT = 0;
          m.narra[0] = m.titulo[0] = m.pregunta[0] = 0;
          m.nOpcion = 0;
          break;
        case 5:
          for (int y = 0; y < m.h; y++) pon(m.g + m.idx(0, y), 0, m.w);
          m.nPart = 0;
          m.quitaPiezas();
          break;
        case 6:
          for (int i = 0; i < MAX_ESP; i++) m.esp[i].figura = 0;
          break;
        case 7: m.nEstrellas = 0; break;
        case 8: m.quitaPiezas(); break;
        case 9:
          m.recuerdos();
          if (m.enSuCasa()) m.dedoModo = D_MUEVE;
          m.hab.vivo = false, m.sinCompania = true;
          break;
        case 10: m.automata.vivo = false; break;
        case 11: m.pluma.viva = false; break;
        default: {
          const int id = m.buscaElem(q->s, q->n), sp = id < 0 ? m.buscaEsp(q->s, q->n) : -1;
          if (id > 0) m.borraElem(id);
          else if (sp >= 0) {
            for (int i = 0; i < m.nPart; i++)
              if (m.part[i].esp == sp) m.part[i].esp = NADIE;
            m.esp[sp].usada = false;
            for (int i = 0; i < MAX_ESP; i++) m.esp[i].atrae[sp] = 0, m.esp[i].caza &= (u8)~(1 << sp);
            for (int i = 0; i < MAX_EMISOR; i++)
              if (m.emisor[i].criatura && m.emisor[i].que == sp) m.emisor[i].vivo = false;
            if (m.dedoModo == D_NACE && m.dedoQue == sp) m.dedoModo = D_MUEVE;
          } else aviso("no existe", q->s, q->n);
        }
      }
    }
    if (!algo) aviso("que quito?");
  }

  void gravedad() {
    Trozo* q = suelto();
    if (!q) return;
    const int k = cual(q->s, q->n, "abajo/normal/si,arriba,izquierda,derecha,centro/planeta,fuera/afuera,cero/no/nada/ninguna");
    static const float ANG[] = {64, 192, 128, 0};
    m.modoG = G_UNIFORME;
    if (k >= 0 && k < 4) m.gDicho = ANG[k];
    else if (k == 4 || k == 5) m.modoG = k == 4 ? G_CENTRO : G_FUERA;
    else if (k == 6) m.modoG = G_CERO;
    else m.gDicho = valor(q->s, q->n, 90) * (256.0f / 360.0f);  // grados: 0 = derecha, 90 = abajo
    m.gcx = X(numClave("x", 50));
    m.gcy = Y(numClave("y", 50));
    m.gFuerza = entre(num("fuerza", 1), 0.0f, 3.0f);
    if (m.gFuerza <= 0.01f) m.modoG = G_CERO, m.gFuerza = 1;
    m.calculaGravedad();
  }

  void cielo() {
    u8 c[3][3];
    int n = 0;
    while (Trozo* q = suelto()) {
      if (n < 3) n += leeColores(q->s, q->n, c + n, 3 - n);
    }
    if (n) {
      for (int k = 0; k < 3; k++) {
        m.cieloMeta[0][k] = c[0][k];
        m.cieloMeta[2][k] = c[n - 1][k];
        m.cieloMeta[1][k] = n == 3 ? (float)c[1][k] : (c[0][k] + c[n - 1][k]) * 0.5f;
        for (int i = 0; i < 3; i++) m.hab.cielo[i][k] = (u8)m.cieloMeta[i][k];  // el de día, si aquí hay días
      }
    }
    if (Trozo* q = clave("estrellas")) {
      m.nEstrellas = (int)entre(valor(q->v, q->nv, 60), 0.0f, (float)MAX_ESTRELLAS);
      for (int i = 0; i < m.nEstrellas; i++) {
        m.estrella[i][0] = (u16)m.azar.hasta(m.w);
        m.estrella[i][1] = (u16)m.azar.hasta(m.h);
      }
      m.hab.estrellas = (u8)m.nEstrellas;
    }
  }

  void fuerza(bool formula_) {
    Trozo* a = suelto();
    if (!a || cual(a->s, a->n, "no/nada/cero") >= 0) return m.quitaFuerza();
    Trozo* b = suelto();
    Expresion ex, ey;
    if (!formula(a->s, a->n, ex)) return;
    if (!b) ey.fija(0);
    else if (!formula(b->s, b->n, ey)) return;
    if (!formula_) {  // VIENTO: valores fijos
      const float vx = ex.evalua(m.entorno()), vy = ey.evalua(m.entorno());
      if (absf(vx) + absf(vy) < 0.01f) return m.quitaFuerza();
      ex.fija(vx);
      ey.fija(vy);
    }
    m.fuerzaX = ex;
    m.fuerzaY = ey;
    m.hayFuerza = true;
  }

  int texto(char* d, int tam) {  // el texto entre comillas o, si no las hay, lo que quede
    for (int i = 1; i < nt; i++)
      if (t[i].texto && !t[i].v && !t[i].usado) {
        t[i].usado = true;
        return m.interpola(t[i].s, t[i].n, d, tam);
      }
    if (nt < 2) return 0;
    const char *a = t[1].s, *b = t[nt - 1].v ? t[nt - 1].v + t[nt - 1].nv : t[nt - 1].s + t[nt - 1].n;
    for (int i = 1; i < nt; i++) t[i].usado = true;
    return m.interpola(a, (int)(b - a), d, tam);
  }

  void criatura() {
    Trozo* q = suelto();
    if (!q || q->texto) return aviso("falta el nombre");
    const int k = m.aseguraEsp(q->s, q->n);
    if (k < 0) return aviso("ya hay 8 especies; QUITA alguna");
    const int n = defineEsp(k, 1);
    if (n > 0) m.siembra(k, n, -1, -1, 0);
  }

  // ---------------------------------------------------------------- reparto
  void orden(const char* s, int n) {
    if (!nt) return;
    static const char ORDENES[] =
        "cada,tras/despues,cuando,si,repite,"                                               // 0..4
        "universo/mundo/escena,cielo/fondo,luz/ambiente,temperatura/clima,borde/bordes,"     // 5..9
        "espejo/simetria,gravedad,elemento/materia/sustancia,reaccion/ley,criatura/especie/ser,"  // 10..14
        "atrae/fuerzas,nace/suelta,pinta/pintar/llena,dibuja/dibujar,emisor/fuente,"         // 15..19
        "fuerza/campo,viento,figura/formacion,explota/explosion,tiembla/terremoto,"          // 20..24
        "excita,destello/relampago/flash,di/narra/dice,titulo,pregunta,"                     // 25..29
        "calla/silencio,pausa/espera,dedo/tactil,quita/borra/elimina,haz,"                   // 30..34
        "piezas/pieza/bloques,aprende/construye,habitante/alguien,idea/sugiere,"              // 35..38
        "traza/trazo/pluma,automata/celulas,inventa/imagina";                                // 39..41
    orden_ = t[0].s;
    nOrden = t[0].n;
    const int c = t[0].v || t[0].texto ? -1 : cual(t[0].s, t[0].n, ORDENES);
    switch (c) {
      case 0: case 1: case 2: case 3: case 4: regla(c, s, n); break;
      case 5: {
        char b[40];
        // Con comillas vacías el universo empieza sin título ni aviso: es una entradilla.
        if (!texto(b, sizeof b) && !(nt > 1 && t[1].texto)) copiaTexto(b, "sin nombre", sizeof b);
        copiaTexto(m.pendiente, b, sizeof b);
        m.inventor.vivo = false;
        if (m.tejiendo && m.vivoUniverso) m.disolucion = 28;
        else m.nuevoUniverso();
        break;
      }
      case 6: cielo(); break;
      case 7: m.ambienteMeta = m.hab.claro = entre(num(nullptr, 100), 0.0f, 100.0f) * 0.01f; break;
      case 8:
        m.climaDicho = true;
        m.ponClima(entre(num(nullptr, 20), -270.0f, 3000.0f));
        break;
      case 9: {
        Trozo* q = suelto();
        const int k = q ? cual(q->s, q->n, "cerrado/si/pared,abierto/no,envuelve/toro/infinito") : -1;
        if (k >= 0) m.borde = (ModoBorde)k;
        else aviso("borde: cerrado, abierto o envuelve");
        break;
      }
      case 10: {
        Trozo* q = suelto();
        const int k = q ? cual(q->s, q->n, "no/nada,x/horizontal/si,y/vertical,xy/cuatro/doble/caleidoscopio") : -1;
        if (k >= 0) m.espejo = (u8)k;
        else aviso("espejo: no, x, y o xy");
        break;
      }
      case 11: gravedad(); break;
      case 12: {
        Trozo* q = suelto();
        if (!q || q->texto || !q->n || !esLetra(*q->s)) return aviso("falta el nombre");
        const int id = elem(q->s, q->n);
        if (id > 0) defineElem(id, 1), m.completaElem(id);
        else if (!id) aviso("ese nombre es el vacio");
        break;
      }
      case 13: reaccion(false); break;
      case 14: criatura(); break;
      case 15: {
        Trozo *a = suelto(), *b = suelto();
        if (!a || !b) return aviso("escribe ATRAE a b 50");
        const int ka = m.aseguraEsp(a->s, a->n), kb = m.aseguraEsp(b->s, b->n);
        if (ka < 0 || kb < 0) return aviso("ya hay 8 especies");
        m.esp[ka].atrae[kb] = (i8)entre(num(nullptr, 50), -100.0f, 100.0f);
        break;
      }
      case 16: {
        Trozo* q = suelto();
        const int k = q ? m.aseguraEsp(q->s, q->n) : -1;
        if (k < 0) return aviso("falta la criatura");
        const int cu = (int)entre(num("n", 1), 0.0f, 500.0f);
        bool hay;
        const float x = num("x", 50, &hay), y = num("y", 50), r = num("r", 4);
        m.siembra(k, cu, hay ? X(x) : -1, hay ? Y(y) : -1, R(r));
        break;
      }
      case 17: pinta(); break;
      case 18: dibuja(); break;
      case 19: emisor(); break;
      case 20: fuerza(true); break;
      case 21: fuerza(false); break;
      case 22: figura(); break;
      case 23: {
        const float x = X(num("x", 50)), y = Y(num("y", 50)), r = mayor(R(num("r/radio", 8)), 1.5f);
        Trozo* q = suelto();
        m.explota(x, y, r, q ? elem(q->s, q->n) : -1);
        break;
      }
      case 24:
        m.temblorFuerza = entre(num("fuerza", 4), 0.0f, 10.0f);
        m.temblor = entre(num("s", 1), 0.1f, 20.0f);
        break;
      case 25: {
        const float x = X(num("x", 50)), y = Y(num("y", 50)), r = R(num("r/radio", 5));
        Trozo* q = suelto();
        m.excita(x, y, r, q ? elem(q->s, q->n) : -1);
        break;
      }
      case 26: {
        Trozo* q = suelto();
        u8 k[3] = {255, 255, 255};
        if (q) leeColor(q->s, q->n, k);
        for (int i = 0; i < 3; i++) m.destello[i] = k[i] * (1.6f / 255);
        break;
      }
      case 27: {
        const int l = texto(m.narra, sizeof m.narra);
        m.narra[l] = 0;
        m.narraN = 0;
        m.narraT = l ? 3.0f + l * 0.085f : 0;
        if (mira()) m.narraT = entre(num(nullptr, m.narraT), 1.0f, 60.0f);
        if (l) m.emite(E_NARRA, m.narra);
        break;
      }
      case 28: {
        const int l = texto(m.titulo, sizeof m.titulo);
        m.titulo[l] = 0;
        m.tituloE = 0;
        m.tituloT = entre(mira() ? num(nullptr, 3.5f) : 3.5f, 1.0f, 60.0f);
        break;
      }
      case 29: {
        int k = 0;
        for (int i = 1; i < nt; i++)
          if (t[i].texto && !t[i].v) {
            t[i].usado = true;
            if (!k) m.interpola(t[i].s, t[i].n, m.pregunta, sizeof m.pregunta);
            else if (k <= 3) m.interpola(t[i].s, t[i].n, m.opcion[k - 1], sizeof m.opcion[0]);
            k++;
          }
        m.nOpcion = entre(k - 1, 0, 3);
        if (m.nOpcion < 1) {
          m.pregunta[0] = 0;
          return aviso("escribe PREGUNTA \"...\" \"si\" \"no\"");
        }
        m.preguntaT = 30;
        break;
      }
      case 30:
        m.narraT = m.tituloT = 0;
        m.narra[0] = m.titulo[0] = 0;
        break;
      case 31: {
        const float s_ = entre(num(nullptr, 1), 0.0f, 30.0f);
        if (m.tejiendo) m.pausa = s_;
        break;
      }
      case 32: dedo(); break;
      case 33: quita(); break;
      case 34: break;
      case 35: piezas(); break;
      case 36: aprende(); break;
      case 37: habitante(); break;
      case 38: idea(); break;
      case 39: traza(); break;
      case 40: automata(); break;
      case 41: inventa(); break;
      default:
        nOrden = 0;
        return aviso("no conozco la orden", t[0].s, t[0].n);
    }
    if (fallo) return;  // con una queja basta
    for (int i = 1; i < nt; i++)
      if (t[i].v && !t[i].usado) return aviso("no conozco la clave", t[i].s, t[i].n);
  }
};

// ---------------------------------------------------------------- materias
int Motor::buscaElem(const char* s, int n) const {
  if (cual(s, n, "vacio/aire/nada") >= 0) return 0;
  for (int k = 1; k < MAX_ELEM; k++)
    if (elem[k].usado && es(s, menor(n, 13), elem[k].nombre)) return k;
  return -1;
}
int Motor::buscaEsp(const char* s, int n) const {
  for (int k = 0; k < MAX_ESP; k++)
    if (esp[k].usada && es(s, menor(n, 13), esp[k].nombre)) return k;
  return -1;
}

// Devuelve el elemento con ese nombre; si no existe, lo crea (de la biblioteca o provisional).
int Motor::asegura(const char* s, int n) {
  int id = buscaElem(s, n);
  if (id >= 0) return id;
  for (int k = MAX_ELEM - 1; k > 0; k--)
    if (!elem[k].usado) id = k;
  if (id < 0) return -1;
  Elem& e = elem[id];
  pon(&e, 0, sizeof e);
  n = menor(n, 13);
  copia(e.nombre, s, n);
  e.usado = true;
  e.provisional = true;
  e.calorEn = e.frioEn = NADIE;
  Interprete::ponTipo(e, SOLIDO);
  u32 hash = 2166136261u;
  for (int i = 0; i < n; i++) hash = (hash ^ (u8)s[i]) * 16777619u;
  hash = revuelve(hash);
  e.nCol = 2;
  for (int c = 0; c < 3; c++) e.col[0][c] = (u8)(60 + (hash >> (8 * c) & 127)), e.col[1][c] = (u8)(e.col[0][c] + 60);
  const int b = enBiblioteca(s, n);
  if (b >= 0) {
    // Lo que otras leyes esperaban de esta materia ya puede apuntar aquí.
    const u8 viejo = (u8)(TARDIO | b);
    auto cambia = [&](u8& q) {
      if (q == viejo) q = (u8)id;
    };
    for (int k = 1; k < MAX_ELEM; k++) cambia(elem[k].muere), cambia(elem[k].calorEn), cambia(elem[k].frioEn);
    for (int k = 0; k < MAX_ELEM; k++)
      for (int q = 0; q < MAX_ELEM; q++) cambia(reac[k][q].a), cambia(reac[k][q].b);
    for (Reac& o : otras) cambia(o.a), cambia(o.b);
    for (int k = 0; k < MAX_ESP; k++) {
      Especie& z = esp[k];
      cambia(z.come), cambia(z.deja), cambia(z.muere), cambia(z.busca), cambia(z.evita);
    }
    for (int k = 0; k < nComodin; k++) cambia(comodin[k].c), cambia(comodin[k].d);
    Interprete z(*this, MATERIAS[b].leyes, largo(MATERIAS[b].leyes));
    z.defineElem(id, 0);
    completaElem(id);
  }
  refrescaMascaras();
  return id;
}

// Reacciones que le tocan por naturaleza y por los comodines que haya dictado la IA.
void Motor::completaElem(int id) {
  aplicaComodines(id);
  for (const char* r : NATURALES) {
    int a = 0, b;
    while (r[a] != '+') a++;
    b = a + 1;
    while (r[b] != '=') b++;
    if (!es(r, a, elem[id].nombre) && !es(r + a + 1, b - a - 1, elem[id].nombre)) continue;
    if (buscaElem(r, a) < 0 || buscaElem(r + a + 1, b - a - 1) < 0) continue;
    Interprete z(*this, r, largo(r));
    z.reaccion(true);
  }
  refrescaMascaras();
}

void Motor::aplicaComodines(int id) {
  for (int k = 0; k < nComodin; k++) {
    const Comodin& c = comodin[k];
    if (c.a == id || !elem[c.a].usado || (c.tipo < 4 && elem[id].tipo != c.tipo) || (!c.suma && reac[c.a][id].prob)) continue;
    ponReaccion(c.a, id, c.c, c.d == NADIE ? id : c.d, c.prob, c.max, c.dir, c.suma);
  }
}

// Quita las reacciones que puso un comodín, y solo esas.
void Motor::olvidaComodin(const Comodin& c) {
  for (int id = 1; id < MAX_ELEM; id++) {
    if (c.a == id || !elem[id].usado || (c.tipo < 4 && elem[id].tipo != c.tipo)) continue;
    const int d = c.d == NADIE ? id : c.d;
    Reac &r = reac[c.a][id], &q = reac[id][c.a];
    if (r.a == c.c && r.b == d) borraReaccion(r);
    if (q.a == d && q.b == c.c) borraReaccion(q);
  }
}

// Una materia pendiente acaba de hacer falta. Devuelve su id, o 0 si ya no cabe.
int Motor::resuelve(int cod) {
  const char* s = MATERIAS[entre(cod & 0x7F, 0, N_MATERIAS - 1)].nombre;
  const int id = asegura(s, largo(s));
  return id > 0 ? id : 0;
}

// La ley de una pareja. Sustituye a la que tuviera o, con `suma`, se añade como otro
// desenlace posible. Devuelve falso si ya no caben más.
bool Motor::ponReaccion(int a, int b, int c, int d, int prob, int max, int dir, bool suma) {
  if (!a) {  // el vacío no actúa: actúa el otro
    if (!b) return true;
    int q = a;
    a = b, b = q, q = c, c = d, d = q;
    dir = (dir << 4 | dir >> 4) & 255;
  }
  const Reac ida = {(u16)prob, (u8)c, (u8)d, (u8)entre(max, 0, 8), (u8)dir}, vuelta = {(u16)prob, (u8)d, (u8)c, 0, 0};
  if (!suma) borraReaccion(reac[a][b]);
  bool cabe = sumaReaccion(reac[a][b], ida);
  if (a == b || !b) return cabe;
  if (!suma) borraReaccion(reac[b][a]);
  if (!max && !dir) cabe &= sumaReaccion(reac[b][a], vuelta);  // si no, solo cuenta desde el primero
  return cabe;
}

bool Motor::sumaReaccion(Reac& r, const Reac& n) {
  auto igual = [&](const Reac& o) { return o.a == n.a && o.b == n.b && o.dir == n.dir; };
  auto libre = [&] {
    int k = 0;
    while (k < MAX_OTRAS && otras[k].prob) k++;
    return k;
  };
  if (r.max < 16 && (!r.prob || igual(r))) {
    r = n;
    return true;
  }
  if (r.max < 16) {  // la segunda de la pareja: las dos pasan a la lista
    if (!n.prob) return true;
    const int k = libre();
    if (k == MAX_OTRAS) return false;
    otras[k] = r;
    r.max = (u8)((k + 1) << 4);
  }
  int k = r.max >> 4;
  while (!igual(otras[k - 1]) && otras[k - 1].max > 15) k = otras[k - 1].max >> 4;
  Reac& o = otras[k - 1];
  bool cabe = true;
  if (igual(o)) {
    o.prob = (u16)mayor((int)n.prob, 1);
    o.max = (u8)((o.max & 0xF0) | n.max);
  } else if (n.prob) {
    const int z = libre();
    cabe = z < MAX_OTRAS;
    if (cabe) {
      otras[z] = n;
      o.max |= (u8)((z + 1) << 4);
    }
  }
  u32 suma = 0;
  for (int q = r.max >> 4; q; q = otras[q - 1].max >> 4) suma += otras[q - 1].prob;
  r.prob = (u16)menor(suma, (u32)65535);
  return cabe;
}

void Motor::borraReaccion(Reac& r) {
  for (int k = r.max >> 4; k;) {
    Reac& o = otras[k - 1];
    k = o.max >> 4;
    pon(&o, 0, sizeof o);
  }
  pon(&r, 0, sizeof r);
}

void Motor::borraElem(int id) {
  for (int y = 0; y < h; y++) {
    u8* f = g + idx(0, y);
    for (int x = 0; x < w; x++)
      if (f[x] >> 4 == id) f[x] = 0;
  }
  for (int i = 0; i < nPart; i++)
    if (part[i].esp == BALA && part[i].cel >> 4 == id) part[i].esp = NADIE;
  elem[id].usado = false;
  auto limpia = [&](u8& q, u8 v) {
    if (q == id) q = v;
  };
  for (int k = 1; k < MAX_ELEM; k++) limpia(elem[k].muere, 0), limpia(elem[k].calorEn, NADIE), limpia(elem[k].frioEn, NADIE);
  for (int a = 0; a < MAX_ELEM; a++)
    for (int b = 0; b < MAX_ELEM; b++) {
      Reac& r = reac[a][b];
      if (a == id || b == id) borraReaccion(r);
      else limpia(r.a, 0), limpia(r.b, 0);
    }
  for (Reac& o : otras) limpia(o.a, 0), limpia(o.b, 0);
  for (int k = 0; k < MAX_ESP; k++) {
    Especie& e = esp[k];
    e.en &= (u16) ~(1u << id);
    limpia(e.come, NADIE), limpia(e.deja, NADIE), limpia(e.muere, NADIE), limpia(e.busca, NADIE), limpia(e.evita, NADIE);
  }
  for (int k = 0; k < nComodin;) {
    if (comodin[k].a == id) comodin[k] = comodin[--nComodin];
    else limpia(comodin[k].c, 0), limpia(comodin[k].d, 0), k++;
  }
  for (int k = 0; k < MAX_EMISOR; k++)
    if (!emisor[k].criatura && emisor[k].que == id) emisor[k].vivo = false;
  if (obraViva && obra.que == id) obraViva = false;
  for (int k = 0; k < pluma.nMat; k++)
    if (pluma.mat[k] == id) pluma.viva = false;
  if (automata.que == id || (id && (automata.en == id || automata.deja == id))) automata.vivo = false;
  if (dedoModo == D_VIERTE && dedoQue == id) dedoModo = D_MUEVE;
  sig.pct[id] = 0;
  refrescaMascaras();
}

// La materia deja libre su hueco, pero el mundo no la olvida: si algo vuelve a darla, regresa con
// las leyes que le tocan por naturaleza. Falso si es de este universo y otras leyes la nombran.
bool Motor::olvidaElem(int id) {
  const int n = enBiblioteca(elem[id].nombre, largo(elem[id].nombre));
  const u8 cod = (u8)(n < 0 ? 0 : TARDIO | n);
  for (int k = 0; k < nComodin; k++)
    if (comodin[k].a == id) return false;
  bool nombrada = false;
  auto mira = [&](u8& q, bool cambia) {
    if (q != id) return;
    nombrada = true;
    if (cambia) q = cod;
  };
  for (int v = n < 0 ? 0 : 1; v < 2; v++) {
    for (int k = 1; k < MAX_ELEM; k++)
      if (k != id && elem[k].usado) mira(elem[k].muere, v), mira(elem[k].calorEn, v), mira(elem[k].frioEn, v);
    for (int a = 0; a < MAX_ELEM; a++)
      for (int b = 0; b < MAX_ELEM; b++)
        if (a != id && b != id && reac[a][b].prob) mira(reac[a][b].a, v), mira(reac[a][b].b, v);
    for (Especie& e : esp)
      if (e.usada) mira(e.come, false), mira(e.deja, v), mira(e.muere, v), mira(e.busca, false), mira(e.evita, false);
    if (nombrada && n < 0) return false;
  }
  borraElem(id);
  return true;
}

void Motor::refrescaMascaras() {
  mascDensos = mascLiquidos = mascBlandos = mascSueltos = 0;
  mascGases = 1;
  for (int id = 1; id < MAX_ELEM; id++) {
    Elem& e = elem[id];
    if (!e.usado) continue;
    if (e.tipo == GAS) mascGases |= (u16)(1 << id);
    else mascDensos |= (u16)(1 << id);
    if (e.tipo == LIQUIDO) mascLiquidos |= (u16)(1 << id);
    if (e.blando) mascBlandos |= (u16)(1 << id);
    if (e.tipo == LIQUIDO || e.tipo == POLVO) mascSueltos |= (u16)(1 << id);
    e.quimica = 0;
    for (int k = 0; k < MAX_ELEM; k++) e.quimica |= (u16)(reac[id][k].prob ? 1 << k : 0);
    e.cambia = e.calorEn != NADIE || e.frioEn != NADIE;
    e.interno = e.luz || e.conTemp || e.cambia || e.vidaP || e.pulso;
    e.activo = e.tipo != SOLIDO || e.interno || e.quimica;
    e.calma = !(e.quimica >> id & 1);
    e.raro = (e.vidaP || e.pulso ? RARO_VIVE : 0) | (e.quimica ? RARO_REACCIONA : 0) | (e.cambia ? RARO_CAMBIA : 0) |
             (e.tipo == SOLIDO ? RARO_SOLIDO : 0) | (e.espesa ? RARO_ESPESO : 0) | (e.luz || e.conTemp ? RARO_BRILLA : 0);
  }
}

// ---------------------------------------------------------------- criaturas
int Motor::aseguraEsp(const char* s, int n) {
  int k = buscaEsp(s, n);
  if (k >= 0) return k;
  for (int i = MAX_ESP - 1; i >= 0; i--)
    if (!esp[i].usada) k = i;
  if (k < 0 || n < 1) return -1;
  Especie& e = esp[k];
  pon(&e, 0, sizeof e);
  n = menor(n, 13);
  copia(e.nombre, s, n);
  e.usada = e.social = true;
  e.come = e.deja = e.muere = e.busca = e.evita = NADIE;
  e.tam = 1;
  const char* leyes = "vuela punto c=#ffffff,#9fd8ff vel=12 inercia=85 caos=8 ve=14";
  for (const Naturaleza& q : SERES)
    if (es(s, n, q.nombre)) leyes = q.leyes;
  Interprete base(*this, "vel=12 inercia=85 caos=5 ve=14", 30);
  base.ponForma(e, "punto", 5);
  base.defineEsp(k, 0);
  Interprete z(*this, leyes, largo(leyes));
  z.defineEsp(k, 0);
  return k;
}

// Coloca n criaturas donde puedan vivir. x < 0: en cualquier parte.
int Motor::siembra(int k, int n, float x, float y, float r) {
  Especie& e = esp[k];
  int hechas = 0;
  for (int q = 0; q < n; q++) {
    float px = 0, py = 0;
    for (int v = 0; v < 40; v++) {
      if (x < 0) {
        px = azar.rango(2, w - 2.0f);
        py = azar.rango(2, h - 2.0f);
      } else {
        const float a = azar.rango(0, 6.2832f), d = raiz(azar.real()) * r;
        px = entre(x + coseno(a) * d, 1.0f, w - 1.01f);
        py = entre(y + seno(a) * d, 1.0f, h - 1.01f);
      }
      const int id = g[idx((int)px, (int)py)] >> 4;
      if (!(e.modo == LIBRE || (e.modo == NADA ? (e.en >> id & 1) && id : pasa(e, (int)px, (int)py)))) continue;
      if (e.modo != ANDA || modoG == G_CERO) break;
      // A pie de suelo, no cayendo del cielo; y suelo de verdad, no una rama.
      int hondo = 0;
      for (int k = 0; k < 400 && hondo < 6; k++) {
        const float q2 = gAng[bloque((int)px, (int)py)] * (1.0f / 256.0f), nx = px + senoVueltas(q2 + 0.25f) * (hondo + 1), ny = py + senoVueltas(q2) * (hondo + 1);
        if (!pasa(e, (int)nx, (int)ny)) hondo += dentro((int)nx, (int)ny) ? 1 : 6;
        else if (hondo) break;
        else px = nx, py = ny;
      }
      // ...ni la punta de un tronco: a un lado o al otro tiene que seguir habiendo suelo.
      const float q3 = gAng[bloque((int)px, (int)py)] * (1.0f / 256.0f), gx = senoVueltas(q3 + 0.25f), gy = senoVueltas(q3);
      auto firme = [&](float lado) { return !pasa(e, (int)(px + gx * 6 - gy * lado), (int)(py + gy * 6 + gx * lado)); };
      if (hondo >= 6 && (firme(10) || firme(-10))) break;
    }
    const float a = azar.rango(0, 6.2832f), v = e.vel * 0.6f;
    const bool anda_ = e.modo == ANDA;
    if (nuevaPart(px, py, anda_ ? ((azar.sig() & 1) ? v : -v) : coseno(a) * v, anda_ ? 0 : seno(a) * v, (u8)k, 0) < 0) break;
    hechas++;
  }
  sig.pct[MAX_ELEM + k] += (float)hechas;
  return hechas;
}

// ---------------------------------------------------------------- vida del universo
void Motor::borraTodo(bool conAlguien) {
  for (int y = -1; y <= h; y++) {
    u8* f = g + idx(-4, y);
    pon(f, BORDE, S);
    if (y >= 0 && y < h) pon(f + 4, 0, w);
  }
  pon(elem, 0, sizeof elem);
  pon(reac, 0, sizeof reac);
  pon(otras, 0, sizeof otras);
  for (int k = 0; k < MAX_ESP; k++) esp[k].usada = false, esp[k].figura = 0;
  for (int k = 0; k < MAX_EMISOR; k++) emisor[k].vivo = false;
  for (int k = 0; k < MAX_REGLA; k++) regla[k].tipo = R_LIBRE;
  usadoReglas = nComodin = nPart = nMetas = nOpcion = nEstrellas = 0;
  elem[0].usado = true;
  copiaTexto(elem[0].nombre, "vacio", sizeof elem[0].nombre);
  elem[0].tipo = GAS;
  elem[0].dens = (u8)AIRE_DENS;
  modoG = G_UNIFORME;
  gDicho = 64;
  gFuerza = 1;
  gcx = w * 0.5f;
  gcy = h * 0.5f;
  borde = CERRADO;
  espejo = 0;
  ambienteMeta = 1;
  climaDicho = false;
  ponClima(20);
  static const u8 NOCHE[3][3] = {{8, 9, 20}, {12, 15, 32}, {20, 24, 46}};
  for (int k = 0; k < 3; k++)
    for (int c = 0; c < 3; c++) cieloMeta[k][c] = NOCHE[k][c];
  quitaFuerza();
  quitaPiezas();
  if (!conAlguien) recuerdos(), hab.vivo = hab.invitado = sinCompania = false;
  quietoT = corazonT = 0;
  pluma.viva = automata.vivo = inventor.vivo = false;
  temblor = 0;
  sacudeX = 0;
  for (int c = 0; c < 3; c++) destello[c] = 0;
  dedoModo = conAlguien ? D_NADA : D_MUEVE;
  dedoR = 7;
  t = 0;
  vueltaRep = 0;
  obraViva = false;
  narraT = tituloT = preguntaT = 0;
  narra[0] = titulo[0] = pregunta[0] = 0;
  pon(&sig, 0, sizeof sig);
  sig.pct[0] = 100;
  pon(censo, 0, sizeof censo);
  censoFila = 0;
  cambios = 0;
  cambioSuave = 0;
  calculaGravedad();
  refrescaMascaras();
}

void Motor::nuevoUniverso() {
  const bool inventa_ = inventor.vivo;
  borraTodo();
  inventor.vivo = inventa_;
  copiaTexto(universo, pendiente, sizeof universo);
  pendiente[0] = 0;
  vivoUniverso = true;
  copiaTexto(titulo, universo, sizeof titulo);
  tituloE = 0;
  tituloT = 3.2f;
  if (universo[0]) emite(E_UNIVERSO, universo);
}

void Motor::ponClima(float grados) {
  tAmb = grados;
  if (t < 3)  // recién nacido, el mundo entero ya está a esa temperatura
    for (int b = 0; b < nb; b++) T[b] = grados;
}

void Motor::quitaFuerza() {
  hayFuerza = false;
  ceros(fx, nf);
  ceros(fy, nf);
}

// ---------------------------------------------------------------- fórmulas
Entorno Motor::entorno() const {
  Entorno e;
  for (int k = 0; k < N_VARIABLES; k++) e.v[k] = 0;
  e.v[V_T] = t;
  e.v[V_TX] = toqueX;
  e.v[V_TY] = toqueY;
  e.v[V_HORA] = (float)hh;
  e.v[V_MINUTO] = (float)mm;
  e.v[V_SEGUNDO] = (float)ss;
  e.v[V_CAMBIO] = sig.cambio;
  e.v[V_VIVOS] = (float)sig.vivos;
  e.v[V_CALOR] = sig.calor;
  e.v[V_I] = vueltaRep;
  e.v[V_SALA] = sala;
  e.poblacion = sig.pct;
  e.azar = const_cast<Azar*>(&azar);
  return e;
}
bool Motor::cumple(const char* f) {
  Expresion e;
  return e.compila(f, largo(f), Interprete::nombres, this) && e.evalua(entorno()) != 0;
}
void Motor::entornoEn(Entorno& e, float px, float py) const {
  const float k = 2.0f / menor(w, h), x = (px - w * 0.5f) * k, y = (py - h * 0.5f) * k;
  e.v[V_X] = x;
  e.v[V_Y] = y;
  e.v[V_R] = raiz(x * x + y * y);
  e.v[V_A] = arcotan2(y, x);
}

// Sustituye {formula} y {reloj} dentro de un texto. Devuelve el largo.
int Motor::interpola(const char* s, int n, char* d, int tam) {
  int k = 0;
  auto echa = [&](char c) {
    if (k < tam - 1) d[k++] = c;
  };
  for (int i = 0; i < n; i++) {
    int j = i + 1;
    if (s[i] == '{')
      while (j < n && s[j] != '}') j++;
    if (s[i] != '{' || j >= n) {
      echa(s[i]);
      continue;
    }
    if (es(s + i + 1, j - i - 1, "reloj")) {
      echa((char)('0' + hh / 10)), echa((char)('0' + hh % 10)), echa(':');
      echa((char)('0' + mm / 10)), echa((char)('0' + mm % 10));
    } else {
      Expresion e;
      float v = e.compila(s + i + 1, j - i - 1, Interprete::nombres, this) ? e.evalua(entorno()) : 0;
      if (v < 0) echa('-'), v = -v;
      const bool decimal = v < 10 && absf(v - suelo(v + 0.5f)) > 0.05f;
      u32 u = (u32)menor(decimal ? v * 10 + 0.5f : v + 0.5f, 4.0e9f);
      char c[12];
      int q = 0;
      do c[q++] = (char)('0' + u % 10), u /= 10;
      while (u || (decimal && q < 2));
      while (q--) {
        echa(c[q]);
        if (decimal && q == 1) echa(',');
      }
    }
    i = j;
  }
  while (k && ((u8)d[k - 1] & 0xC0) == 0x80 && k >= tam - 1) k--;  // no cortar una letra por la mitad
  d[k] = 0;
  return k;
}

// ---------------------------------------------------------------- obras: PINTA
// Ranura donde preparar una PINTA. La que se está tejiendo no se toca.
Obra& Motor::pideObra() {
  if (tejiendo && !obraViva) return obra;
  while (obraViva && (obra.forma == F_TERRENO || obra.forma == F_TECHO)) avanzaObra();  // comparten el relieve
  return obraYa;
}

void Motor::empiezaObra(Obra& o) {
  if (&o == &obra) {
    obraViva = true;  // pasoCola la teje fila a fila
    return;
  }
  for (int y = o.y1; y >= o.y0; y--) tejeFila(o, y);
}

void Motor::avanzaObra() {
  if (obra.y < obra.y0) {
    obraViva = false;
    return;
  }
  const int puestos = tejeFila(obra, obra.y);
  if (puestos) {  // el telar brilla
    u16* a = ac + bloque(0, obra.y) * 3;
    const int xa = obra.x0 >> 3, xb = obra.x1 >> 3;
    for (int b = xa; b <= xb; b++)
      for (int c = 0; c < 3; c++) a[b * 3 + c] = (u16)menor(65535, a[b * 3 + c] + 700 + c * 160);
  }
  if (--obra.y < obra.y0) obraViva = false;
}

// Un árbol es siempre el mismo para la misma semilla, así que cada fila lo recorre
// entero y dibuja solo su rodaja: crece desde el suelo sin guardar una lista de ramas.
// p: x, y del pie, altura, semilla y ángulo hacia arriba.
template <class F, class G>
struct Ramaje {
  const float* p;
  F& tronco;
  G& copa;
  void rama(float x, float y, float ang, float len, float r, int nivel, u32 s) {
    const float x2 = x + coseno(ang) * len, y2 = y + seno(ang) * len;
    tronco(x, y, x2, y2, r, r * 0.68f);
    if (nivel <= 1) copa(x2, y2, p[2] * (nivel ? 0.17f : 0.13f), s);
    if (!nivel) return;
    for (int k = -1; k <= 1; k++) {  // una guía que sigue subiendo y una rama a cada lado
      const u32 q = revuelve(s * 31u + (u32)(k + 2) * 7919u);
      const float az = (float)(q & 255) * (1.0f / 255), bz = (float)(q >> 8 & 255) * (1.0f / 255);
      const float d = k ? k * (0.55f + 0.4f * az) : (az - 0.5f) * 0.45f, m = k ? 0.52f + 0.22f * bz : 0.66f + 0.12f * bz;
      rama(x2, y2, p[4] + entre(ang + d - p[4], -1.3f, 1.3f), len * m, r * (k ? 0.45f : 0.68f), nivel - 1, q);
    }
  }
};

CALIENTE int Motor::tejeFila(Obra& o, int y) {
  const Elem& e = elem[o.que];
  const float* p = o.p;
  u8* f = g + idx(0, y);
  int puestos = 0;
  const int umbral = o.densidad >= 100 ? 256 : o.densidad * 256 / 100;
  auto cae = [&](int x, int que) {
    if (midiendo) {  // solo cuenta cuánto hueco hay
      medida[1]++;
      if (f[x] < 16 || elem[f[x] >> 4].tipo > POLVO) medida[0]++;
      return;
    }
    if (umbral < 256 && (int)(azar.sig() >> 24) >= umbral) return;
    const u8 v = f[x];
    if (o.sobre >= 0 ? v >> 4 != o.sobre : (o.sobre == -2 && v > 15 && elem[v >> 4].tipo <= POLVO)) return;
    f[x] = nace(que);
    puestos++;
    if (e.conTemp) {
      Flot& q = T[bloque(x, y)];
      q += (e.temp - q) * 0.07f;
    }
  };
  auto tira = [&](float a, float b) {  // de a a b, ambos incluidos
    const int xa = mayor((int)suelo(a + 0.5f), (int)o.x0), xb = menor((int)suelo(b - 0.5f), (int)o.x1);
    for (int x = xa; x <= xb; x++) cae(x, o.que);
  };
  const float yc = y + 0.5f;
  switch (o.forma) {
    case F_RECT:
      for (int x = o.x0; x <= o.x1; x++) cae(x, o.que);
      break;
    case F_ELIPSE: {
      const float d = (yc - p[1]) / p[3], q = 1 - d * d;
      if (q > 0) {
        const float s = raiz(q) * p[2];
        tira(p[0] - s, p[0] + s);
      }
      break;
    }
    case F_ANILLO: {
      const float d = yc - p[1], ra = p[2] - p[3], rb = p[2] + p[3], qb = rb * rb - d * d;
      if (qb <= 0) break;
      const float sb = raiz(qb), sa = ra > 0 ? raiz(ra * ra - d * d) : 0;
      if (sa <= 0) tira(p[0] - sb, p[0] + sb);
      else tira(p[0] - sb, p[0] - sa), tira(p[0] + sa, p[0] + sb);
      break;
    }
    case F_LINEA: {
      const float dx = p[2] - p[0], dy = p[3] - p[1], l2 = mayor(dx * dx + dy * dy, 1e-6f), r2 = p[4] * p[4] + 0.2f;
      for (int x = o.x0; x <= o.x1; x++) {
        const float ax = x + 0.5f - p[0], ay = yc - p[1], u = entre((ax * dx + ay * dy) / l2, 0.0f, 1.0f);
        const float ex = ax - dx * u, ey = ay - dy * u;
        if (ex * ex + ey * ey <= r2) cae(x, o.que);
      }
      break;
    }
    case F_POLIGONO: {
      float c[16];
      int n = 0;
      for (int k = 0; k < o.n; k++) {
        const float *a = p + 2 * k, *b = p + 2 * ((k + 1) % o.n);
        if ((a[1] <= yc) == (b[1] <= yc)) continue;
        const float x = a[0] + (yc - a[1]) / (b[1] - a[1]) * (b[0] - a[0]);
        int q = n++;
        while (q > 0 && c[q - 1] > x) c[q] = c[q - 1], q--;
        c[q] = x;
      }
      for (int k = 0; k + 1 < n; k += 2) tira(c[k], c[k + 1]);
      break;
    }
    case F_TERRENO:
      for (int x = o.x0; x <= o.x1; x++)
        if (y >= alturas[x]) cae(x, o.que);
      break;
    case F_TECHO:
      for (int x = o.x0; x <= o.x1; x++)
        if (y <= alturas[x]) cae(x, o.que);
      break;
    case F_MANCHAS: {
      const u32 s = (u32)p[2];
      const float esc = 2.2f / p[1];
      for (int k = 0; k < (int)p[0]; k++) {
        const u32 r = revuelve(s + (u32)k * 977u);
        const float cx = o.x0 + (r & 0xFFFF) * (1.0f / 65536) * (o.x1 - o.x0), cy = o.y0 + (r >> 16) * (1.0f / 65536) * (o.y1 - o.y0);
        const float rr = p[1] * (0.6f + 0.6f * ruidoEn(k, 3, s)), dy = yc - cy;
        if (absf(dy) > rr * 1.4f) continue;
        const int xa = mayor((int)(cx - rr * 1.4f), (int)o.x0), xb = menor((int)(cx + rr * 1.4f), (int)o.x1);
        for (int x = xa; x <= xb; x++) {
          const float dx = x + 0.5f - cx, q = rr * (0.6f + 0.8f * ruido(x * esc, y * esc, s + k));
          if (dx * dx + dy * dy < q * q) cae(x, o.que);
        }
      }
      break;
    }
    case F_PUNTOS: {
      const float por = p[0] / (o.y1 - o.y0 + 1);
      int n = (int)por + (azar.real() < por - (int)por ? 1 : 0);
      while (n--) cae(o.x0 + azar.hasta(o.x1 - o.x0 + 1), o.que);
      break;
    }
    case F_TEXTO:
      for (int x = o.x0; x <= o.x1; x++)
        if (muestra((const u8*)o.txt, o.cols, (x + 0.5f - p[0]) / p[2], (yc - p[1]) / p[2]) > 0.499f) cae(x, o.que);
      break;
    case F_FORMULA: {
      Entorno en = entorno();
      for (int x = o.x0; x <= o.x1; x++) {
        entornoEn(en, x + 0.5f, yc);
        if (o.f.evalua(en) > 0) cae(x, o.que);
      }
      break;
    }
    case F_BROTES: {
      for (int x = o.x0; x <= o.x1; x++) {
        if (f[x] > 15 && !(mascGases >> (f[x] >> 4) & 1)) continue;
        const int k = (gAng[bloque(x, y)] + 16) >> 5 & 7;
        const int gx = ((k + 1) & 7) < 3 ? 1 : k > 2 && k < 6 ? -1 : 0, gy = k > 0 && k < 4 ? 1 : k > 4 ? -1 : 0;
        if (o.sobre > 0 ? !dentro(x + gx, y + gy) || g[idx(x + gx, y + gy)] >> 4 != o.sobre : !suelo_(x + gx, y + gy, o.que)) continue;
        if ((int)(azar.sig() >> 24) >= umbral) continue;
        // un tallo que sube y se inclina un poco
        int px = x, py = y, lado = 0;
        const int alto = 1 + (int)(p[0] * (0.25f + 0.75f * azar.real()));
        for (int q = 0; q < alto && dentro(px, py); q++) {
          u8& c = g[idx(px, py)];
          if (c > 15 && !(mascGases >> (c >> 4) & 1)) break;
          c = nace(o.que);
          puestos++;
          px -= gx;
          py -= gy;
          if ((azar.sig() & 7) == 0) lado = azar.hasta(3) - 1;
          if (lado && (azar.sig() & 3) == 0) px += gy ? lado : 0, py += gy ? 0 : lado;
        }
      }
      break;
    }
    case F_ARBOL: {
      const u32 sem = (u32)p[3];
      const float ux_ = coseno(p[4]), uy_ = seno(p[4]);  // hacia arriba
      auto cabe = [&](int x, bool tronco) {
        const int v = f[x] >> 4;
        return !v || (mascGases >> v & 1) || (tronco && v == o.n);
      };
      auto trazo = [&](float xa, float ya, float xb, float yb, float ra, float rb, int que, bool tronco) {
        const float r = mayor(ra, 0.5f);
        if (yc < menor(ya, yb) - r || yc > mayor(ya, yb) + r) return;
        const float dx = xb - xa, dy = yb - ya, l2 = mayor(dx * dx + dy * dy, 1e-4f);
        for (int x = mayor((int)(menor(xa, xb) - r), (int)o.x0); x <= menor((int)(mayor(xa, xb) + r), (int)o.x1); x++) {
          const float ax = x + 0.5f - xa, ay = yc - ya, u = entre((ax * dx + ay * dy) / l2, 0.0f, 1.0f);
          const float ex = ax - dx * u, ey = ay - dy * u, q = mayor(ra + (rb - ra) * u, 0.5f);
          if (ex * ex + ey * ey <= q * q + 0.05f && cabe(x, tronco)) f[x] = nace(que), puestos++;
        }
      };
      auto tronco = [&](float xa, float ya, float xb, float yb, float ra, float rb) { trazo(xa, ya, xb, yb, ra, rb, o.que, true); };
      auto copa = [&](float x0, float y0, float c, u32 s) {
        if (o.n == NADIE) return;
        c = mayor(c, 1.2f);
        const float dy = (yc - y0) * 1.2f;
        if (absf(dy) > c * 1.2f) return;
        for (int x = mayor((int)(x0 - c * 1.2f), (int)o.x0); x <= menor((int)(x0 + c * 1.2f), (int)o.x1); x++) {
          const float dx = x + 0.5f - x0, q = c * (0.62f + 0.58f * ruido(x * 0.4f, y * 0.4f, s & 255));
          if (dx * dx + dy * dy < q * q && cabe(x, false)) f[x] = nace(o.n), puestos++;
        }
      };
      const float grueso = mayor(p[2] * 0.042f, 0.8f);
      if (o.cols == 1) {  // pino: pisos de ramas que se estrechan hacia la punta
        tronco(p[0], p[1], p[0] + ux_ * p[2] * 0.6f, p[1] + uy_ * p[2] * 0.6f, grueso * 0.8f, 0.5f);
        if (o.n == NADIE) break;
        for (int x = o.x0; x <= o.x1; x++) {
          const float dx = x + 0.5f - p[0], dy = yc - p[1], u = (dx * ux_ + dy * uy_) / p[2], q = absf(dy * ux_ - dx * uy_);
          if (u < 0.13f || u > 1.05f) continue;
          const float piso = u * 7 + 0.4f * ruido(x * 0.3f, 2.5f, sem & 255), z = piso - suelo(piso);
          if (q < p[2] * 0.25f * (1.05f - u) * (1.2f - 0.65f * z) && cabe(x, false)) f[x] = nace(o.n), puestos++;
        }
      } else if (o.cols == 2) {  // palmera: tronco que se comba y un penacho de hojas que caen
        const float comba = ((sem & 255) * (1.0f / 255) - 0.5f) * 0.55f * p[2];
        float xa = p[0], ya = p[1];
        for (int k = 1; k <= 6; k++) {
          const float u = k * (1.0f / 6), l = u * p[2] * 0.8f, c = comba * u * u;
          const float xb = p[0] + ux_ * l - uy_ * c, yb = p[1] + uy_ * l + ux_ * c;
          tronco(xa, ya, xb, yb, grueso * (1 - 0.35f * u), grueso * (0.95f - 0.35f * u));
          xa = xb;
          ya = yb;
        }
        if (o.n != NADIE)
          for (int k = 0; k < 9; k++) {
            const u32 q = revuelve(sem + (u32)k * 131u);
            const float a = p[4] + (k - 4) * 0.42f + ((q & 255) * (1.0f / 255) - 0.5f) * 0.25f, L = p[2] * (0.34f + (q >> 8 & 255) * 0.0004f);
            float x0 = xa, y0 = ya;
            for (int j = 1; j <= 4; j++) {
              const float s = j * 0.25f, cae_ = s * s * p[2] * 0.3f;
              const float x1 = xa + coseno(a) * L * s - ux_ * cae_, y1 = ya + seno(a) * L * s - uy_ * cae_;
              trazo(x0, y0, x1, y1, grueso * 0.75f * (1.15f - s), grueso * 0.75f * (0.9f - s), o.n, false);
              x0 = x1;
              y0 = y1;
            }
          }
      } else {
        Ramaje<decltype(tronco), decltype(copa)> R{p, tronco, copa};
        R.rama(p[0], p[1], p[4], p[2] * 0.4f, grueso, 3, sem);
      }
      break;
    }
    case F_DIBUJO: {  // amplía el dibujo votando entre las cuatro casillas más cercanas
      const float v = (yc - p[1]) / p[2] - 0.5f;
      const int cv = (int)suelo(v);
      const float fv = v - cv;
      auto casilla = [&](int c, int r) { return c >= 0 && c < o.cols && r >= 0 && r < o.filas ? (u8)o.txt[r * o.cols + c] : NADIE; };
      for (int x = o.x0; x <= o.x1; x++) {
        const float u = (x + 0.5f - p[0]) / p[2] - 0.5f;
        const int cu = (int)suelo(u);
        const float fu = u - cu;
        const u8 id[4] = {casilla(cu, cv), casilla(cu + 1, cv), casilla(cu, cv + 1), casilla(cu + 1, cv + 1)};
        const float q[4] = {(1 - fu) * (1 - fv), fu * (1 - fv), (1 - fu) * fv, fu * fv};
        float mejor = -1;
        u8 que = NADIE;
        for (int a = 0; a < 4; a++) {
          float s = 0;
          for (int b = 0; b < 4; b++) s += id[a] == id[b] ? q[b] : 0;
          if (s > mejor + 1e-4f) mejor = s, que = id[a];
        }
        if (que != NADIE) cae(x, que);
      }
      break;
    }
  }
  return puestos;
}

// ---------------------------------------------------------------- texto que llega
static bool esRegla(const char* s, int n) {
  int k = 0;
  while (k < n && esLetra(s[k])) k++;
  return cual(s, k, "cada/tras/despues/cuando/si/repite") >= 0;
}

void Motor::ejecuta(const char* s, int n) {
  if (profundidad > 3) return;
  profundidad++;
  char b[MAX_LINEA];
  const int k = normaliza(s, n, b, sizeof b);
  for (int i = 0; i < k;) {
    int j = i;
    while (i < k && b[i] == ' ') i++;
    if (esRegla(b + i, k - i)) j = k;  // un reflejo se queda con todo lo que sigue
    else {
      bool com = false;
      for (j = i; j < k && (com || b[j] != ';'); j++)
        if (b[j] == '"') com = !com;
    }
    int fin = j;
    while (fin > i && b[fin - 1] == ' ') fin--;
    if (fin > i) {
      Interprete z(*this, b + i, fin - i);
      z.orden(b + i, fin - i);
    }
    i = j + 1;
  }
  profundidad--;
}

void Motor::linea(const char* s) {
  while (*s) {
    int n = 0;
    while (s[n] && s[n] != '\n') n++;
    if (n) ejecuta(s, n);
    s += n + (s[n] ? 1 : 0);
  }
}

int Motor::encolar(const char* s, int n) {
  int k = 0;
  while (k < n && usadoCola() < TAM_COLA - 1) {
    cola[colaFin] = s[k++];
    colaFin = (colaFin + 1) % TAM_COLA;
  }
  return k;
}

void Motor::vaciaCola() {
  colaIni = colaFin = 0;
  obraViva = pluma.viva = inventor.vivo = false;
  pausa = 0;
}

void Motor::pasoCola() {
  if (obraViva) {
    for (int k = mayor(4, h / 20); k-- && obraViva;) avanzaObra();
    return;
  }
  if (pausa > 0) {
    pausa -= 1.0f / TPS;
    return;
  }
  // Lo que ha pedido la cola se acaba antes de seguir con ella. Lo que se le ocurre a quien vive aquí,
  // no: si llega algo de fuera, pasa delante.
  if (pluma.viva && (pluma.pedida || colaIni == colaFin)) return pasoPluma();
  if (inventor.vivo && (inventor.pedido || colaIni == colaFin)) return pasoInventor();
  for (int l = 0; l < 4 && !obraViva && !(pluma.viva && pluma.pedida) && !(inventor.vivo && inventor.pedido) && pausa <= 0 && disolucion <= 0 && colaIni != colaFin; l++) {
    char b[MAX_LINEA];
    int n = 0, i = colaIni;
    bool hay = false;
    while (i != colaFin && !hay) {
      const char c = cola[i];
      i = (i + 1) % TAM_COLA;
      if (c == '\n') hay = true;
      else if (n < MAX_LINEA - 1) b[n++] = c;
    }
    if (!hay) {
      if (usadoCola() >= TAM_COLA - 1) colaIni = colaFin;  // una línea sin fin no es Génesis
      if (pluma.viva) pasoPluma();  // aún no ha llegado entera
      else if (inventor.vivo) pasoInventor();
      return;
    }
    colaIni = i;
    tejiendo = deCola = true;
    ejecuta(b, n);
    tejiendo = deCola = false;
  }
}

// ---------------------------------------------------------------- reflejos
void Motor::quitaRegla(int i) {
  Regla& r = regla[i];
  if (r.tipo == R_LIBRE) return;
  r.tipo = R_LIBRE;
  for (int k = r.ini; k + r.largo < usadoReglas; k++) textoReglas[k] = textoReglas[k + r.largo];
  usadoReglas -= r.largo;
  for (int k = 0; k < MAX_REGLA; k++)
    if (regla[k].tipo != R_LIBRE && regla[k].ini > r.ini) regla[k].ini -= r.largo;
}

void Motor::pasoReglas() {
  for (int i = 0; i < MAX_REGLA; i++) {
    Regla& r = regla[i];
    if (r.tipo == R_LIBRE) continue;
    bool ya = false;
    switch (r.tipo) {
      case R_CADA:
      case R_TRAS: ya = t >= r.cuando; break;
      case R_TOQUE:
        ya = r.antes;
        r.antes = false;
        break;
      case R_CUANDO:
        if (((nTick + i) & 7) == 0 && t - r.cuando > 2) {
          const bool v = r.cond.evalua(entorno()) != 0;
          ya = v && !r.antes;
          r.antes = v;
          if (ya) r.cuando = t;
        }
        break;
      default: break;
    }
    if (!ya) continue;
    char b[MAX_LINEA];
    const int n = menor((int)r.largo, MAX_LINEA - 1);
    copia(b, textoReglas + r.ini, n);
    deGesto = r.gesto;
    if (r.tipo == R_CADA) r.cuando = t + mayor(r.cond.evalua(entorno()), 0.1f);
    else if (r.tipo == R_TRAS) quitaRegla(i);
    ejecuta(b, n);  // puede crear o quitar reflejos: ya no se usa r
    deGesto = false;
  }
}

}  // namespace demiurgo
