// Demiurgo · motor_wasm.cpp
// El mismo motor que corre en el ESP32, asomado a JavaScript. Sin emscripten ni
// libc: clang y nada más (web/construir.sh). El .wasm ya compilado va en el repositorio.
#include "../motor/src/instinto.h"

using namespace demiurgo;
#define API(nombre) extern "C" __attribute__((export_name(#nombre)))

extern "C" {
extern unsigned char __heap_base;
__attribute__((no_builtin)) void* memcpy(void* d, const void* s, size_t n) {
  u8* a = (u8*)d;
  const u8* b = (const u8*)s;
  while (n--) *a++ = *b++;
  return d;
}
__attribute__((no_builtin)) void* memset(void* d, int v, size_t n) {
  u8* a = (u8*)d;
  while (n--) *a++ = (u8)v;
  return d;
}
}
inline void* operator new(size_t, void* p) noexcept { return p; }

// Memoria: se pide y no se devuelve. Para otra pantalla se crea otra instancia.
static size_t cima = 0;
static void* pide(size_t n, bool = false) {
  if (!cima) cima = (size_t)&__heap_base;
  cima = (cima + 15) & ~(size_t)15;
  const size_t r = cima, hay = __builtin_wasm_memory_size(0) << 16;
  cima += n;
  if (cima > hay && __builtin_wasm_memory_grow(0, (cima - hay + 65535) >> 16) == (size_t)-1) return nullptr;
  return (void*)r;
}

static Motor* m = nullptr;
static Instinto* instinto = nullptr;
static u16* lienzo = nullptr;
static u32* rgba = nullptr;
static char buzon_[4096];
static Evento ev;
static float sg[MAX_ELEM + MAX_ESP + 8];

API(iniciar) int iniciar(int w, int h, int particulas, u32 semilla) {
  void *p = pide(sizeof(Motor)), *q = pide(sizeof(Instinto));
  if (!p || !q) return 0;
  m = new (p) Motor;
  instinto = new (q) Instinto;
  if (!m->iniciar(w, h, particulas, pide)) return 0;
  m->semilla(semilla);
  instinto->semilla(semilla * 31 + 7);
  lienzo = (u16*)pide(w * 32 * 2);
  rgba = (u32*)pide((size_t)w * h * 4);
  return lienzo && rgba;
}
API(paso) void paso(int n) {
  while (n-- > 0) m->tick();
}
// Pinta por franjas, como la pantalla de verdad, y devuelve píxeles RGBA con los
// 65.536 colores que esa pantalla sabe enseñar.
API(pinta) u32* pinta() {
  const int w = m->ancho(), h = m->alto();
  for (int y = 0; y < h; y += 32) {
    const int n = menor(32, h - y);
    m->pintar(y, n, lienzo, false);
    for (int k = 0; k < n * w; k++) {
      const u32 c = lienzo[k], r = c >> 11, g = c >> 5 & 63, b = c & 31;
      rgba[y * w + k] = 0xFF000000u | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2);
    }
  }
  return rgba;
}
API(buzon) char* buzon() { return buzon_; }
API(linea) void linea(int n) {
  buzon_[entre(n, 0, (int)sizeof buzon_ - 1)] = 0;
  m->linea(buzon_);
}
API(encola) int encola(int n) { return m->encolar(buzon_, entre(n, 0, (int)sizeof buzon_)); }
API(vacia) void vacia() { m->vaciaCola(); }
API(ocupado) int ocupado() { return m->ocupado(); }
API(toque) void toque(int x, int y, int p) { m->toque(x, y, p != 0); }
API(preguntando) int preguntando() { return m->preguntando(); }
API(inclina) void inclina(float gx, float gy) { m->inclina(gx, gy); }
API(piensa) void piensa(int si) { m->piensa(si != 0); }
API(compania) void compania(int si) { m->compania = si != 0; }
API(redonda) void redonda(int si) { m->redonda = si != 0; }
// Un vistazo del instinto (una vez por segundo). Devuelve 1 si toca pasar a otro universo.
API(improvisa) int improvisa(float paciencia) {
  instinto->paciencia = paciencia;
  return instinto->paso(*m);
}
API(hora) void hora(int h, int mi, int s) { m->ponHora(h, mi, s); }
API(recuerdos) const void* recuerdos() { return &m->recuerdos(); }
API(tamRecuerdos) int tamRecuerdos() { return sizeof(Recuerdos); }
API(recuerda) int recuerda(int n) { return m->recuerda(buzon_, n); }
API(alguien) const char* alguien() {  // cómo está quien vive ahí
  if (!m->habitado()) return nullptr;
  m->cuentaHabitante(buzon_, 400);
  return buzon_;
}
API(evento) int evento() { return m->siguienteEvento(ev) ? ev.tipo : 0; }
API(texto) const char* texto() { return ev.texto; }
API(universo) const char* universo() { return m->nombreUniverso(); }
API(signos) float* signos() {
  const Signos& s = m->signos();
  int k = 0;
  for (; k < MAX_ELEM + MAX_ESP; k++) sg[k] = s.pct[k];
  sg[k++] = s.cambio;
  sg[k++] = s.variedad;
  sg[k++] = s.calor;
  sg[k++] = (float)s.vivos;
  sg[k++] = s.quieto;
  sg[k++] = m->tiempo();
  sg[k++] = (float)m->nParticulas();
  sg[k++] = (float)m->memoria();
  return sg;
}
API(nombre) const char* nombre(int i) { return i < MAX_ELEM ? m->nombreElem(i) : m->nombreEsp(i - MAX_ELEM); }
API(tipo) int tipo(int i) { return m->tipoElem(i); }
API(color) u32 color(int i) {
  u8 c[3];
  m->colorElem(i, c);
  return (u32)c[0] << 16 | (u32)c[1] << 8 | c[2];
}
API(atomo) int atomo(int x, int y) { return m->atomo(x, y) >> 4; }
API(grados) float grados(int x, int y) { return m->temperaturaEn(x, y); }
