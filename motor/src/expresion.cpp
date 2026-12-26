// Demiurgo · expresion.cpp
#include "expresion.h"

namespace demiurgo {

// Los datos llevan su índice en el mismo byte: las fórmulas ocupan la mitad y van más deprisa.
constexpr u8 O_NUM = 0x80;  // | índice de constante
constexpr u8 O_VAR = 0x90;  // | variable
constexpr u8 O_POB = 0xA0;  // | índice de población
static_assert(Expresion::MAX_CTE <= 16 && N_VARIABLES <= 16, "no caben en su mitad del byte");

enum Op : u8 {
  O_SUMA, O_RESTA, O_MULT, O_DIV, O_MOD, O_POT, O_NEG,
  O_MENOR, O_MAYOR, O_IGUAL, O_Y, O_O,
  O_SEN, O_COS, O_TAN, O_ABS, O_RAIZ, O_EXP, O_LOG, O_PISO, O_SIGNO,
  O_MIN, O_MAX, O_ATAN2, O_HIPOT, O_RUIDO, O_ENTRE01, O_MEZCLA, O_RND, O_RND2,
  O_ENTRE, O_TECHO, O_REDONDO, O_FRAC, O_ONDA, O_TANH
};

struct Funcion {
  const char* nombre;
  u8 op, args;
};
static const Funcion FUNCIONES[] = {
    {"sin", O_SEN, 1},      {"sen", O_SEN, 1},     {"seno", O_SEN, 1},    {"cos", O_COS, 1},
    {"coseno", O_COS, 1},   {"tan", O_TAN, 1},     {"abs", O_ABS, 1},     {"raiz", O_RAIZ, 1},
    {"sqrt", O_RAIZ, 1},    {"exp", O_EXP, 1},     {"log", O_LOG, 1},     {"ln", O_LOG, 1},
    {"piso", O_PISO, 1},    {"floor", O_PISO, 1},  {"entero", O_PISO, 1}, {"signo", O_SIGNO, 1},
    {"sign", O_SIGNO, 1},   {"min", O_MIN, 2},     {"max", O_MAX, 2},     {"atan2", O_ATAN2, 2},
    {"hipot", O_HIPOT, 2},  {"ruido", O_RUIDO, 2}, {"noise", O_RUIDO, 2}, {"mod", O_MOD, 2},
    {"pow", O_POT, 2},      {"potencia", O_POT, 2},{"limita", O_ENTRE01, 1}, {"mezcla", O_MEZCLA, 3},
    {"mix", O_MEZCLA, 3},   {"rnd", O_RND2, 2},    {"azar", O_RND2, 2},   {"rand", O_RND2, 2},
    {"random", O_RND2, 2},  {"aleatorio", O_RND2, 2}, {"hypot", O_HIPOT, 2}, {"length", O_HIPOT, 2},
    {"clamp", O_ENTRE, 3},  {"entre", O_ENTRE, 3}, {"ceil", O_TECHO, 1},  {"round", O_REDONDO, 1},
    {"redondea", O_REDONDO, 1}, {"fract", O_FRAC, 1}, {"frac", O_FRAC, 1}, {"int", O_PISO, 1},
    {"lerp", O_MEZCLA, 3},  {"step", O_ONDA, 2},   {"tanh", O_TANH, 1},   {"atan", O_ATAN2, 2},
};

struct NombreVar {
  const char* nombre;
  u8 v;
};
static const NombreVar VARIABLES[] = {
    {"x", V_X},           {"y", V_Y},          {"r", V_R},          {"a", V_A},
    {"t", V_T},           {"tx", V_TX},        {"ty", V_TY},        {"hora", V_HORA},
    {"minuto", V_MINUTO}, {"segundo", V_SEGUNDO}, {"cambio", V_CAMBIO}, {"vivos", V_VIVOS},
    {"calor", V_CALOR},   {"i", V_I},           {"sala", V_SALA},
};

struct Compilador {
  const char* p;
  const char* fin;
  Expresion& e;
  Resolutor res;
  void* yo;
  int prof = 0, pila = 0;
  bool ok = true;

  Compilador(const char* s, int n, Expresion& ex, Resolutor r, void* y) : p(s), fin(s + n), e(ex), res(r), yo(y) {}

