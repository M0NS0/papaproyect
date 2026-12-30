// Demiurgo · base.h
// Herramientas mínimas del motor: azar, matemática rápida y utilidades de texto.
// Sin libc, sin libm y sin STL: el mismo código corre en un ESP32, en
// WebAssembly y en las pruebas nativas.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace demiurgo {

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef u32 __attribute__((may_alias)) u32a;  // para mirar 4 átomos de una vez

template <class T> inline T menor(T a, T b) { return a < b ? a : b; }
template <class T> inline T mayor(T a, T b) { return a > b ? a : b; }
template <class T> inline T entre(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float absf(float v) { return v < 0 ? -v : v; }

// ---------------------------------------------------------------- azar
struct Azar {
  u32 s = 0x9E3779B9u;
  void semilla(u32 v) { s = v ? v : 0x9E3779B9u; }
  inline u32 sig() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
  }
  inline float real() { return (float)(sig() >> 8) * (1.0f / 16777216.0f); }           // [0,1)
  inline float rango(float a, float b) { return a + (b - a) * real(); }
  inline int hasta(int n) { return n > 0 ? (int)(((u64)sig() * (u32)n) >> 32) : 0; }    // [0,n)
};

// ---------------------------------------------------------------- matemática
// Convierte a entero sin comportamiento indefinido aunque v sea NaN o enorme.
inline int entero(float v) {
  if (!(v > -1.0e8f)) return v != v ? 0 : -100000000;
  if (v > 1.0e8f) return 100000000;
  return (int)v;
}
inline float suelo(float v) {
  if (!(v > -1.0e8f && v < 1.0e8f)) return v != v ? 0.0f : v;
  int i = (int)v;
  return (float)(i - (v < (float)i ? 1 : 0));
}
inline float raiz(float v) { return v > 0 ? __builtin_sqrtf(v) : 0.0f; }

// Seno con el ángulo en vueltas (1.0 = 360°). Error máximo ~0.001.
inline float senoVueltas(float v) {
  v -= suelo(v + 0.5f);
  float y = v * (8.0f - 16.0f * absf(v));
  return y * (0.775f + 0.225f * absf(y));
}
inline float seno(float x) { return senoVueltas(x * 0.15915494f); }
inline float coseno(float x) { return senoVueltas(x * 0.15915494f + 0.25f); }

inline float arcotan2(float y, float x) {
  float ax = absf(x), ay = absf(y);
  float mx = mayor(ax, ay);
  if (!(mx > 1e-12f)) return 0;
  float a = menor(ax, ay) / mx, s = a * a;
  float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
  if (ay > ax) r = 1.57079637f - r;
  if (x < 0) r = 3.14159274f - r;
  return y < 0 ? -r : r;
}

union BitsF {
  float f;
  u32 u;
};
inline float dosElevado(float p) {
  if (!(p > -126.0f)) return 0;
  if (p > 60.0f) p = 60.0f;
  float e = suelo(p), f = p - e;
  BitsF b;
  b.u = (u32)((int)e + 127) << 23;
  return b.f * (1.0f + f * (0.6951786f + f * (0.2261697f + f * 0.0786517f)));
}
inline float logBase2(float v) {
  if (!(v > 1e-30f)) return -99.0f;
  BitsF b;
  b.f = v;
  int e = (int)((b.u >> 23) & 255) - 127;
  b.u = (b.u & 0x7FFFFFu) | 0x3F800000u;
  float m = b.f;
  return (float)e + (-1.7417939f + (2.8212026f + (-1.4699568f + (0.4471798f - 0.0565708f * m) * m) * m) * m);
}
inline float exponencial(float v) { return dosElevado(v * 1.44269504f); }
inline float potencia(float b, float e) {
  if (b == 0) return e == 0 ? 1.0f : 0.0f;
  // Exponentes enteros pequeños: exactos y con el signo correcto.
  if (e == suelo(e) && absf(e) <= 16.0f) {
    int n = (int)absf(e);
    float r = 1, q = b;
    while (n) {
      if (n & 1) r *= q;
      q *= q;
      n >>= 1;
    }
    return e < 0 ? (r != 0 ? 1.0f / r : 0.0f) : r;
  }
  return b < 0 ? 0.0f : dosElevado(e * logBase2(b));
}

