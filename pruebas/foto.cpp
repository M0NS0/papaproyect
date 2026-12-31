// Corre un universo sin pantalla y guarda fotogramas.
//   foto universo.gen salida ancho alto t1 t2 ...   (segundos)
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "../motor/src/motor.h"
using namespace demiurgo;
static Motor m;
int main(int c, char** v) {
  if (c < 6) return 1;
  std::string txt;
  FILE* f = fopen(v[1], "rb");
  if (!f) return perror(v[1]), 1;
  char b[4096];
  size_t n;
  while ((n = fread(b, 1, sizeof b, f)) > 0) txt.append(b, n);
  fclose(f);
  txt += "\n";
  const int w = atoi(v[3]), h = atoi(v[4]);
  if (!m.iniciar(w, h, 500, [](size_t n, bool) { return malloc(n); })) return 1;
  m.semilla(getenv("SEMILLA") ? atoi(getenv("SEMILLA")) : 1234);
  m.ponHora(21, 47, 0);
  m.redonda = getenv("REDONDA") != nullptr;  // textos lejos de las esquinas
  m.piensa(getenv("PIENSA") != nullptr);     // la chispa del borde
  m.compania = getenv("COMPANIA") != nullptr;  // que se pase quien vive aquí
  int dx = 0, dy = 0;
  float da = -1, db = -1;  // DEDO="x y desde hasta": el dedo apoyado ahí entre dos segundos
  if (const char* q = getenv("DEDO")) sscanf(q, "%d %d %f %f", &dx, &dy, &da, &db);
  size_t pos = 0;
  std::vector<u16> px(w * h);
  double fin = atof(v[c - 1]);
  int sig = 5;
  for (int k = 0; k <= (int)(fin * TPS + 0.5); k++) {
    if (pos < txt.size()) pos += m.encolar(txt.c_str() + pos, (int)(txt.size() - pos));
    if (sig < c && k >= (int)(atof(v[sig]) * TPS)) {
      for (int y = 0; y < h; y += 16) {
        // Una franja del tamaño justo, como en el chip: si el pintor se sale, el detector lo ve.
        const int filas = y + 16 > h ? h - y : 16;
        u16* franja = (u16*)malloc(filas * w * 2);
        m.pintar(y, filas, franja, false);
        memcpy(px.data() + y * w, franja, filas * w * 2);
        free(franja);
      }
      char nom[512];
      snprintf(nom, sizeof nom, "%s_%s.ppm", v[2], v[sig]);
      FILE* o = fopen(nom, "wb");
      fprintf(o, "P6\n%d %d\n255\n", w, h);
      for (u16 p : px) {
        const int r = p >> 11, g = p >> 5 & 63, b2 = p & 31;
        fputc(r << 3 | r >> 2, o), fputc(g << 2 | g >> 4, o), fputc(b2 << 3 | b2 >> 2, o);
      }
      fclose(o);
      sig++;
    }
    if (da >= 0 && k >= da * TPS && k <= db * TPS) m.toque(dx, dy, k < db * TPS);
    m.tick();
    Evento e;
    while (m.siguienteEvento(e))
      if (e.tipo == E_ERROR) printf("  [%.1fs] ERROR %s\n", k / 32.0, e.texto);
  }
  const Signos& s = m.signos();
  printf("  memoria=%d KB  cambio=%.1f variedad=%.0f calor=%.0f vivos=%d particulas=%d |", m.memoria() / 1024, s.cambio, s.variedad, s.calor, s.vivos, m.nParticulas());
  for (int i = 0; i < MAX_ELEM; i++)
    if (m.nombreElem(i) && s.pct[i] > 0.01f) printf(" %s=%.1f%%", m.nombreElem(i), s.pct[i]);
  for (int i = 0; i < MAX_ESP; i++)
    if (m.nombreEsp(i)) printf(" %s:%d", m.nombreEsp(i), (int)s.pct[16 + i]);
  printf("\n");
}