  void salta() {
    while (p < fin && (*p == ' ' || *p == '\t')) p++;
  }
  char mira() {
    salta();
    return p < fin ? *p : 0;
  }
  bool come(char c) {
    if (mira() != c) return false;
    p++;
    return true;
  }
  void emite(u8 b) {
    if (e.n >= Expresion::MAX_COD) {
      ok = false;
      return;
    }
    e.cod[e.n++] = b;
  }
  void apila(int d) {
    pila += d;
    if (pila > Expresion::MAX_PILA || pila < 0) ok = false;
  }
  void numero(float v) {
    int k = 0;
    while (k < e.nc && e.cte[k] != v) k++;  // la que se repite se guarda una vez
    if (k >= Expresion::MAX_CTE) {
      ok = false;
      return;
    }
    if (k == e.nc) e.cte[e.nc++] = v;
    emite((u8)(O_NUM | k));
    apila(1);
  }

  bool nombreIgual(const char* a, int n, const char* b) {
    int i = 0;
    for (; i < n && b[i]; i++) {
      char c = a[i];
      if (c >= 'A' && c <= 'Z') c += 32;
      if (c != b[i]) return false;
    }
    return i == n && !b[i];
  }

  void primario() {
    if (!ok) return;
    if (++prof > 10) {
      ok = false;
      return;
    }
    char c = mira();
    if (c == '(') {
      p++;
      logica();
      if (!come(')')) ok = false;
    } else if (esCifra(c) || c == '.') {
      float v = 0;
      bool hay = false;
      while (p < fin && esCifra(*p)) v = v * 10 + (float)(*p++ - '0'), hay = true;
      if (p < fin && *p == '.') {
        p++;
        float d = 0.1f;
        while (p < fin && esCifra(*p)) v += (float)(*p++ - '0') * d, d *= 0.1f, hay = true;
      }
      if (!hay) ok = false;
      // unidades que la IA suele añadir: 10%, 5s
      if (p < fin && *p == '%' && (p + 1 == fin || !(esCifra(p[1]) || esLetra(p[1]) || p[1] == '('))) p++;
      else if (p < fin && *p == 's' && (p + 1 == fin || !(esLetra(p[1]) || esCifra(p[1])))) p++;
      numero(v);
    } else if (esLetra(c)) {
      const char* s = p;
      while (p < fin && (esLetra(*p) || esCifra(*p))) p++;
      int n = (int)(p - s);
      bool fn = p < fin && *p == '(';
      if (fn) {
        const Funcion* f = nullptr;
        for (const Funcion& k : FUNCIONES)
          if (nombreIgual(s, n, k.nombre)) f = &k;
        if (!f) {
          ok = false;
        } else {
          p++;
          if (f->op == O_RND2 && mira() == ')') {  // rnd()
            p++;
            emite(O_RND);
            apila(1);
          } else {
            int dados = 0;
            do {
              logica();
              dados++;
            } while (ok && come(','));
            if (!come(')')) ok = false;
            if (f->op == O_RND2 && dados == 1) {  // rnd(n) = 0..n
              emite(O_RND);
              apila(1);
              emite(O_MULT);
              apila(-1);
            } else {
              if (f->op == O_ATAN2 && dados == 1) numero(1), dados = 2;            // atan(v)
              if (f->op == O_ENTRE && dados == 1) numero(0), numero(1), dados = 3;  // clamp(v) = 0..1
              // min y max admiten los términos que hagan falta: max(a,b,c)
              for (; (f->op == O_MIN || f->op == O_MAX) && dados > 2; dados--) emite(f->op), apila(-1);
              if (dados != f->args) ok = false;
              emite(f->op);
              apila(1 - f->args);
            }
          }
        }
      } else if (nombreIgual(s, n, "rnd") || nombreIgual(s, n, "azar")) {
        emite(O_RND);
        apila(1);
      } else if (nombreIgual(s, n, "pi")) {
        numero(3.14159265f);
      } else {
        // Primero los nombres del universo: si la IA crea un elemento "a", manda él.
        int k = res ? res(yo, s, n) : -1;
        if (k >= 0) {
          emite((u8)(O_POB | k));
          apila(1);
        } else {
          bool hallada = false;
          for (const NombreVar& v : VARIABLES)
            if (nombreIgual(s, n, v.nombre)) {
              emite((u8)(O_VAR | v.v));
              apila(1);
              hallada = true;
              break;
            }
          if (!hallada) ok = false;
        }
      }
    } else {
      ok = false;
    }
    prof--;
  }
  void unario() {
    if (!ok) return;
    if (come('-')) {
      if (++prof > 10) {
        ok = false;
        return;
      }
      unario();
      prof--;
      emite(O_NEG);
      return;
    }
    if (come('+')) {
      if (++prof > 10) {
        ok = false;
        return;
      }
      unario();
      prof--;
      return;
    }
    primario();
    if (come('^') || (mira() == '*' && p + 1 < fin && p[1] == '*' && (p += 2))) {
      if (++prof > 10) {
        ok = false;
        return;
      }
      unario();  // asocia por la derecha y admite x^-2
      prof--;
      emite(O_POT);
      apila(-1);
    }
  }
  void producto() {
    unario();
    while (ok) {
      char c = mira();
      u8 op = c == '*' ? O_MULT : c == '/' ? O_DIV : c == '%' ? O_MOD : 0;
      if (!op) break;
      p++;
      unario();
      emite(op);
      apila(-1);
    }
  }
  void suma() {
    producto();
    while (ok) {
      char c = mira();
      if (c != '+' && c != '-') break;
      p++;
      producto();
      emite(c == '+' ? O_SUMA : O_RESTA);
      apila(-1);
    }
  }
  // a<b, a>b, a~b. Y encadenadas, como en un cuaderno: 0.3<r<0.5
  void relacion() {
    if (!ok) return;
    mira();
    const char* q = p;
    suma();
    for (bool sigue = false; ok; sigue = true) {
      char c = mira();
      if (c == '=' && p + 1 < fin && p[1] == '=') p++, c = '~';  // "==" se guarda como "~"
      if (c != '<' && c != '>' && c != '~') break;
      if (sigue) {  // repite el término de en medio
        const char* aqui = p;
        p = q;
        suma();
        p = aqui;
      }
      p++;
      if (p < fin && *p == '=') p++;  // <= y >= valen igual
      mira();
      q = p;
      suma();
      emite(c == '<' ? O_MENOR : c == '>' ? O_MAYOR : O_IGUAL);
      apila(-1);
      if (sigue) emite(O_Y), apila(-1);
    }
  }
  bool enlace(char signo, const char* a, const char* b) {
    const char c = mira();
    if (c == signo) {
      p++;
      if (p < fin && *p == signo) p++;
      return true;
    }
    int n = 0;
    while (p + n < fin && esLetra(p[n])) n++;
    if (!n || !(nombreIgual(p, n, a) || nombreIgual(p, n, b))) return false;
    p += n;
    return true;
  }
  void conjuncion() {
    relacion();
    while (ok && enlace('&', "y", "and")) {
      relacion();
      emite(O_Y);
      apila(-1);
    }
  }
  void logica() {
    if (!ok) return;
    conjuncion();
    while (ok && enlace('|', "o", "or")) {
      conjuncion();
      emite(O_O);
      apila(-1);
    }
  }
};

bool Expresion::esFuncion(const char* s, int n) {
  int i = n;
  while (i > 0 && (esLetra(s[i - 1]) || esCifra(s[i - 1]))) i--;
  for (const Funcion& f : FUNCIONES) {
    int k = 0;
    while (f.nombre[k] && i + k < n && f.nombre[k] == s[i + k]) k++;
    if (!f.nombre[k] && i + k == n) return true;
  }
  return false;
}

bool Expresion::compila(const char* s, int largoS, Resolutor res, void* yo) {
  n = nc = 0;
  Compilador c(s, largoS, *this, res, yo);
  c.logica();
  c.salta();
  if (!c.ok || c.p != c.fin || c.pila != 1) {
    n = nc = 0;
    return false;
  }
  return true;
}

float Expresion::evalua(const Entorno& e) const {
  if (!n) return 0;
  float pila[MAX_PILA + 1];
  int k = -1;
  for (int i = 0; i < n; i++) {
    const u8 c = cod[i];
    if (c & 0x80) {
      pila[++k] = c < O_VAR ? cte[c & 15] : c < O_POB ? e.v[c & 15] : e.poblacion ? e.poblacion[c & 31] : 0.0f;
      continue;
    }
    switch (c) {
      case O_RND: pila[++k] = e.azar->real(); break;
      case O_SUMA: k--; pila[k] += pila[k + 1]; break;
      case O_RESTA: k--; pila[k] -= pila[k + 1]; break;
      case O_MULT: k--; pila[k] *= pila[k + 1]; break;
      case O_DIV: k--; pila[k] = absf(pila[k + 1]) > 1e-9f ? pila[k] / pila[k + 1] : 0.0f; break;
      case O_MOD: {
        k--;
        float m = pila[k + 1];
        pila[k] = absf(m) > 1e-9f ? pila[k] - m * suelo(pila[k] / m) : 0.0f;
        break;
      }
      case O_POT: k--; pila[k] = potencia(pila[k], pila[k + 1]); break;
      case O_NEG: pila[k] = -pila[k]; break;
      case O_MENOR: k--; pila[k] = pila[k] < pila[k + 1] ? 1.0f : 0.0f; break;
      case O_MAYOR: k--; pila[k] = pila[k] > pila[k + 1] ? 1.0f : 0.0f; break;
      case O_IGUAL: k--; pila[k] = absf(pila[k] - pila[k + 1]) < 0.01f ? 1.0f : 0.0f; break;
      case O_Y: k--; pila[k] = pila[k] != 0 && pila[k + 1] != 0 ? 1.0f : 0.0f; break;
      case O_O: k--; pila[k] = pila[k] != 0 || pila[k + 1] != 0 ? 1.0f : 0.0f; break;
      case O_SEN: pila[k] = seno(pila[k]); break;
      case O_COS: pila[k] = coseno(pila[k]); break;
      case O_TAN: {
        float c = coseno(pila[k]);
        pila[k] = seno(pila[k]) / (absf(c) < 0.01f ? 0.01f : c);
        break;
      }
      case O_ABS: pila[k] = absf(pila[k]); break;
      case O_RAIZ: pila[k] = raiz(pila[k]); break;
      case O_EXP: pila[k] = exponencial(pila[k]); break;
      case O_LOG: pila[k] = logBase2(pila[k]) * 0.69314718f; break;
      case O_PISO: pila[k] = suelo(pila[k]); break;
      case O_SIGNO: pila[k] = pila[k] > 0 ? 1.0f : pila[k] < 0 ? -1.0f : 0.0f; break;
      case O_MIN: k--; pila[k] = menor(pila[k], pila[k + 1]); break;
      case O_MAX: k--; pila[k] = mayor(pila[k], pila[k + 1]); break;
      case O_ATAN2: k--; pila[k] = arcotan2(pila[k], pila[k + 1]); break;
      case O_HIPOT: k--; pila[k] = raiz(pila[k] * pila[k] + pila[k + 1] * pila[k + 1]); break;
      case O_RUIDO: k--; pila[k] = ruido(pila[k], pila[k + 1], 77); break;
      case O_ENTRE01: pila[k] = entre(pila[k], 0.0f, 1.0f); break;
      case O_MEZCLA: k -= 2; pila[k] += (pila[k + 1] - pila[k]) * pila[k + 2]; break;
      case O_RND2: k--; pila[k] += (pila[k + 1] - pila[k]) * e.azar->real(); break;
      case O_ENTRE: k -= 2; pila[k] = menor(mayor(pila[k], pila[k + 1]), pila[k + 2]); break;
      case O_TECHO: pila[k] = -suelo(-pila[k]); break;
      case O_REDONDO: pila[k] = suelo(pila[k] + 0.5f); break;
      case O_FRAC: pila[k] -= suelo(pila[k]); break;
      case O_ONDA: k--; pila[k] = pila[k + 1] >= pila[k] ? 1.0f : 0.0f; break;  // step(umbral, v)
      case O_TANH: {
        const float q = exponencial(entre(pila[k] * 2, -40.0f, 40.0f));
        pila[k] = (q - 1) / (q + 1);
        break;
      }
      default: return 0;
    }
  }
  float v = pila[0];
  return v > -1e9f && v < 1e9f ? v : 0.0f;  // también descarta NaN
}

}  // namespace demiurgo