inline u32 revuelve(u32 h) {
  h ^= h >> 16;
  h *= 0x45d9f3bu;
  h ^= h >> 16;
  h *= 0x45d9f3bu;
  h ^= h >> 16;
  return h;
}
inline float ruidoEn(int x, int y, u32 s) {
  return (float)(revuelve((u32)x * 0x1f1f1f1fu ^ revuelve((u32)y + s * 7919u)) >> 8) * (1.0f / 16777216.0f);
}
// Ruido suave 2D, 0..1.
inline float ruido(float x, float y, u32 s) {
  x = entre(x, -1e6f, 1e6f);
  y = entre(y, -1e6f, 1e6f);
  float fx = suelo(x), fy = suelo(y);
  int ix = (int)fx, iy = (int)fy;
  fx = x - fx;
  fy = y - fy;
  fx = fx * fx * (3 - 2 * fx);
  fy = fy * fy * (3 - 2 * fy);
  float a = ruidoEn(ix, iy, s), b = ruidoEn(ix + 1, iy, s);
  float c = ruidoEn(ix, iy + 1, s), d = ruidoEn(ix + 1, iy + 1, s);
  a += (b - a) * fx;
  c += (d - c) * fx;
  return a + (c - a) * fy;
}

// ---------------------------------------------------------------- memoria y texto
inline void pon(void* d, u8 v, size_t n) { __builtin_memset(d, v, n); }
inline void copia(void* d, const void* o, size_t n) { __builtin_memcpy(d, o, n); }
inline int largo(const char* s) {
  int n = 0;
  while (s[n]) n++;
  return n;
}
inline bool igual(const char* a, const char* b) {
  while (*a && *a == *b) a++, b++;
  return *a == *b;
}
// Al ESP32 clásico le sobran unos 30 KB de RAM de instrucciones, que solo se puede leer y
// escribir de 32 en 32 bits y con registros enteros. Flot es un float y Octeto un cuarto de
// palabra que cumplen esa norma: así la temperatura, el aire y las criaturas viven ahí y
// dejan sitio a la WiFi. En un PC son un float y un octeto normales.
#if defined(__XTENSA__)
struct Flot {
  u32 b;
  inline __attribute__((always_inline)) operator float() const {
    float f;
    __asm__("wfr %0, %1" : "=f"(f) : "r"(b));
    return f;
  }
  inline __attribute__((always_inline)) Flot& operator=(float f) {
    u32 v;
    __asm__("rfr %0, %1" : "=r"(v) : "f"(f));
    b = v;
    return *this;
  }
  inline Flot& operator+=(float f) { return *this = (float)*this + f; }
  inline Flot& operator-=(float f) { return *this = (float)*this - f; }
  inline Flot& operator*=(float f) { return *this = (float)*this * f; }
};
template <int CUAL>
struct Octeto {
  u32 b;
  inline __attribute__((always_inline)) u32 entera() const {
    u32 v = b;
    __asm__("" : "+r"(v));  // que nadie lea solo el trozo que le interesa
    return v;
  }
  inline __attribute__((always_inline)) operator u8() const { return (u8)(entera() >> (CUAL * 8)); }
  inline __attribute__((always_inline)) Octeto& operator=(u8 o) {
    u32 v = (entera() & ~(255u << (CUAL * 8))) | (u32)o << (CUAL * 8);
    __asm__("" : "+r"(v));
    b = v;
    return *this;
  }
  inline Octeto& operator+=(int n) { return *this = (u8)((u8)*this + n); }
  inline Octeto& operator++() { return *this += 1; }
  inline void operator++(int) { *this += 1; }
};
#else
typedef float Flot;
#endif
inline void ceros(Flot* p, int n) {
  for (int k = 0; k < n; k++) p[k] = 0.0f;
}

// Posición de s en una lista "alto/arriba,bajo/abajo": 0, 1... o -1.
inline int cual(const char* s, int n, const char* k) {
  int grupo = 0;
  while (*k) {
    int i = 0;
    while (i < n && k[i] && s[i] == k[i]) i++;
    if (i == n && (!k[i] || k[i] == '/' || k[i] == ',')) return grupo;
    while (*k && *k != '/' && *k != ',') k++;
    if (*k == ',') grupo++;
    if (*k) k++;
  }
  return -1;
}
inline void copiaTexto(char* d, const char* o, int tam) {
  int i = 0;
  for (; i < tam - 1 && o[i]; i++) d[i] = o[i];
  d[i] = 0;
}
inline bool esLetra(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
inline bool esCifra(char c) { return c >= '0' && c <= '9'; }

// Un número en dos octetos, para tablas de gustos y cuentas: con cuatro cifras sobra.
template <typename N, int MIL>
struct Corto {
  N v;
  operator float() const { return v * (1.0f / MIL); }
  Corto& operator=(float f) {
    v = (N)(f * MIL + (f < 0 ? -0.5f : 0.5f));
    return *this;
  }
  Corto& operator+=(float f) { return *this = (float)*this + f; }
  Corto& operator*=(float f) { return *this = (float)*this * f; }
};
typedef Corto<i16, 10000> Gusto;  // de -3.2 a 3.2
typedef Corto<u16, 1600> Veces;   // de 0 a 40

}  // namespace demiurgo
