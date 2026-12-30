// Como en la placa: un núcleo pinta sin parar mientras el otro hace nacer, mudarse e irse a quien vive ahí.
//   hilos semilla segundos
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <atomic>
#include <chrono>
#include "motor.h"
using namespace demiurgo;
static void* pide(size_t n, bool) { return calloc(1, n); }
int main(int c, char** v) {
  static Motor m; m.iniciar(320, 240, 400, pide); m.semilla(atoi(v[1])); m.inclina(0, 1);
  std::atomic<bool> fin{false};
  std::thread pinta([&] { static u16 p[320 * 16]; int k = 0; while (!fin) { for (int y = 0; y < 240; y += 16) m.pintar(y, 16, p, true); } });
  auto t0 = std::chrono::steady_clock::now(); int n = 0;
  while (std::chrono::steady_clock::now() - t0 < std::chrono::seconds(atoi(v[2]))) {
    if (n % 50 == 0) m.encolar("UNIVERSO \"a\"\nPINTA tierra terreno 80 5\n", strlen("UNIVERSO \"a\"\nPINTA tierra terreno 80 5\n"));
    const char* o = n++ % 5 ? "HABITANTE\nHABITANTE nuevo\nHABITANTE\nHABITANTE\nHABITANTE\nHABITANTE\nHABITANTE\nHABITANTE\nIDEA torre alto\n" : "QUITA habitante\nHABITANTE\n";
    m.encolar(o, strlen(o));
    m.tick();
    if (n % 400 == 0) for (int k = 0; k < 600; k++) { if (k % 60 == 0) m.toque(100 + k / 5, 60 + k / 6, true); m.tick(); }
  }
  fin = true; pinta.join(); printf("ok %d\n", n);
}
