// Pruebas del motor sin pantalla ni placa.
//   pruebas todo | fisica | genesis | tolera | vivo [parte partes]
//   pruebas universos <ficheros...>
//   pruebas bombardeo <semilla> <segundos> [universos...]
// Se compilan con detectores de memoria y de comportamiento indefinido (pruebas/correr.sh).
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
#include "../motor/src/instinto.h"
using namespace demiurgo;

static int hechas = 0, fallos = 0;
static const char* actual = "";

struct Mundo {
  Motor* m;
  std::vector<std::string> errores, eventos;
  std::vector<void*> memoria;
  static std::vector<void*>* reserva_;
  static void* pide(size_t n, bool) {
    void* p = malloc(n);
    reserva_->push_back(p);
    return p;
  }
  Mundo(int w = 160, int h = 120, int part = 300, u32 semilla = 7) {
    m = new Motor;
    reserva_ = &memoria;
    if (!m->iniciar(w, h, part, pide)) abort();
    m->semilla(semilla);
    m->ponHora(21, 47, 0);
  }
  ~Mundo() {
    for (void* p : memoria) free(p);
    delete m;
  }
  void recoge() {
    Evento e;
    while (m->siguienteEvento(e)) {
      if (e.tipo == E_ERROR) errores.push_back(e.texto);
      else eventos.push_back(std::string(1, (char)('0' + e.tipo)) + e.texto);
    }
  }
  Mundo& di(const char* s) {  // varias líneas, ejecutadas ya
    std::string l;
    for (const char* p = s;; p++) {
      if (*p && *p != '\n') {
        l += *p;
        continue;
      }
      if (!l.empty()) m->linea(l.c_str()), recoge();
      l.clear();
      if (!*p) break;
    }
    return *this;
  }
  Mundo& pasa(float seg) {
    for (int k = 0; k < (int)(seg * TPS + 0.5f); k++) m->tick(), recoge();
    return *this;
  }
  // Pinta un fotograma en franjas del tamaño justo, como hará la pantalla.
  Mundo& pinta(int filas = 16) {
    const int w = m->ancho(), h = m->alto();
    for (int y = 0; y < h; y += filas) {
      const int n = y + filas > h ? h - y : filas;
      u16* f = (u16*)malloc(n * w * 2);
      m->pintar(y, n, f, true);
      free(f);
    }
    return *this;
  }
  int cuenta(const char* e) {
    const int id = m->buscaElem(e, (int)strlen(e));
    int n = 0;
    if (id > 0)
      for (int y = 0; y < m->alto(); y++)
        for (int x = 0; x < m->ancho(); x++) n += (m->atomo(x, y) >> 4) == id;
    return n;
  }
  float mediaEn(const char* e, bool x_) {  // posición media, en % de la pantalla
    const int id = m->buscaElem(e, (int)strlen(e));
    double s = 0;
    int n = 0;
    for (int y = 0; y < m->alto(); y++)
      for (int x = 0; x < m->ancho(); x++)
        if ((m->atomo(x, y) >> 4) == id) s += x_ ? x * 100.0 / m->ancho() : y * 100.0 / m->alto(), n++;
    return n ? (float)(s / n) : -1;
  }
  int seres(const char* s) {
    const int k = m->buscaEsp(s, (int)strlen(s));
    pasa(1.05f);  // los signos se refrescan cada segundo
    return k < 0 ? 0 : (int)m->signos().pct[MAX_ELEM + k];
  }
  bool hay(const char* parte) {
    for (auto& e : eventos)
      if (e.find(parte) != std::string::npos) return true;
    return false;
  }
};
std::vector<void*>* Mundo::reserva_ = nullptr;

static void comprueba(bool ok, const char* que, const std::string& dato = "") {
  hechas++;
  if (ok) return;
  fallos++;
  printf("  FALLA [%s] %s %s\n", actual, que, dato.c_str());
}
static std::string dato() { return ""; }
template <class T> static std::string dato(const T& v) { return v; }
#define VER(c, ...) comprueba((c), #c, dato(__VA_ARGS__))
static std::string N(double v) {
  char b[32];
  snprintf(b, sizeof b, "(%.2f)", v);
  return b;
}
static void sinErrores(Mundo& w) {
  std::string s;
  for (auto& e : w.errores) s += "\n      " + e;
  comprueba(w.errores.empty(), "sin errores", s);
}
struct Caso {
  const char* nombre;
  std::function<void()> f;
};

// ================================================================ física
static const char* ORILLAS = "UNIVERSO \"\"\nELEMENTO orilla solido\nPINTA orilla rect 0 74 22 100\nPINTA orilla rect 78 74 100 100\n";
static const char* HOGAR = "UNIVERSO \"\"\nPINTA tierra terreno 85 7\nHABITANTE\n";
static const char* DIEZ = "PIEZAS 10 largo=6,8,6,4,6,8,6,8,6,6\nAPRENDE puente\n";
static bool seQueja(Mundo& w, const char* parte) {
  for (auto& e : w.errores)
    if (e.find(parte) != std::string::npos) return true;
  return false;
}
static bool hastaCerrar(Mundo& w, int seg) {
  for (int k = 0; k < seg * TPS && !w.m->aprendiz().cerrado; k++) w.pasa(1.0f / TPS);
  return w.m->aprendiz().cerrado;
}
static std::vector<Caso> FISICA = {
    {"el aprendiz fracasa, aprende y cierra el puente", [] {
       int primero = 0, luego = 0;
       for (int s = 1; s <= 6; s++) {
         Mundo w(320, 240);
         w.m->semilla(s * 7919);
         w.di((std::string(ORILLAS) + DIEZ).c_str());
         sinErrores(w);
         VER(hastaCerrar(w, 400), N(s));
         const Aprendiz& a = w.m->aprendiz();
         VER(a.puestas == 10, N(a.puestas));
         VER(a.epoca >= 2 && a.fallos >= 8, N(a.fallos));  // la primera vez no sabe nada
         VER(absf(a.cree - a.desvio) < 0.35f, N(a.cree - a.desvio));
         float punta = 0;  // de orilla a orilla, sin huecos arriba
         for (int k = 0; k < 10; k++) VER(w.m->unaPieza(k).estado == P_PUESTA), punta += w.m->unaPieza(k).largo;
         VER(a.punta[0] + a.punta[1] == a.ancho);
         primero += a.fallos;
         const int antes = a.fallos;
         w.pasa(2);
         VER(w.m->signos().pct[MAX_ELEM + MAX_ESP + 4] == 1);
         w.di("APRENDE puente");  // lo rehace sabiendo
         VER(!a.cerrado);
         VER(hastaCerrar(w, 400), N(s));
         luego += a.fallos - antes;
       }
       VER(luego * 2 < primero, N(primero) + N(luego));
     }},
    {"quien vive aquí construye, no se queja y no agota las materias", [] {
       for (int s = 1; s <= 3; s++) {
         Mundo w(s == 3 ? 97 : 160, s == 3 ? 61 : 120, 200, s * 31);
         w.di(HOGAR);
         int menos = 15;
         for (int k = 0; k < 14; k++) {
           w.pasa(30).pinta();
           int libres = 0;
           for (int i = 1; i < MAX_ELEM; i++) libres += !w.m->nombreElem(i);
           menos = menor(menos, libres);
           if (k == 5) w.di("IDEA mundo");
         }
         const Recuerdos& r = w.m->recuerdos();
         sinErrores(w);
         VER(r.obras >= 2, N(r.obras));
         VER(w.m->signos().pct[MAX_ELEM + MAX_ESP + 7] == r.obras);
         VER(largo(r.nombre) >= 4);
       }
     }},
    {"si le rompes algo se enfada y se fía menos; si le regalas oro, al revés", [] {
       int mas = 0, menos = 0, rabia = 0;
       for (int s = 1; s <= 4; s++) {
         Mundo w(160, 120, 200, s * 977);
         w.di(HOGAR);
         const Habitante& a = w.m->habitante();
         const Casa* z = nullptr;
         for (int k = 0; k < 90 * TPS && !z; k++) {
           w.m->tick();
           for (const Casa& c : a.casa)
             if (c.viva) z = &c;
         }
         VER(z);
         if (!z) continue;
         w.pasa(5);
         const float antes = a.confianza;
         for (int k = 0; k < TPS; k++) w.m->toque(80, 6, true), w.m->tick();
         w.m->toque(80, 6, false);
         w.pasa(0.1f);
         mas += a.confianza > antes;
         w.pasa(20);
         const float luego = a.confianza;
         int x = 0, y = 0;  // donde haya pared: puede tener arcos y ventanas
         for (int v = 0; v < 3000 && !x; v++) {
           const int i = z->x + v % (z->idea.ancho * a.lado), j = z->base - 4 - v / (z->idea.ancho * a.lado);
           if (i > 6 && i < 154 && j > 12 && w.m->tipoElem(w.m->atomo(i, j) >> 4) == SOLIDO && w.m->atomo(i, j) > 15) x = i, y = j;
         }
         VER(x);
         for (int k = 0; k < 2 * TPS; k++) w.m->toque(x, y - (k & 7), true), w.m->tick();
         w.m->toque(x, y, false);
         w.pasa(0.1f);
         menos += a.confianza < luego;
         rabia += a.rabia > 0.2f;
       }
       VER(mas == 4, N(mas));
       VER(menos == 4, N(menos));
       VER(rabia == 4, N(rabia));
     }},
    {"se acuerda de todo aunque cambie el mundo o se apague", [] {
       Mundo w, otra;
       w.di(HOGAR).pasa(60);
       const Recuerdos r = w.m->recuerdos();
       w.di("UNIVERSO \"otro\"").pasa(3);
       VER(!w.m->habitado());
       w.di(HOGAR).pasa(2);
       VER(w.m->habitado());
       VER(!strcmp(w.m->recuerdos().nombre, r.nombre), r.nombre);
       VER(otra.m->recuerda(&r, sizeof r));
       otra.di(HOGAR).pasa(1);
       const Recuerdos& q = otra.m->recuerdos();
       VER(!strcmp(q.nombre, r.nombre) && q.obras == r.obras && q.tono == r.tono);
       int d = 0;
       for (int k = 0; k < N_RASGO; k++) d += abs(q.propio[k] - r.propio[k]);
       VER(d <= N_RASGO, N(d));
       Recuerdos roto;
       memset(&roto, 0xEE, sizeof roto);
       roto.version = VERSION_RECUERDOS;
       VER(otra.m->recuerda(&roto, sizeof roto));
       otra.di(HOGAR).pasa(90).pinta();
       sinErrores(otra);
       Azar z;
       z.semilla(4);
       for (int v = 0; v < 8; v++) {  // y cualquier basura que hubiera en la flash
         u8 b[sizeof(Recuerdos)];
         for (u8& q : b) q = (u8)z.hasta(256);
         b[0] = VERSION_RECUERDOS;
         Mundo rara(97, 61, 60, v + 1);
         rara.m->recuerda(b, sizeof b);
         rara.di("UNIVERSO \"\"\nHABITANTE").pasa(40).pinta();
         sinErrores(rara);
       }
       otra.di("HABITANTE nuevo nombre=\"Lumi\"");
       VER(!strcmp(otra.m->recuerdos().nombre, "Lumi"));
       VER(otra.m->recuerdos().obras == 0);
     }},
    {"una idea pesa, pero no manda", [] {
       int con = 0, sin = 0;
       for (int s = 1; s <= 24; s++)
         for (int v = 0; v < 2; v++) {
           Mundo w(97, 61, 60, s * 53);
           w.di(HOGAR);
           if (v) w.di("IDEA piramide");
           const Habitante& a = w.m->habitante();
           for (int k = 0; k < 60 * TPS && !(a.proyecto == P_LEVANTA && a.fase == 1); k++) w.m->tick();
           (v ? con : sin) += a.idea.cuerpo == 1;
         }
       VER(con > sin + 4, N(con) + N(sin));
       VER(con < 24, N(con));
       Mundo w;
       w.di("UNIVERSO \"\"\nIDEA castillo");
       VER(seQueja(w, "no vive nadie"));
       w.di(HOGAR).di("IDEA patata");
       VER(seQueja(w, "no conozco esa idea"));
       char b[400];
       VER(w.m->cuentaHabitante(b, sizeof b) < 360 && strstr(b, "hace="), b);
       VER(w.m->cuentaHabitante(b, 20) == 19);
       w.di("QUITA habitante").pasa(1);
       VER(!w.m->habitado());
     }},
    {"cada figura de TRAZA deja algo pintado, y se puede pedir de cualquier manera", [] {
       std::string f;
       for (const char* s = FIGURAS;; s++) {
         if (*s && *s != ',' && *s != '/') {
           f += *s;
           continue;
         }
         if (f != "mano" && f != "tuya") {
           Mundo w(160, 120, 200, 5);
           w.di(("UNIVERSO \"\"\nELEMENTO tinta solido\nELEMENTO otra solido\nTRAZA tinta,otra " + f + " 50 50 40").c_str()).pasa(25).pinta();
           sinErrores(w);
           VER(w.cuenta("tinta") + w.cuenta("otra") > 60, f + N(w.cuenta("tinta")));
           Mundo z(97, 61, 60, 5);
           z.di(("UNIVERSO \"\"\nTRAZA oro " + f + " -30 140 90 sim=9 doble grosor=9 n=300 por=ruido variante=40\nPAUSA 2\nTRAZA vacio " + f + " sobre=oro").c_str()).pasa(20).pinta();
           sinErrores(z);
         }
         f.clear();
         if (!*s) break;
       }
       Mundo w;
       w.di("UNIVERSO \"\"\nTRAZA oro patata");
       VER(!w.errores.empty());
     }},
    {"AUTOMATA cumple sus reglas y para cuando se le dice", [] {
       Mundo w(64, 48, 60);
       w.di("UNIVERSO \"\"\nELEMENTO celda solido\nPINTA celda rect 40 50 45 50\nAUTOMATA celda B3/S23 lado=1 cada=4").pasa(6).pinta();
       const int n = w.cuenta("celda");
       VER(n > 0 && n < 400, N(n));
       w.di("AUTOMATA no").pasa(1);
       const int q = w.cuenta("celda");
       w.pasa(2);
       VER(w.cuenta("celda") == q);
       w.di("AUTOMATA celda rnd(18,254) lado=2").pasa(3);
       sinErrores(w);
       w.di("AUTOMATA celda B9");
       w.di("AUTOMATA celda zanahoria");
       VER(seQueja(w, "B3/S23"));
     }},
    {"INVENTA hace siempre lo mismo con la misma semilla, y otra cosa con otra", [] {
       auto suma = [](const char* que, int s) {
         Mundo w(160, 120, 200, 1);
         w.di((std::string("INVENTA ") + que + " semilla=" + std::to_string(s)).c_str()).pasa(14);
         sinErrores(w);
         u32 h = 7;
         for (int y = 0; y < 120; y++)
           for (int x = 0; x < 160; x++) h = h * 31 + (w.m->atomo(x, y) >> 4);
         return h;
       };
       int distintas = 0;
       for (const char* q : {"arte", "minimundo", "casa", "alquimia", "sueno", "volcan"}) {
         VER(suma(q, 5) == suma(q, 5), q);
         distintas += suma(q, 5) != suma(q, 6);
       }
       VER(distintas == 6, N(distintas));
     }},
    {"no hay dos vidas iguales, ni dos mundos seguidos que se repitan", [] {
       std::vector<std::string> vidas;
       int mundos = 0, clases = 0;
       for (int s = 1; s <= 6; s++) {
         Mundo w(97, 61, 80, s * 7919);
         w.di("UNIVERSO \"\"\nHABITANTE");
         const Habitante& a = w.m->habitante();
         std::string vida;
         std::vector<int> vistos;
         int antes = -1;
         for (int k = 0; k < 400; k++) {
           w.pasa(1);
           if (a.r.mundos == antes) continue;
           antes = a.r.mundos;
           const int m = a.r.visto[(a.r.iVisto + MAX_VISTO - 1) % MAX_VISTO];
           VER(m > 0);
           for (int q : vistos) VER(q != m, N(m));
           vistos.push_back(m);
           vida += std::to_string(m) + ",";
           clases |= 1 << a.clase;
           mundos++;
         }
         w.pinta();
         sinErrores(w);
         for (auto& v : vidas) VER(v != vida, v);
         vidas.push_back(vida);
       }
       VER(mundos >= 12, N(mundos));
       VER(__builtin_popcount(clases) >= 3, N(clases));
     }},
    {"a veces no está; el mundo sigue, y si lo llamas puede que vuelva", [] {
       int idas = 0, llamado = 0, solo = 0;
       for (int s = 1; s <= 6; s++) {
         Mundo w(97, 61, 80, s * 131);
         w.di("UNIVERSO \"\"\nHABITANTE").pasa(20);
         w.di("IDEA vete vete vete");
         const Habitante& a = w.m->habitante();
         for (int k = 0; k < 40 * TPS && !a.fuera; k++) w.m->tick();
         if (!a.fuera) continue;
         idas++;
         w.pinta();
         const bool tocar = s & 1;
         float t = 0;
         for (; t < 300 && a.fuera; t += 1) {
           if (tocar) w.m->toque(30 + (int)t % 40, 30, true);
           w.pasa(0.1f);
           if (tocar) w.m->toque(30, 30, false);
           w.pasa(0.9f).pinta();
         }
         VER(!a.fuera, N(t));
         (tocar ? llamado : solo) += (int)t;
         sinErrores(w);
       }
       VER(idas >= 4, N(idas));
       VER(llamado < solo, N(llamado) + N(solo));
     }},
    {"juega al escondite, y se le encuentra donde está", [] {
       int jugadas = 0;
       for (int s = 1; s <= 6; s++) {
         Mundo w(160, 120, 80, s * 41);
         w.di("UNIVERSO \"\"\nHABITANTE").pasa(25);
         w.di("IDEA escondete escondete escondete");
         const Habitante& a = w.m->habitante();
         for (int k = 0; k < 40 * TPS && !(a.proyecto == P_ESCONDE && a.fase == 1); k++) w.m->tick();
         if (a.proyecto != P_ESCONDE) continue;
         jugadas++;
         w.pinta();
         const float fe = a.confianza;
         w.m->toque((int)a.x, (int)a.y, true);
         w.pasa(0.1f);
         w.m->toque((int)a.x, (int)a.y, false);
         w.pasa(0.2f);
         VER(a.fase == 3 && a.confianza > fe, a.voz + N(a.fase) + N(fe) + N(a.confianza));
         w.pasa(3);
         VER(a.visibleMeta == 1);
       }
       VER(jugadas >= 3, N(jugadas));
     }},
    {"se guarda lo que dibujas con el dedo y lo usa", [] {
       int usos = 0;
       for (int s = 1; s <= 4; s++) {
         Mundo w(160, 120, 80, s * 613);
         w.di("UNIVERSO \"\"\nHABITANTE").pasa(30);
         const Habitante& a = w.m->habitante();
         for (int k = 0; k <= 90; k++) w.m->toque(80 + (int)(40 * cosf(k * 0.0698f)), 60 + (int)(30 * sinf(k * 0.0698f)), true), w.m->tick();
         w.m->toque(120, 60, false);
         w.pasa(0.1f);
         const int n = a.r.nTrazo;
         VER(n > 12 && n <= MAX_TRAZO, N(n));
         int x = 0;
         for (int k = 0; k < n; k++) x = mayor(x, abs(a.r.trazo[k][0]));
         VER(x > 90, N(x));
         VER(abs(a.r.trazo[0][0] - a.r.trazo[n - 1][0]) < 25);  // la vuelta se cierra
         bool uso = false;
         for (int k = 0; k < 200 * TPS && !uso; k++) w.m->tick(), uso = !strcmp(w.m->nombreHecho(), "tutrazo");
         usos += uso;
         w.pasa(5).pinta();
         w.recoge();
         sinErrores(w);
       }
       VER(usos >= 3, N(usos));
     }},
    {"quien se guardó con la versión anterior sigue siendo el mismo", [] {
       Mundo w, otra;
       w.di(HOGAR).pasa(60);
       Recuerdos r = w.m->recuerdos();
       r.version = 1;
       r.obras = 77;
       VER(!otra.m->recuerda(&r, sizeof r));  // con ese tamaño no puede ser de la 1
       VER(!otra.m->recuerda(&r, 40));
       VER(!otra.m->recuerda(&r, 0));
       VER(otra.m->recuerda(&r, RECUERDOS_1));
       otra.di(HOGAR).pasa(3);
       const Recuerdos& q = otra.m->recuerdos();
       VER(!strcmp(q.nombre, r.nombre) && q.obras == 77 && q.tono == r.tono && q.version == VERSION_RECUERDOS);
       VER(q.forma[O_OJOS] >= 1);
       VER(RECUERDOS_1 == 126);  // lo que ya hay guardado en las placas
     }},
    {"lo que llega de fuera no espera a que acabe de imaginar", [] {
       int medias = 0;
       for (int s = 1; s <= 12; s++) {
         Mundo w(160, 120, 200, s * 37);
         w.di("UNIVERSO \"\"\nHABITANTE").pasa(0.5f + s * 0.4f);
         const Inventor& v = w.m->invento();
         medias += v.vivo;
         const char* t = "UNIVERSO \"Mío\"\nELEMENTO sal polvo\nPINTA sal rect 0 85 100 100\n";
         w.m->encolar(t, (int)strlen(t));
         w.pasa(3);
         VER(!strcmp(w.m->nombreUniverso(), "Mío") && w.cuenta("sal") > 1000, N(w.cuenta("sal")));
         sinErrores(w);
       }
       VER(medias >= 4, N(medias));
       Mundo w(160, 120, 200, 5);  // y lo que se pide seguido va por orden
       const char* t = "UNIVERSO \"\"\nINVENTA volcan\nPINTA vacio rect 0 0 100 100\n";
       w.m->encolar(t, (int)strlen(t));
       w.pasa(1);
       VER(w.m->invento().vivo);
       for (int k = 0; k < 60 * TPS && w.m->invento().vivo; k++) w.m->tick();
       VER(!w.m->invento().vivo);
     }},
    {"el dedo quieto da un corazón, uno por vez, y mientras tanto no vierte", [] {
       Mundo w(160, 120, 200, 3);
       w.di("UNIVERSO \"\"\nPINTA roca rect 0 60 100 100\nDEDO agua r=4");
       auto toca = [&](int x, int y, float seg, int tiembla = 0) {
         for (int k = 0; k < seg * TPS; k++) w.m->toque(x + (k & 1 ? tiembla : 0), y, true), w.pasa(1.0f / TPS).pinta();
         w.m->toque(x, y, false);
         w.pasa(1.0f / TPS);
       };
       auto corazones = [&] {
         int n = 0;
         for (auto& e : w.eventos) n += e[0] == '0' + E_GUSTA;
         return n;
       };
       toca(80, 90, 1.8f);
       VER(corazones() == 0);
       toca(80, 90, 6, 3);  // un cristal que tiembla, y aunque se deje mucho rato
       VER(corazones() == 1, N(corazones()));
       VER(w.hay("50 75 roca"), w.eventos.empty() ? "" : w.eventos.back());
       VER(w.m->corazon() == 0);
       toca(80, 30, 2.3f);
       VER(corazones() == 2 && w.m->corazon() > 0);
       w.pasa(2).pinta();
       const int agua = w.cuenta("agua");
       VER(agua > 100, N(agua));
       w.di("QUITA todo");
       for (int k = 0; k < 4 * TPS; k++) w.m->toque(20 + k % 60 * 2, 20, true), w.pasa(1.0f / TPS);  // en marcha vierte sin parar y no da nada
       w.m->toque(80, 20, false);
       VER(corazones() == 2 && w.cuenta("agua") > 600, N(w.cuenta("agua")));
       sinErrores(w);
       w.di("PREGUNTA \"¿Sigo?\" \"Sí\" \"No\"");  // contestar no es dar un corazón
       w.m->toque(30, 110, true), w.pasa(1);
       w.m->toque(30, 110, false), w.pasa(1);
       VER(w.hay("|¿Sigo?") && corazones() == 2);
     }},
    {"a quien vive aquí, un corazón le dice por dónde seguir", [] {
       int mas = 0, clase = 0;
       for (int s = 1; s <= 4; s++) {
         Mundo w(160, 120, 200, s * 97);
         w.di("UNIVERSO \"\"\nHABITANTE").pasa(45);
         const Habitante& a = w.m->habitante();
         if (a.clase >= N_CLASES || a.fuera) continue;
         const int c = a.clase, antes = a.r.clase[c];
         const float fe = a.confianza;
         for (int k = 0; k < 2.3f * TPS; k++) w.m->toque(20, 20, true), w.pasa(1.0f / TPS);
         w.m->toque(20, 20, false);
         w.pasa(0.1f);
         mas += a.confianza > fe;
         clase += a.r.clase[c] > antes || a.r.clase[c] == 80;
         sinErrores(w);
       }
       VER(mas >= 3 && clase == mas, N(mas) + N(clase));
     }},
    {"de visita no toca nada: ni materias nuevas, ni leyes, ni el dedo", [] {
       int vienen = 0, haceres = 0;
       for (int s = 1; s <= 6; s++) {
         Mundo w(160, 120, 200, s * 53);
         w.m->compania = true;
         w.di("UNIVERSO \"Playa\"\nCIELO #103050 #205070 #306090\nELEMENTO muro solido\nPINTA muro rect 0 80 100 100\nPINTA arena rect 0 60 60 80\nPINTA agua rect 60 70 100 80\nCRIATURA pez en=agua\nNACE pez 5 80 75\nDEDO arena r=3\nCADA 9 PINTA arena circulo 20 10 3");
         sinErrores(w);
         const Habitante& a = w.m->habitante();
         const int muro = w.cuenta("muro"), agua = w.cuenta("agua") + w.cuenta("vapor") + w.cuenta("hielo");
         int materias = 0, desde = -1;
         for (int i = 1; i < MAX_ELEM; i++) materias += w.m->nombreElem(i) != nullptr;
         u32 hizo = 0;
         for (int k = 0; k < 240; k++) {
           w.pasa(1).pinta();
           if (w.m->habitado() && desde < 0) desde = k;
           if (a.vivo) hizo |= 1u << a.proyecto;
         }
         sinErrores(w);
         VER(desde > 3 && desde < 40, N(desde));
         vienen += desde > 0;
         haceres += __builtin_popcount(hizo);
         VER(a.invitado && a.r.mundos == 0 && a.r.obras == 0);
         int luego = 0;
         for (int i = 1; i < MAX_ELEM; i++) luego += w.m->nombreElem(i) != nullptr;
         VER(luego == materias, N(materias) + N(luego));
         VER(w.cuenta("muro") == muro);
         VER(abs(w.cuenta("agua") + w.cuenta("vapor") + w.cuenta("hielo") - agua) < 30, N(agua) + N(w.cuenta("agua")));  // lleva algo en la mano
         VER(!strcmp(w.m->nombreUniverso(), "Playa"));
         w.di("QUITA habitante").pasa(60);
         VER(!w.m->habitado());
         const int arena = w.cuenta("arena");
         for (int k = 0; k < TPS / 2; k++) w.m->toque(100, 20, true), w.m->tick();  // el dedo sigue echando arena
         w.m->toque(100, 20, false);
         VER(w.cuenta("arena") > arena + 20);
         w.di("UNIVERSO \"Otro\"\nCIELO #000000").pasa(60);
         VER(w.m->habitado());
         w.di("HABITANTE").pasa(30);  // y si se lo dan, es su casa
         VER(!a.invitado && a.clase < N_CLASES);
         sinErrores(w);
       }
       VER(vienen == 6);
       VER(haceres >= 24, N(haceres));
     }},
    {"hace lo que le dice quien lo dirige", [] {
       Mundo w(320, 240, 200, 5);
       w.di("UNIVERSO \"Obra\"\nPINTA arena rect 0 80 100 100\nCRIATURA pajaro en=vacio\nNACE pajaro 3 70 30\nHABITANTE invitado").pasa(3);
       const Habitante& a = w.m->habitante();
       w.di("HABITANTE ve 25 40\nHABITANTE mira 90 10\nHABITANTE dice \"Desde aquí.\"").pasa(6);
       VER(absf(a.x - 80) < 12 && absf(a.y - 96) < 12, N(a.x) + N(a.y));
       VER(a.mx == 288 && a.my == 24 && a.ojoX > 270, N(a.ojoX));
       w.di("HABITANTE dice \"Hola, {2+3}.\"");
       VER(!strcmp(a.voz, "Hola, 5."), a.voz);
       const int arena = w.cuenta("arena");
       w.di("HABITANTE coge arena").pasa(9);
       VER(a.nLleva == 16 && w.cuenta("arena") == arena - 16, N(a.nLleva) + N(arena - w.cuenta("arena")));
       w.di("HABITANTE ve 80 30").pasa(7);
       VER(a.nLleva == 16 && absf(a.x - 256) < 14, N(a.x));
       w.di("HABITANTE suelta").pasa(6);
       VER(a.nLleva == 0 && w.cuenta("arena") == arena, N(w.cuenta("arena") - arena));
       w.di("HABITANTE siente rabia");
       VER(a.rabia > 0.9f);
       w.di("HABITANTE siente alegria\nHABITANTE posa 30").pasa(8);
       VER(a.animo > 0.6f && a.rabia < 0.1f && absf(a.y - 184) < 14, N(a.y));
       w.di("HABITANTE sigue pajaro").pasa(1);
       VER(a.proyecto == V_SIGUE);
       w.di("HABITANTE baila").pasa(1);
       VER(a.proyecto == V_BAILA);
       w.di("HABITANTE escondete").pasa(6).pinta();
       VER(a.visibleMeta == 0);
       w.di("HABITANTE vete").pasa(12);
       VER(a.fuera);
       w.di("HABITANTE ve 50 50").pasa(5);
       VER(!a.fuera && a.visibleMeta == 1);
       w.pasa(30).pinta();  // y luego sigue a lo suyo
       VER(a.proyecto != V_GUION);
       sinErrores(w);
       w.di("HABITANTE patata\nHABITANTE coge patata\nHABITANTE siente\nHABITANTE sigue arena");
       VER(w.errores.size() == 4, N(w.errores.size()));
     }},
    {"si la placa no llega, aligera el mundo", [] {
       Mundo w(160, 120, 200, 3);
       w.di("UNIVERSO \"\"\nHABITANTE").pasa(30);
       w.di("EMISOR agua 50 0 ritmo=200\nEMISOR humo 20 90 ritmo=200");
       w.m->holgura = 0.5f;
       w.pasa(25);
       w.m->holgura = 1;
       const int agua = w.cuenta("agua") + w.cuenta("humo");
       w.pasa(4);
       VER(w.cuenta("agua") + w.cuenta("humo") <= agua + 60, N(agua) + N(w.cuenta("agua")));
       sinErrores(w);
     }},
    {"si le sugieres un mundo, casi siempre va", [] {
       int van = 0;
       for (int s = 1; s <= 12; s++) {
         Mundo w(97, 61, 60, s * 977);
         w.di("UNIVERSO \"\"\nHABITANTE").pasa(30);
         w.di("IDEA volcan");
         const Habitante& a = w.m->habitante();
         const int antes = a.r.mundos;
         for (int k = 0; k < 90 * TPS && a.r.mundos == antes; k++) w.m->tick();
         char b[400];
         w.pasa(1);
         w.m->cuentaHabitante(b, sizeof b);
         van += strstr(b, "mundo=volcan") != nullptr;
       }
       VER(van >= 6, N(van));
     }},
    {"las piezas no se quedan en el aire ni se salen", [] {
       Mundo w(320, 240);
       w.di((std::string(ORILLAS) + DIEZ).c_str());
       bool dentro = true, enFila = true;
       for (int k = 0; k < 200 * TPS; k++) {
         w.m->tick();
         const Aprendiz& a = w.m->aprendiz();
         for (int i = 0; i < 10; i++) {
           const Pieza& p = w.m->unaPieza(i);
           if (p.estado != P_VUELVE) dentro &= p.x > 0 && p.x < 320;
           if (p.estado == P_ESPERA && k > 5 * TPS) enFila &= p.y < 60;
         }
         if (a.cerrado) break;
       }
       VER(dentro);
       VER(enFila);
     }},
    {"piezas: lo que no puede ser se dice", [] {
       Mundo w(320, 240);
       w.di("UNIVERSO \"\"\nAPRENDE puente");
       VER(seQueja(w, "antes pon las PIEZAS"));
       w.di("PIEZAS 4\nAPRENDE puente");
       VER(seQueja(w, "no veo dos orillas"));
       w.di("PIEZAS 4 largo=99");
       VER(seQueja(w, "largo de 2 a 10"));
       w.di("APRENDE fuego");
       VER(seQueja(w, "solo sabe intentar un puente"));
       VER(w.m->piezas() == 4);
       w.di("QUITA piezas");
       VER(w.m->piezas() == 0);
       w.di("PIEZAS 4\nUNIVERSO \"otro\"").pasa(2);
       VER(w.m->piezas() == 0);
     }},
    {"el instinto respeta la obra", [] {
       Mundo w(320, 240);
       w.di((std::string(ORILLAS) + DIEZ).c_str());
       Instinto i;
       bool relevo = false;
       while (!w.m->aprendiz().cerrado && w.m->tiempo() < 400) {
         w.m->tick();
         relevo |= i.paso(*w.m);
       }
       VER(!relevo && i.actos == 0);
       i.paciencia = 900;  // y si se queda, vuelve a intentarlo él solo
       const float t = w.m->tiempo();
       while (w.m->aprendiz().cerrado && w.m->tiempo() < t + 200) w.m->tick(), i.paso(*w.m);
       VER(!w.m->aprendiz().cerrado && w.m->tiempo() > t + 80, N(w.m->tiempo() - t));
       VER(w.cuenta("orilla") > 5000);
     }},
    {"la arena cae y no se pierde", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA arena rect 20 0 80 40");
       const int n = w.cuenta("arena");
       w.pasa(12);
       VER(n > 3000);
       VER(w.cuenta("arena") == n, N(w.cuenta("arena")) + N(n));
       VER(w.mediaEn("arena", false) > 70, N(w.mediaEn("arena", false)));
       // el montón está en reposo: abajo del todo hay más que arriba
       int suelo = 0, medio = 0;
       for (int x = 0; x < 160; x++) suelo += w.m->atomo(x, 119) > 15, medio += w.m->atomo(x, 60) > 15;
       VER(suelo > medio, N(suelo) + N(medio));
       sinErrores(w);
     }},
    {"el agua se nivela y no se pierde", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA agua rect 0 20 30 100");
       const int n = w.cuenta("agua");
       w.pasa(30);
       VER(w.cuenta("agua") == n, N(w.cuenta("agua")) + N(n));
       int lo = 999, hi = 0;
       for (int x = 0; x < 160; x++) {
         int c = 0;
         for (int y = 0; y < 120; y++) c += w.m->atomo(x, y) > 15;
         lo = c < lo ? c : lo, hi = c > hi ? c : hi;
       }
       VER(hi - lo <= 4, N(lo) + N(hi));
     }},
    {"vasos comunicantes", [] {
       Mundo w;  // dos depósitos separados por un muro con un paso abajo
       w.di("UNIVERSO \"a\"\nPINTA roca rect 48 0 52 90\nPINTA agua rect 0 40 48 100").pasa(40);
       int izq = 0, der = 0;
       for (int y = 0; y < 120; y++) izq += w.m->atomo(40, y) > 15, der += w.m->atomo(120, y) > 15;
       VER(std::abs(izq - der) <= 4, N(izq) + N(der));
     }},
    {"el aceite flota y la arena se hunde", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA aceite rect 0 80 100 100\nPINTA agua rect 0 50 100 80\nPINTA arena rect 40 10 60 20");
       w.pasa(40);
       VER(w.mediaEn("aceite", false) < w.mediaEn("agua", false), N(w.mediaEn("aceite", false)) + N(w.mediaEn("agua", false)));
       VER(w.mediaEn("arena", false) > w.mediaEn("agua", false), N(w.mediaEn("arena", false)));
     }},
    {"el gas sube", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nELEMENTO aire2 gas d=3 c=#ffffff\nPINTA aire2 rect 30 70 70 90");
       const float a = w.mediaEn("aire2", false);
       const int n = w.cuenta("aire2");
       w.pasa(10);
       VER(w.mediaEn("aire2", false) < a - 25, N(a) + N(w.mediaEn("aire2", false)));
       VER(w.cuenta("aire2") == n);
     }},
    {"gravedad en cualquier dirección", [] {
       struct {
         const char* g;
         bool x;
         float lo, hi;
       } C[] = {{"arriba", false, 0, 25}, {"derecha", true, 75, 100}, {"izquierda", true, 0, 25}, {"abajo", false, 75, 100}, {"0", true, 75, 100}, {"270", false, 0, 25}};
       for (auto& c : C) {
         Mundo w;
         w.di((std::string("UNIVERSO \"a\"\nGRAVEDAD ") + c.g + "\nPINTA arena circulo 50 50 18").c_str()).pasa(12);
         const float v = w.mediaEn("arena", c.x);
         comprueba(v > c.lo && v < c.hi, c.g, N(v));
       }
       Mundo w;
       w.di("UNIVERSO \"a\"\nGRAVEDAD centro\nPINTA arena rect 0 0 100 12").pasa(20);
       VER(std::fabs(w.mediaEn("arena", true) - 50) < 8 && std::fabs(w.mediaEn("arena", false) - 50) < 14, N(w.mediaEn("arena", true)) + N(w.mediaEn("arena", false)));
       Mundo z;
       z.di("UNIVERSO \"a\"\nGRAVEDAD cero\nPINTA arena circulo 50 50 10").pasa(5);
       VER(std::fabs(z.mediaEn("arena", false) - 50) < 3);
     }},
    {"bordes: cerrado, abierto y sin fin", [] {
       Mundo a;
       a.di("UNIVERSO \"a\"\nBORDE abierto\nPINTA arena rect 20 20 80 60").pasa(12);
       VER(a.cuenta("arena") == 0, N(a.cuenta("arena")));
       Mundo b;
       b.di("UNIVERSO \"a\"\nBORDE envuelve\nPINTA arena rect 20 20 80 60");
       const int n = b.cuenta("arena");
       b.pasa(8);
       VER(b.cuenta("arena") == n, N(b.cuenta("arena")) + N(n));
     }},
    {"el agua se hiela, se funde y hierve", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nTEMPERATURA -25\nPINTA agua rect 0 60 100 100").pasa(25);
       VER(w.cuenta("hielo") > 100, N(w.cuenta("hielo")));
       w.di("TEMPERATURA 35").pasa(40);
       VER(w.cuenta("hielo") < 60, N(w.cuenta("hielo")));
       Mundo v;
       v.di("UNIVERSO \"a\"\nTEMPERATURA 190\nPINTA agua rect 0 80 100 100").pasa(20);
       VER(v.cuenta("vapor") > 50, N(v.cuenta("vapor")));
     }},
    {"un iceberg no hiela el mar, ni se funde sin calor", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA agua rect 0 50 100 100\nPINTA hielo circulo 50 50 15");
       const int n = w.cuenta("hielo");
       w.pasa(40);
       VER(w.cuenta("hielo") > n * 9 / 10 && w.cuenta("hielo") < n * 11 / 10, N(n) + N(w.cuenta("hielo")));
       w.di("TEMPERATURA 20").pasa(4);
       const int medio = w.cuenta("hielo");
       VER(medio < n && medio > n / 5, N(medio));  // se va fundiendo, no desaparece de golpe
       w.pasa(60);
       VER(w.cuenta("hielo") == 0, N(w.cuenta("hielo")));
     }},
    {"lava y agua hacen piedra y vapor", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA agua rect 0 60 100 100\nPINTA lava rect 30 30 70 50").pasa(8);
       VER(w.cuenta("piedra") > 50, N(w.cuenta("piedra")));
       VER(w.cuenta("vapor") > 5, N(w.cuenta("vapor")));
     }},
    {"el fuego se come el bosque y se apaga", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA hojas rect 10 40 90 90\nPINTA fuego circulo 50 38 5");
       const int n = w.cuenta("hojas");
       w.pasa(25);
       VER(w.cuenta("hojas") < n / 4, N(w.cuenta("hojas")) + N(n));
       w.pasa(25);
       VER(w.cuenta("fuego") < 30, N(w.cuenta("fuego")));
     }},
    {"la madera arde despacio y deja ceniza", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA madera rect 20 50 80 90\nPINTA fuego rect 20 46 80 50");
       const int n = w.cuenta("madera");
       w.pasa(4);
       const int a = w.cuenta("madera");
       w.pasa(56);
       VER(a > n / 2, N(a) + N(n));
       VER(w.cuenta("madera") < n * 8 / 10, N(w.cuenta("madera")) + N(n));
       VER(w.cuenta("ceniza") > 20, N(w.cuenta("ceniza")));
     }},
    {"las ondas recorren el tejido", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA neurona todo\nEXCITA 50 50 6");
       auto encendidas = [&] {
         int n = 0;
         for (int y = 0; y < 120; y++)
           for (int x = 0; x < 160; x++) n += (w.m->atomo(x, y) & 15) > 11;
         return n;
       };
       w.pasa(0.4f);
       const int a = encendidas();
       w.pasa(0.6f);
       const int b = encendidas();
       VER(a > 20 && b > a, N(a) + N(b));  // el anillo crece
       int borde = 0;
       for (int k = 0; k < 40 && !borde; k++) {
         w.pasa(0.25f);
         for (int y = 0; y < 120; y++) borde += (w.m->atomo(3, y) & 15) > 11;
       }
       VER(borde > 0);  // y llega a la orilla
     }},
    {"una semilla brota y las plantas no lo llenan todo", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA tierra rect 0 80 100 100\nPINTA semilla puntos 60 0 60 100 78").pasa(30);
       VER(w.cuenta("planta") > 3, N(w.cuenta("planta")));
       VER(w.cuenta("planta") < 4000);
     }},
    {"la vida dura lo que se pide, junta o suelta", [] {
       // El interior homogéneo va por otro camino del motor: los dos deben envejecer igual.
       float medio[2];
       for (int k = 0; k < 2; k++) {
         Mundo w;
         w.di("UNIVERSO \"a\"\nELEMENTO flujo solido c=#ff0000 vida=6>resto\nELEMENTO resto solido c=#00ff00");
         w.di(k ? "PINTA flujo todo" : "PINTA flujo todo densidad=30");
         const int n = w.cuenta("flujo");
         float s = 0;
         while (w.cuenta("flujo") > n / 2 && s < 20) w.pasa(0.25f), s += 0.25f;
         medio[k] = s;
       }
       VER(medio[0] > 4 && medio[0] < 8, N(medio[0]));
       VER(std::fabs(medio[0] - medio[1]) < 0.9f, N(medio[0]) + N(medio[1]));
     }},
    {"reacciones: probabilidad, límite y dirección", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nELEMENTO moho solido c=#00ff00\nPINTA moho circulo 50 50 3\nREACCION moho+vacio=moho+moho 100").pasa(4);
       const int rapido = w.cuenta("moho");
       Mundo z;
       z.di("UNIVERSO \"a\"\nELEMENTO moho solido c=#00ff00\nPINTA moho circulo 50 50 3\nREACCION moho+vacio=moho+moho 10").pasa(4);
       const int lento = z.cuenta("moho");
       VER(rapido > lento * 3, N(rapido) + N(lento));
       Mundo r;  // con max=1 crecen ramas, no una mancha
       r.di("UNIVERSO \"a\"\nELEMENTO moho solido c=#00ff00\nPINTA moho circulo 50 50 1\nREACCION moho+vacio=moho+moho 100 max=1").pasa(12);
       const int ramas = r.cuenta("moho");
       VER(ramas > 100 && ramas < 160 * 120 * 7 / 10, N(ramas));
       Mundo d;  // solo hacia arriba
       d.di("UNIVERSO \"a\"\nELEMENTO moho solido c=#00ff00\nPINTA moho rect 0 80 100 82\nREACCION moho+vacio=moho+vacio 0\nREACCION moho+vacio=moho+moho 60 dir=arriba").pasa(6);
       int bajo = 0;
       for (int x = 0; x < 160; x++) bajo += w.m->atomo(x, 115) > 15 ? 0 : d.m->atomo(x, 115) > 15;
       VER(bajo == 0, N(bajo));
       VER(d.mediaEn("moho", false) < 70);
     }},
    {"caben fórmulas largas", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nCRIATURA iris 5 libre\nFIGURA iris \"0.26+0.07*sin(12*atan2(y-(ty-50)/120,x-(tx-50)/80)+t)-hypot(x-(tx-50)/80-0.04*sin(floor(t/3)*2.4),y-(ty-50)/120)\"");
       w.di("PINTA oro formula \"x+2+2+2+2+2+2+2+2+2+2+2+2+2+2+2+2>32\"").pasa(2);
       VER(w.errores.empty(), w.errores.empty() ? "" : w.errores[0]);
       VER(w.cuenta("oro") > 160 * 120 * 4 / 10 && w.cuenta("oro") < 160 * 120 * 6 / 10, N(w.cuenta("oro")));
     }},
    {"una pareja puede tener varios desenlaces", [] {
       const char* base = "UNIVERSO \"a\"\nELEMENTO moho solido c=#00ff00\nELEMENTO pared solido c=#ffffff\nELEMENTO uno solido c=#ff0000\nELEMENTO dos solido c=#0000ff\nPINTA pared todo\nPINTA moho puntos 4000 sobre=pared";
       Mundo w;  // sin «tambien», la última sustituye a la anterior
       w.di(base).di("REACCION moho+pared=uno+pared 50\nREACCION moho+pared=dos+pared 50").pasa(4);
       VER(w.cuenta("uno") == 0 && w.cuenta("dos") > 1500, N(w.cuenta("uno")) + N(w.cuenta("dos")));
       Mundo z;  // con «tambien» salen las dos, tantas como diga su probabilidad
       z.di(base).di("REACCION moho+pared=uno+pared 30\nREACCION moho+pared=dos+pared 10 tambien").pasa(8);
       const float parte = z.cuenta("uno") / (float)mayor(z.cuenta("dos"), 1);
       VER(parte > 2.3f && parte < 3.9f, N(z.cuenta("uno")) + N(z.cuenta("dos")));
       Mundo r;  // repetirla no la suma otra vez: la retoca. Y con 0 se quita
       r.di(base).di("REACCION moho+pared=uno+pared 30\nREACCION moho+pared=dos+pared 90 tambien\nREACCION moho+pared=dos+pared 0 tambien");
       for (int k = 0; k < 40; k++) r.di("REACCION moho+pared=dos+pared 0 tambien");
       r.pasa(6);
       VER(r.cuenta("dos") < 40 && r.cuenta("uno") > 1500, N(r.cuenta("uno")) + N(r.cuenta("dos")));
       Mundo t;  // un tallo que crece por la punta y acaba en flor
       t.di("UNIVERSO \"a\"\nELEMENTO tallo solido c=#00ff00\nELEMENTO flor solido c=#ff0000\nPINTA piedra rect 0 90 100 100\nPINTA tallo puntos 12 0 89 100 89")
           .di("REACCION tallo+vacio=tallo+tallo 40 max=1 dir=arriba\nREACCION tallo+vacio=tallo+flor 2 max=1 dir=arriba tambien").pasa(25);
       VER(t.cuenta("tallo") > 60 && t.cuenta("flor") >= 6, N(t.cuenta("tallo")) + N(t.cuenta("flor")));
       Mundo l;  // si no caben más, lo dice, y el universo siguiente empieza de cero
       l.di(base);
       for (int k = 0; k < 7; k++) l.di(("ELEMENTO e" + std::to_string(k) + " solido c=#123456").c_str());
       for (int k = 0; k < 7; k++) l.di(("REACCION moho+pared=e" + std::to_string(k) + "+pared 5 tambien").c_str());
       VER(l.errores.empty(), l.errores.empty() ? "" : l.errores[0]);
       for (int k = 0; k < 7; k++) l.di(("REACCION uno+dos=e" + std::to_string(k) + "+dos 5 tambien").c_str());
       VER(!l.errores.empty() && l.errores[0].find("demasiadas reacciones") != std::string::npos, N(l.errores.size()));
       l.errores.clear();
       l.di(base).pasa(1);
       for (int k = 0; k < 7; k++) l.di(("ELEMENTO e" + std::to_string(k) + " solido c=#123456").c_str());
       for (int k = 0; k < 7; k++) l.di(("REACCION moho+pared=e" + std::to_string(k) + "+pared 5 tambien").c_str());
       VER(l.errores.empty(), l.errores.empty() ? "" : l.errores[0]);
     }},
    {"un comodín repetido es un retoque", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nELEMENTO peste solido c=#00ff00\nPINTA piedra todo\nPINTA peste puntos 60 sobre=piedra\nREACCION peste+solido=peste+peste 0.02").pasa(4);
       const int antes = w.cuenta("peste");
       w.di("REACCION peste+solido=peste+peste 60").pasa(4);
       VER(w.cuenta("peste") > antes * 5, N(antes) + N(w.cuenta("peste")));
     }},
    {"comodines: el ácido disuelve sólidos", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nELEMENTO baba liquido c=#00ff00\nREACCION baba+solido=baba+vacio 20\nPINTA piedra rect 0 80 100 100\nPINTA baba rect 0 60 100 78");
       const int n = w.cuenta("piedra");
       w.pasa(15);
       VER(w.cuenta("piedra") < n * 7 / 10, N(w.cuenta("piedra")) + N(n));
     }},
    {"peces en el agua, ovejas en tierra, pájaros en el aire", [] {
       Mundo w(320, 240);
       w.di("UNIVERSO \"a\"\nPINTA tierra terreno 60 6\nPINTA agua rect 0 70 100 100 sobre=todo\nCRIATURA pez 12\nCRIATURA pajaro 8\nCRIATURA oveja 4").pasa(20);
       VER(w.seres("pez") == 12, N(w.seres("pez")));
       VER(w.seres("pajaro") == 8);
       VER(w.seres("oveja") == 4);
       sinErrores(w);
     }},
    {"el tiburón caza", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA agua todo\nCRIATURA pez 30\nCRIATURA tiburon 3 vel=40").pasa(40);
       VER(w.seres("pez") < 28, N(w.seres("pez")));
     }},
    {"mismo azar, mismo universo", [] {
       u32 h[2];
       for (int k = 0; k < 2; k++) {
         Mundo w(160, 120, 300, 99);
         w.di("UNIVERSO \"a\"\nPINTA tierra terreno 70 20\nPINTA lava circulo 50 30 10\nPINTA agua rect 0 80 100 100\nCRIATURA pez 8\nEMISOR humo 50 50 ritmo=30").pasa(10);
         u32 v = 0;
         for (int y = 0; y < 120; y++)
           for (int x = 0; x < 160; x++) v = v * 31 + w.m->atomo(x, y);
         h[k] = v;
       }
       VER(h[0] == h[1]);
     }},
    {"pantallas de todos los tamaños", [] {
       const int T[][2] = {{128, 64}, {128, 128}, {128, 160}, {135, 240}, {240, 135}, {240, 240}, {170, 320}, {172, 320}, {320, 170}, {240, 320}, {320, 240}, {480, 320}, {97, 61}, {33, 200}};
       for (auto& t : T) {
         Mundo w(t[0], t[1]);
         w.di("UNIVERSO \"tamaños\"\nCIELO #102040 #ffb080 estrellas=50\nPINTA tierra terreno 70 20\nPINTA lava circulo 50 80 10\nPINTA agua rect 0 85 100 100\nPINTA madera arbol 30 40\n"
              "CRIATURA pajaro 5\nCRIATURA pez 5\nEMISOR humo 50 50 ritmo=30\nDI \"¿Cabe este texto en una pantalla pequeña? Debería partirse en renglones.\"\nPREGUNTA \"¿Seguimos?\" \"Sí\" \"No\"\nTIEMBLA 5 2");
         for (int k = 0; k < 8; k++) w.pasa(0.4f).pinta(k & 1 ? 16 : 7);
         w.di("ESPEJO xy").pinta(16).di("ESPEJO y").pinta(5);
         sinErrores(w);
       }
     }},
};

// ================================================================ lenguaje
static std::vector<Caso> GENESIS = {
    {"UNIVERSO disuelve el anterior y teje el nuevo", [] {
       Mundo w;
       const char* s = "UNIVERSO \"Uno\"\nPINTA piedra todo\n";
       w.m->encolar(s, (int)strlen(s));
       w.pasa(6);
       VER(!strcmp(w.m->nombreUniverso(), "Uno"), w.m->nombreUniverso());
       VER(w.cuenta("piedra") == 160 * 120, N(w.cuenta("piedra")));
       s = "UNIVERSO \"Dos\"\nPINTA agua rect 0 50 100 100\n";
       w.m->encolar(s, (int)strlen(s));
       w.pasa(0.4f);
       VER(w.cuenta("piedra") > 0 && w.cuenta("piedra") < 160 * 120);  // a medio disolver
       w.pasa(6);
       VER(!strcmp(w.m->nombreUniverso(), "Dos"));
       VER(w.cuenta("piedra") == 0 && w.cuenta("agua") > 8000);
       VER(w.hay("Dos"));
       VER(!w.m->ocupado());
     }},
    {"formas de PINTA", [] {
       struct {
         const char* s;
         int lo, hi;
       } C[] = {{"PINTA roca todo", 19200, 19200},
                {"PINTA roca rect 25 25 75 75", 4500, 5100},
                {"PINTA roca circulo 50 50 25", 2600, 3050},
                {"PINTA roca elipse 50 50 40 20", 3300, 3900},
                {"PINTA roca anillo 50 50 30 5", 900, 1700},
                {"PINTA roca linea 0 0 100 100 2", 250, 700},
                {"PINTA roca poligono 50 10 90 90 10 90", 5000, 7000},
                {"PINTA roca triangulo 50 10 90 90 10 90", 5000, 7000},
                {"PINTA roca terreno 70 20 40 5", 3500, 8000},
                {"PINTA roca techo 20 20 40 5", 1500, 6000},
                {"PINTA roca manchas 8 6", 300, 3000},
                {"PINTA roca puntos 100", 70, 130},
                {"PINTA roca puntos 100 0 0 10 10", 50, 130},
                {"PINTA roca texto \"HOLA\" 50 50 30", 400, 3500},
                {"PINTA roca \"HOLA\" 50 50 30", 400, 3500},
                {"PINTA roca formula \"r<0.5\"", 2500, 3100},
                {"PINTA roca formula \"sin(x*9)>0\"", 6000, 13000},
                {"PINTA roca rect 0 0 100 100 densidad=50", 9000, 10200},
                {"PINTA circulo roca 50 50 25", 2600, 3050},
                {"PINTA roca circulo x=50 y=50 r=25", 2600, 3050},
                {"PINTA roca 25 25 75 75", 4500, 5100}};
       for (auto& c : C) {
         Mundo w;
         w.di("UNIVERSO \"a\"").di(c.s);
         const int n = w.cuenta("roca");
         comprueba(n >= c.lo && n <= c.hi, c.s, N(n));
         sinErrores(w);
       }
     }},
    {"PINTA sobre=, brotes y árboles", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA tierra rect 0 70 100 100\nPINTA hierba brotes 6 sobre=tierra");
       VER(w.cuenta("hierba") > 60, N(w.cuenta("hierba")));
       const int t = w.cuenta("tierra");
       for (const char* tipo : {"redondo", "pino", "palmera"}) w.di((std::string("PINTA madera arbol 50 40 tipo=") + tipo).c_str());
       VER(w.cuenta("madera") > 60 && w.cuenta("hojas") > 200, N(w.cuenta("madera")) + N(w.cuenta("hojas")));
       VER(w.cuenta("tierra") == t);  // el paisaje no se muerde
       w.di("PINTA oro circulo 50 85 5 sobre=tierra");
       VER(w.cuenta("oro") > 50);
       w.di("PINTA vacio rect 0 0 100 100");
       VER(w.cuenta("tierra") + w.cuenta("oro") + w.cuenta("madera") == 0);
       sinErrores(w);
     }},
    {"los líquidos rellenan, las bolsas excavan", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA roca todo\nPINTA lava circulo 50 50 15");
       VER(w.cuenta("lava") > 800, N(w.cuenta("lava")));
       Mundo z;
       z.di("UNIVERSO \"a\"\nPINTA tierra rect 0 60 100 100\nPINTA agua rect 0 50 100 100");
       VER(z.cuenta("tierra") > 7000 && z.cuenta("agua") > 1500, N(z.cuenta("tierra")) + N(z.cuenta("agua")));
     }},
    {"DIBUJA", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nDIBUJA 50 50 60 m=madera t=ladrillo \"..tt..|.tttt.|.mmmm.|.m..m.\"");
       VER(w.cuenta("madera") > 100 && w.cuenta("ladrillo") > 100, N(w.cuenta("madera")) + N(w.cuenta("ladrillo")));
       sinErrores(w);
       w.di("DIBUJA 50 50 60 m=madera \"zz\"");
       VER(w.errores.size() == 1);
     }},
    {"ELEMENTO con todas sus claves", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nELEMENTO magia liquido c=#ff00ff,#00ffff d=40 cae=4 fluye=8 espesa=20 resbala=50 vida=5>polvillo luz=6 brilla=5 temp=60 calor=300>vapor frio=-10>hielo\n"
            "ELEMENTO polvillo polvo c=rosa,azul\nPINTA magia rect 20 20 80 40").pasa(9);
       VER(w.cuenta("polvillo") > 100, N(w.cuenta("polvillo")));
       w.di("ELEMENTO agua c=#ff0000");  // cambia solo el color del agua de la biblioteca
       u8 rgb[3];
       w.m->colorElem(w.m->buscaElem("agua", 4), rgb);
       VER(rgb[0] > 150 && rgb[2] < 60, N(rgb[0]) + N(rgb[2]));
       sinErrores(w);
     }},
    {"criaturas propias con dibujo, dieta y rastro", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nELEMENTO tinta solido c=#ffffff vida=3\nELEMENTO miga polvo c=#ffff00\nGRAVEDAD cero\nPINTA miga puntos 400\n"
            "CRIATURA bicho 12 libre \"#.#|###|.#.\" c=#ff0000,#00ff00 vel=30 come=miga deja=tinta cria=4 tam=1.5 luz=2").pasa(12);
       VER(w.cuenta("miga") < 380, N(w.cuenta("miga")));
       VER(w.cuenta("tinta") > 20);
       VER(w.seres("bicho") > 12, N(w.seres("bicho")));
       sinErrores(w);
     }},
    {"ATRAE, NACE y QUITA de seres", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nCRIATURA uno 10 libre punto\nCRIATURA dos 10 libre punto\nATRAE uno dos 80\nATRAE dos uno -60\nNACE uno 5 20 20 5").pasa(3);
       VER(w.seres("uno") == 15 && w.seres("dos") == 10, N(w.seres("uno")));
       w.di("QUITA uno");
       VER(w.seres("uno") == 0 && w.seres("dos") == 10);
       sinErrores(w);
     }},
    {"EMISOR de materia y de seres", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nCRIATURA pajaro\nEMISOR arena 50+20*sin(t) 5 ritmo=80 vx=10 abre=20\nEMISOR pajaro 50 50 ritmo=2 dura=3").pasa(6);
       VER(w.cuenta("arena") > 70 && w.cuenta("arena") < 130, N(w.cuenta("arena")));  // el ritmo se ajusta al tamaño: 80 por segundo son 20 aquí
       const int n = w.seres("pajaro");
       VER(n >= 4 && n <= 8, N(n));
       sinErrores(w);
     }},
    {"FUERZA, VIENTO y FIGURA", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nGRAVEDAD cero\nELEMENTO bruma gas d=10 c=#ffffff\nPINTA bruma rect 0 0 30 100\nVIENTO 2 0").pasa(8);
       VER(w.mediaEn("bruma", true) > 40, N(w.mediaEn("bruma", true)));
       w.di("VIENTO no\nFUERZA \"-x\" \"-y\"").pasa(3);
       w.di("FUERZA no\nCRIATURA chispita 60 libre punto vel=30\nFIGURA chispita \"r-0.5\"").pasa(6);
       w.di("FIGURA chispita texto \"OLA\" 50 50 40").pasa(6);
       w.di("FIGURA chispita no").pasa(1);
       sinErrores(w);
     }},
    {"golpes: EXPLOTA, TIEMBLA, EXCITA, DESTELLO", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA arena rect 0 60 100 100").pasa(1);
       const int n = w.cuenta("arena");
       w.di("EXPLOTA 50 70 15\nTIEMBLA 8 2\nEXCITA 50 50 5\nDESTELLO #ffeecc");
       w.pasa(0.2f);
       VER(w.m->nParticulas() > 20, N(w.m->nParticulas()));  // la metralla vuela
       w.pasa(8);
       VER(w.cuenta("arena") > n * 7 / 10, N(w.cuenta("arena")) + N(n));
       sinErrores(w);
     }},
    {"PREGUNTA: la respuesta vuelve", [] {
       Mundo w(320, 240);
       w.di("UNIVERSO \"a\"\nPREGUNTA \"¿Llueve?\" \"Sí\" \"No\"").pasa(1).pinta();
       w.m->toque(80, 60, true), w.pasa(0.1f), w.m->toque(80, 60, false), w.pasa(0.1f);
       VER(!w.hay("Sí"));  // tocar el paisaje no es contestar
       w.m->toque(80, 225, true), w.pasa(0.1f), w.m->toque(80, 225, false), w.pasa(0.1f);
       VER(w.hay("Sí"));
       w.di("PREGUNTA \"¿Y ahora?\" \"A\" \"B\" \"C\"").pasa(0.5f);
       w.m->toque(300, 225, true), w.pasa(0.1f), w.m->toque(300, 225, false), w.pasa(0.1f);
       VER(w.hay("2C"));
       w.di("PREGUNTA \"¿sin opciones?\"");
       VER(!w.errores.empty());
     }},
    {"PREGUNTA: los botones se reparten según el texto, también en redondas", [] {
       for (int caso = 0; caso < 3; caso++) {
         Mundo w(caso == 1 ? 240 : 320, 240);
         w.m->redonda = caso == 1;
         w.di("UNIVERSO \"a\"\nPREGUNTA \"¿Qué hago ahora con todo este mar?\" \"Sí\" \"No\" \"Sorpréndeme tú mismo\"").pasa(0.5f).pinta(4);
         // Barriendo de izquierda a derecha salen las tres, en orden y sin huecos muertos.
         std::string orden;
         for (int x = 0; x < w.m->ancho(); x += 4) {
           w.eventos.clear();
           w.m->toque(x, w.m->redonda ? 190 : 222, true), w.pasa(0.1f), w.m->toque(x, 222, false), w.pasa(0.1f);
           VER(w.eventos.size() == 1 && w.eventos[0][0] == '2', N((int)w.eventos.size()));
           const char c = w.hay("2Sí|") ? 'S' : w.hay("2No|") ? 'N' : w.hay("2Sorpréndeme") ? 'M' : '?';
           if (orden.empty() || orden.back() != c) orden += c;
           w.di("PREGUNTA \"¿Qué hago ahora con todo este mar?\" \"Sí\" \"No\" \"Sorpréndeme tú mismo\"");
         }
         comprueba(orden == "SNM", "orden de los botones", orden);
         sinErrores(w);
       }
     }},
    {"la entradilla no se anuncia, la chispa se pinta y la sala se apaga", [] {
       Mundo w(320, 240);
       w.di("UNIVERSO \"\"\nGRAVEDAD no\nPINTA oro texto \"HOLA\" 50 40 17").pasa(1);
       VER(w.eventos.empty() && !*w.m->nombreUniverso(), w.m->nombreUniverso());
       VER(w.cuenta("oro") > 300, N(w.cuenta("oro")));
       w.di("UNIVERSO");
       VER(!strcmp(w.m->nombreUniverso(), "sin nombre"), w.m->nombreUniverso());
       for (int r = 0; r < 2; r++) {
         w.m->redonda = r;
         w.m->piensa(true);
         w.pasa(2).pinta(4);
         w.m->piensa(false);
         w.pasa(2).pinta(4);
       }
       w.di("CUANDO sala<12 HAZ PINTA nieve disco 50 50 10").pasa(1);
       VER(w.cuenta("nieve") == 0);
       w.m->sala = 5;
       w.pasa(1);
       VER(w.cuenta("nieve") > 100, N(w.cuenta("nieve")));
       sinErrores(w);
     }},
    {"reflejos: CADA, TRAS, CUANDO, toque, SI, REPITE", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nCADA 0.5 HAZ PINTA arena puntos 10 0 0 100 5\nTRAS 3 HAZ PINTA oro circulo 50 50 5\nCUANDO arena>1 HAZ PINTA sal circulo 20 20 5\nCUANDO toque HAZ PINTA metal circulo tx ty 5\n"
            "SI t<1 HAZ PINTA piedra circulo 80 80 4\nSI t>100 HAZ PINTA hielo todo\nREPITE 5 HAZ PINTA ladrillo circulo 10+i*20 90 2");
       VER(w.cuenta("piedra") > 20 && w.cuenta("hielo") == 0);
       VER(w.cuenta("ladrillo") > 40, N(w.cuenta("ladrillo")));
       w.pasa(2);
       VER(w.cuenta("oro") == 0);
       VER(w.cuenta("arena") >= 25 && w.cuenta("arena") <= 45, N(w.cuenta("arena")));
       w.pasa(12);
       VER(w.cuenta("oro") > 20 && w.cuenta("sal") > 5, N(w.cuenta("oro")) + N(w.cuenta("sal")));
       w.m->toque(120, 30, true), w.pasa(0.2f), w.m->toque(120, 30, false), w.pasa(0.2f);
       VER(w.cuenta("metal") > 20, N(w.cuenta("metal")));
       w.di("QUITA reglas");
       const int n = w.cuenta("arena");
       w.pasa(3);
       VER(w.cuenta("arena") <= n + 1);
       sinErrores(w);
     }},
    {"el dedo hace lo que se le pide", [] {
       auto toca = [](Mundo& w) {
         for (int k = 0; k < 20; k++) w.m->toque(60 + k, 40, true), w.pasa(0.05f);
         w.m->toque(80, 40, false);
         w.pasa(0.1f);
       };
       Mundo a;
       a.di("UNIVERSO \"a\"\nDEDO arena 6"), toca(a);
       VER(a.cuenta("arena") > 60, N(a.cuenta("arena")));
       Mundo b;
       b.di("UNIVERSO \"a\"\nPINTA piedra todo\nDEDO borra 6"), toca(b);
       VER(b.cuenta("piedra") < 19000);
       Mundo c;
       c.di("UNIVERSO \"a\"\nDEDO nace pajaro"), toca(c);
       VER(c.seres("pajaro") > 0);
       Mundo d;
       d.di("UNIVERSO \"a\"\nPINTA arena rect 0 30 100 100\nDEDO explota 8"), toca(d);
       d.di("DEDO empuja 9"), toca(d), d.di("DEDO atrae"), toca(d), d.di("DEDO mueve"), toca(d), d.di("DEDO nada"), toca(d);
       sinErrores(a), sinErrores(b), sinErrores(c), sinErrores(d);
     }},
    {"textos con datos vivos y hora", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA agua rect 0 50 100 100").pasa(1.2f);
       w.di("DI \"Hay {agua}% de agua y son las {reloj}\"").pasa(0.1f);
       VER(w.hay("50") && w.hay("21:47"), w.eventos.empty() ? std::string() : w.eventos.back());
       w.di("TITULO \"Grande\" 2\nCALLA\nQUITA textos");
       sinErrores(w);
     }},
    {"ESPEJO, BORDE, LUZ, CIELO y TEMPERATURA", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nESPEJO x\nESPEJO y\nESPEJO xy\nESPEJO no\nBORDE cerrado\nLUZ 10\nCIELO #001122 #334455 #667788 estrellas=99\nCIELO azul negro\nTEMPERATURA 50").pasa(4);
       VER(std::fabs(w.m->signos().calor - 50) < 6, N(w.m->signos().calor));
       sinErrores(w);
     }},
    {"quince materias y ni una más", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"");
       for (int k = 0; k < 15; k++) w.di((std::string("ELEMENTO cosa") + (char)('a' + k) + " solido c=#ffffff").c_str());
       sinErrores(w);
       w.di("ELEMENTO sobra solido c=#ffffff");
       VER(w.errores.size() == 1);
       w.errores.clear();
       w.di("QUITA cosaa\nELEMENTO cabe solido c=#ffffff");
       sinErrores(w);
     }},
    {"los errores se explican", [] {
       const char* C[][2] = {{"PINTAR_MAL agua", "no conozco la orden"}, {"PINTA agua cuadradoide", "no conozco la forma"}, {"ELEMENTO x solido colorin=3", "no conozco la clave"},
                             {"REACCION a b", "a+b=c+d"},                {"PINTA cosarara todo", "sin definir"},            {"BORDE raro", "borde"},
                             {"PINTA agua formula \"sin(\"", ""},        {"CADA 2", "HAZ"},                                 {"CRIATURA x forma=noexiste", "forma"}};
       for (auto& c : C) {
         Mundo w;
         w.di("UNIVERSO \"a\"").di(c[0]);
         comprueba(!w.errores.empty() && w.errores[0].find(c[1]) != std::string::npos, c[0], w.errores.empty() ? "ningún aviso" : w.errores[0]);
       }
     }},
};

// ================================================================ instinto y ejemplos
static std::vector<Caso> VIVO = {
    {"inclinar la placa inclina la gravedad", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA arena rect 30 30 70 70").pasa(4);
       VER(w.mediaEn("arena", false) > 75, N(w.mediaEn("arena", false)));
       w.m->inclina(1, 0.02f);  // tumbada sobre el lado derecho
       w.pasa(6);
       VER(w.mediaEn("arena", true) > 75, N(w.mediaEn("arena", true)));
       w.m->inclina(0.05f, 0.1f);  // plana en la mesa: se queda como estaba
       w.pasa(2);
       VER(w.mediaEn("arena", true) > 75, N(w.mediaEn("arena", true)));
       w.m->inclina(0, 1);
       w.pasa(6);
       VER(w.mediaEn("arena", false) > 75, N(w.mediaEn("arena", false)));
       w.di("GRAVEDAD arriba").pasa(6);  // lo que manda el universo se suma a la inclinación
       VER(w.mediaEn("arena", false) < 25, N(w.mediaEn("arena", false)));
       sinErrores(w);
     }},
    {"todos los impulsos del instinto se entienden", [] {
       const char* RICO = "UNIVERSO \"a\"\nPINTA tierra rect 0 90 50 100\nPINTA arena rect 50 90 70 100\nPINTA agua rect 70 60 100 100\nPINTA nieve puntos 40\nPINTA arbol 20 40\n"
                          "PINTA lava disco 60 85 4\nPINTA neurona disco 60 30 9\nPINTA fuego disco 80 20 3\nPINTA oro disco 40 30 5\nNACE pez 4\nNACE pajaro 4\nNACE luciernaga 4";
       for (int k = 0; k < Instinto::cuantos(); k++) {
         Mundo w;
         w.di(RICO).pasa(1);
         Instinto::provoca(*w.m, k);
         w.pasa(5).pinta();
         comprueba(w.errores.empty(), "impulso", N(k) + (w.errores.empty() ? std::string() : w.errores[0]));
       }
     }},
    {"el instinto actúa solo y pide relevo", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA agua rect 0 70 100 100\nPINTA arena puntos 300");
       Instinto i;
       i.paciencia = 90;
       int actos = 0, cuando = 0;
       for (int s = 0; s < 200 && !cuando; s++) {
         const size_t antes = w.eventos.size();
         if (i.paso(*w.m)) cuando = s;
         w.recoge();
         actos += w.eventos.size() > antes;
         w.pasa(1);
       }
       VER(actos >= 1, N(actos));
       VER(cuando >= 85 && cuando <= 96, N(cuando));
       sinErrores(w);
     }},
    {"el instinto no se atropella ni interrumpe", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA roca rect 0 50 100 100").pasa(8);  // aquí no se mueve nada
       Instinto i;
       auto actos = [&](int segundos) {  // la placa le pregunta a cada paso, no una vez por segundo
         const int antes = i.actos;
         for (int k = 0; k < segundos * TPS; k++) i.paso(*w.m), w.pasa(1.0f / TPS);
         return i.actos - antes;
       };
       i.discreto = true;
       const int callado = actos(8);
       VER(callado == 0, N(callado));
       i.discreto = false;
       const int suelto = actos(12);
       VER(suelto >= 1 && suelto <= 3, N(suelto));
     }},
    {"funciones de otros lenguajes", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"\nPINTA oro formula \"max(abs(x),abs(y),r)<clamp(3,0,0.5)\"\nCUANDO ceil(1.2)==2 y round(2.6)==3 y fract(1.25)<0.3 y hypot(3,4)==5 HAZ DI \"bien\"\nCUANDO atan(1)<0.8 y tanh(9)>0.99 y step(1,2) y min(3,2,1)==1 HAZ PINTA sal disco 5 5 5").pasa(3);
       VER(w.cuenta("oro") > 2700 && w.cuenta("oro") < 2950, N(w.cuenta("oro")));  // un disco: pi*30² = 2827
       VER(w.hay("bien") && w.cuenta("sal") > 20, N(w.cuenta("sal")));
       sinErrores(w);
     }},
    {"una forma sola sabe de qué está hecha", [] {
       const char* C[][2] = {{"PINTA arbol 50 60", "madera"}, {"PINTA dunas 70 10", "arena"}, {"PINTA montañas 60 20", "piedra"}, {"PINTA terreno", "tierra"},
                             {"PINTA texto \"HOLA\" 50 50 30", "oro"}, {"PINTA cueva 30 10", "roca"}, {"PINTA lluvia 90", "agua"}, {"PINTA rocas 6 6", "piedra"}, {"PINTA arbol x=30 alto=50", "hojas"}};
       for (auto& c : C) {
         Mundo w;
         w.di("UNIVERSO \"a\"").di(c[0]);
         comprueba(w.errores.empty() && w.cuenta(c[1]) > 30, c[0], N(w.cuenta(c[1])) + (w.errores.empty() ? std::string() : w.errores[0]));
       }
     }},
};

// Cada universo de ejemplo, con dedos encima y en pantallas distintas.
static int universos(int n, char** f) {
  int mal = 0;
  const int TALLAS[][2] = {{160, 120}, {320, 240}, {240, 240}, {135, 240}};
  for (int k = 0; k < n; k++) {
    std::string txt;
    FILE* a = fopen(f[k], "rb");
    if (!a) return printf("no puedo abrir %s\n", f[k]), 1;
    char b[512];
    for (size_t q; (q = fread(b, 1, sizeof b, a)) > 0;) txt.append(b, q);
    fclose(a);
    txt += "\n";
    std::vector<std::string> errores;
    for (auto& t : TALLAS) {
      Mundo w(t[0], t[1], 400, 11 + k);
      size_t dado = 0;
      const int seg = t[0] == 320 ? 8 : 14;
      for (int q = 0; q < seg * TPS; q++) {
        if (dado < txt.size()) dado += w.m->encolar(txt.data() + dado, (int)menor((size_t)48, txt.size() - dado));  // como llega de la IA
        if (q % 90 > 60) w.m->toque((q * 7) % t[0], (q * 3) % t[1], q % 90 < 85);
        w.m->tick();
        w.recoge();
        if (q % 16 == 0) w.pinta(8);
      }
      if (dado < txt.size()) w.errores.push_back("no le ha dado tiempo a leerse entero");
      errores.insert(errores.end(), w.errores.begin(), w.errores.end());
    }
    const char* nombre = strrchr(f[k], '/') ? strrchr(f[k], '/') + 1 : f[k];
    printf("%s  universo: %s\n", errores.empty() ? "bien " : "MAL  ", nombre);
    for (auto& e : errores) printf("  FALLA [%s] %s\n", nombre, e.c_str());
    mal += !errores.empty();
  }
  return mal ? 1 : 0;
}

// ================================================================ escritura descuidada
static std::vector<Caso> TOLERA = {
    {"mayúsculas, tildes, viñetas y adornos", [] {
       const char* C[] = {"pinta AGUA rect 25 25 75 75",      "- PINTA agua rect 25 25 75 75",          "* PINTA agua rect 25 25 75 75",
                          "1. PINTA agua rect 25 25 75 75",   "PINTA agua rectángulo 25 25 75 75",      "PINTA agua rect 25, 25, 75, 75",
                          "2) PINTA agua rect 25 25 75 75",   "PINTA agua rect(25, 25, 75, 75)",       "PINTA agua rect (25,25) (75,75)",
                          "PINTA agua rect 25% 25% 75% 75%",  "PINTA agua rect x0=25 y0=25 x1=75 y1=75", "PINTA agua rect 25 25 75 75 // el mar",
                          "PINTA agua rect 25 25 75 75 # el mar", "Pinta  agua   rect 25 25 75 75.",     "PINTA agua rect (25 25 75 75)"};
       for (const char* c : C) {
         Mundo w;
         w.di("UNIVERSO \"a\"").di(c);
         const int n = w.cuenta("agua");
         comprueba(n > 4400 && n < 5200, c, N(n) + (w.errores.empty() ? std::string() : w.errores[0]));
       }
     }},
    {"flechas, dos puntos y comillas curiosas", [] {
       Mundo w;
       w.di("UNIVERSO «Prueba»\nREACCION agua + arena -> barro + vacio 100\nELEMENTO x solido c=#fff vida=2 -> humo\nPINTA agua rect 0 50 100 100\nPINTA arena rect 0 30 100 48").pasa(8);
       VER(w.cuenta("barro") > 200, N(w.cuenta("barro")));
       VER(!strcmp(w.m->nombreUniverso(), "Prueba"), w.m->nombreUniverso());
       w.di("CUANDO agua<=100: PINTA oro circulo 50 10 5\nCADA 1: PINTA sal puntos 5\nCUANDO t > 1 y agua >= 1 HAZ DI “hola”").pasa(3);
       VER(w.cuenta("oro") > 10 && w.cuenta("sal") > 3 && w.hay("hola"), N(w.cuenta("oro")) + N(w.cuenta("sal")));
       sinErrores(w);
       Mundo z;  // comparaciones encadenadas y con palabras
       z.di("UNIVERSO \"a\"\nPINTA oro formula \"0.4<r<0.6\"\nPINTA sal formula \"x>0.8 and y<0 or x<-0.8 & y<0\"");
       VER(z.cuenta("oro") > 2100 && z.cuenta("oro") < 2450, N(z.cuenta("oro")));  // un anillo: pi*(36²-24²)=2262
       VER(z.cuenta("sal") > 3500 && z.cuenta("sal") < 4100, N(z.cuenta("sal")));
       sinErrores(z);
     }},
    {"bloques de código y texto suelto alrededor", [] {
       Mundo w;
       w.di("```genesis\nUNIVERSO \"a\"\nPINTA agua todo\n```");
       VER(w.cuenta("agua") == 19200);
       sinErrores(w);
     }},
    {"varias órdenes en una línea", [] {
       Mundo w;
       w.di("UNIVERSO \"a\"; PINTA agua rect 0 50 100 100; PINTA arena circulo 50 20 8; DI \"uno; dos\"");
       VER(w.cuenta("agua") > 9000 && w.cuenta("arena") > 100);
       VER(w.hay("uno; dos"));
       sinErrores(w);
     }},
    {"el texto llega a trozos, partido por cualquier sitio", [] {
       const std::string s = "UNIVERSO \"A trocitos\"\nCIELO #102030 #405060\nPINTA arena terreno 70 10\nPINTA agua rect 0 60 100 100\nCRIATURA pez 6\nDI \"Llegó entero, ¿no?\"\n";
       for (int tr : {1, 2, 3, 7}) {
         Mundo w;
         size_t k = 0;
         for (int v = 0; v < 4000 && (k < s.size() || w.m->ocupado()); v++) {
           const int n = (int)std::min((size_t)tr, s.size() - k);
           if (n) k += w.m->encolar(s.c_str() + k, n);
           w.pasa(1.0f / TPS);
         }
         VER(k == s.size());
         VER(w.cuenta("agua") > 700 && w.seres("pez") == 6 && w.hay("Llegó entero"), N(tr) + N(w.cuenta("agua")) + N(w.seres("pez")));
         sinErrores(w);
       }
     }},
    {"la cola llena avisa y no pierde nada", [] {
       Mundo w;
       std::string s = "UNIVERSO \"a\"\n";
       for (int k = 0; k < 400; k++) s += "PINTA oro puntos 1\n";
       size_t k = 0;
       int vueltas = 0;
       while ((k < s.size() || w.m->ocupado()) && vueltas++ < 20000) {
         if (k < s.size()) k += w.m->encolar(s.c_str() + k, (int)(s.size() - k));
         w.pasa(1.0f / TPS);
       }
       VER(k == s.size() && w.cuenta("oro") > 380, N(w.cuenta("oro")));
     }},
};

// ================================================================ bombardeo
static std::string lee(const char* p) {
  std::string s;
  if (FILE* f = fopen(p, "rb")) {
    char b[4096];
    size_t n;
    while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n);
    fclose(f);
  }
  return s;
}
static int bombardeo(u32 semilla, double segundos, int c, char** v) {
  Azar z;
  z.semilla(semilla * 7919 + 17);
  static const char* const PIEZAS[] = {
      "UNIVERSO", "CIELO", "LUZ", "TEMPERATURA", "BORDE", "ESPEJO", "GRAVEDAD", "ELEMENTO", "REACCION", "CRIATURA", "ATRAE", "NACE", "PINTA", "DIBUJA", "EMISOR", "FUERZA", "VIENTO", "FIGURA",
      "EXPLOTA", "TIEMBLA", "EXCITA", "DESTELLO", "DI", "TITULO", "PREGUNTA", "CALLA", "PAUSA", "DEDO", "QUITA", "CADA", "TRAS", "CUANDO", "SI", "REPITE", "HAZ", "PIEZAS", "APRENDE puente", "largo=2,10,4", "{fallos}", "cerrado>0", "HABITANTE", "HABITANTE nuevo", "HABITANTE invitado", "HABITANTE ve 20 80", "HABITANTE coge agua", "HABITANTE suelta", "HABITANTE sigue pez", "HABITANTE dice \"hola\"", "HABITANTE posa rnd(100)", "HABITANTE siente miedo", "HABITANTE talla 9", "HABITANTE vete", "HABITANTE duerme", "HABITANTE baila", "TRAZA", "TRAZA vacio", "TRAZA agua,arena", "AUTOMATA", "B3/S23", "rnd(1,255)", "INVENTA", "INVENTA arte", "INVENTA gesto", "INVENTA final", "INVENTA mundo", "semilla=9", "flujo", "espiral", "laberinto", "escritura", "mosaico", "helecho", "n=9000", "sim=12d", "ritmo=900", "grosor=30", "por=ruido", "variante=99", "IDEA vete", "IDEA ven", "IDEA escondete", "IDEA muda", "IDEA arte", "IDEA volcan", "IDEA castillo marmol alto", "IDEA mundo", "IDEA derriba", "animo<50", "toque", "agua", "lava", "fuego",
      "arena", "madera", "neurona", "nuevo", "vacio", "pez", "pajaro", "oveja", "bicho", "tiburon", "solido", "polvo", "liquido", "gas", "todo", "rect", "circulo", "anillo", "poligono", "terreno",
      "techo", "manchas", "puntos", "texto", "formula", "brotes", "arbol", "\"HOLA\"", "\"¿qué? {agua} {reloj}\"", "\"sin(x*9+t)\"", "\"r-0.5\"", "\"..#|###\"", "\"", "50", "-20", "1e9", "99999999",
      "0", "0.5", "x=50", "y=1/0", "r=30", "c=#ff00aa,#123", "c=azul", "vida=2>humo", "vida=0.01>agua", "luz=9", "pulso=8", "d=0", "d=100", "cae=8", "fluye=12", "calor=10>vapor", "frio=50>hielo",
      "temp=4000", "temp=-270", "deja=lava", "come=todo", "caza=pez", "muere=fuego", "en=agua", "forma=nave", "tam=8", "tam=0.2", "hambre=1", "cria=1", "vida=1", "max=1", "dir=arriba", "tambien", "ritmo=4000",
      "abre=400", "vx=400", "vy=-400", "ancho=200", "dura=1", "sobre=todo", "sobre=agua", "densidad=3", "abierto", "envuelve", "xy", "centro", "fuera", "cero", "arriba", "33", "agua+fuego=vapor+humo",
      "lava+todo=lava+lava", "nuevo+vacio=nuevo+nuevo", "fuego+solido=fuego+fuego", "100", "rnd(100)", "50+40*sin(t)", "i*7", "t>1", "agua<50", "m=madera", "t=lava", "\"mm|tt\"", "reglas", "criaturas",
      "nace", "borra", "explota", ";", ">", "=", "+", "->", "(", ")", "{", "}", "#", "//", "ñ", "«", "»", "\t", "0x10", "%", "..", ",", ":"};
  std::vector<std::string> obras;
  for (int k = 0; k < c; k++) obras.push_back(lee(v[k]));
  const int T[][2] = {{160, 120}, {128, 64}, {97, 61}, {135, 240}, {320, 240}, {64, 48}};
  const auto fin = std::chrono::steady_clock::now() + std::chrono::duration<double>(segundos);
  long lineas = 0, mundos = 0, pasos = 0;
  while (std::chrono::steady_clock::now() < fin) {
    const auto& t = T[z.hasta(6)];
    Mundo w(t[0], t[1], 40 + z.hasta(200), z.sig());
    mundos++;
    for (int q = 0; q < 60; q++) {
      std::string s;
      const int tipo = z.hasta(10);
      if (tipo < 5) {  // palabras del idioma en cualquier orden
        const int n = 1 + z.hasta(9);
        for (int k = 0; k < n; k++) s += PIEZAS[z.hasta(sizeof PIEZAS / sizeof *PIEZAS)], s += z.hasta(12) ? " " : "";
      } else if (tipo < 9 && !obras.empty()) {  // un trozo de universo bueno, estropeado
        const std::string& o = obras[z.hasta((int)obras.size())];
        if (o.empty()) continue;
        size_t a = z.hasta((int)o.size());
        while (a && o[a - 1] != '\n') a--;
        s = o.substr(a, 40 + z.hasta(400));
        for (int k = z.hasta(4); k > 0 && !s.empty(); k--) {
          const int p = z.hasta((int)s.size());
          switch (z.hasta(4)) {
            case 0: s[p] = (char)z.hasta(256); break;
            case 1: s.erase(p, 1 + z.hasta(8)); break;
            case 2: s.insert(p, PIEZAS[z.hasta(sizeof PIEZAS / sizeof *PIEZAS)]); break;
            default: s[p] = (char)('0' + z.hasta(10));
          }
        }
      } else {  // ruido puro
        for (int k = z.hasta(300); k > 0; k--) s += (char)(1 + z.hasta(255));
      }
      lineas++;
      if (z.hasta(3)) {
        s += '\n';
        w.m->encolar(s.c_str(), (int)s.size());
      } else {
        for (char& ch : s)
          if (!ch) ch = ' ';
        w.m->linea(s.c_str());
      }
      if (!z.hasta(4)) w.m->toque(z.hasta(t[0] + 40) - 20, z.hasta(t[1] + 40) - 20, z.hasta(3) != 0);
      for (int k = z.hasta(14); k > 0; k--) w.m->tick(), pasos++;
      if (!z.hasta(6)) w.pinta(1 + z.hasta(24));
      if (!z.hasta(40)) w.m->vaciaCola();
      w.recoge();
      // Pase lo que pase, el marco de la pantalla sigue intacto y el recuento, en su sitio.
      const int S = w.m->zancada();
      const u8* g = w.m->atomos();
      bool marco = true;
      for (int x = 0; x < t[0]; x++) marco &= g[x + 4] == BORDE && g[(t[1] + 1) * S + x + 4] == BORDE;
      for (int y = 1; y <= t[1]; y++) marco &= g[y * S + 3] == BORDE && g[y * S + 4 + t[0]] == BORDE;
      if (!marco) {
        printf("  FALLA: marco roto con semilla %u tras: %s\n", semilla, s.c_str());
        return 1;
      }
    }
  }
  printf("bombardeo %u: %ld mundos, %ld textos, %ld pasos, sin fallos\n", semilla, mundos, lineas, pasos);
  return 0;
}

int main(int c, char** v) {
  if (c > 3 && !strcmp(v[1], "bombardeo")) return bombardeo((u32)atoi(v[2]), atof(v[3]), c - 4, v + 4);
  if (c > 2 && !strcmp(v[1], "universos")) return universos(c - 2, v + 2);
  const std::string que = c > 1 ? v[1] : "todo";
  const int parte = c > 2 ? atoi(v[2]) : 0, partes = c > 3 ? atoi(v[3]) : 1;
  int n = 0;
  for (auto& g : {std::make_pair("fisica", &FISICA), std::make_pair("genesis", &GENESIS), std::make_pair("tolera", &TOLERA), std::make_pair("vivo", &VIVO)}) {
    if (que != "todo" && que != g.first) continue;
    for (auto& k : *g.second) {
      if (n++ % partes != parte) continue;
      actual = k.nombre;
      const int antes = fallos;
      k.f();
      printf("%s  %s: %s\n", fallos == antes ? "bien " : "MAL  ", g.first, k.nombre);
      fflush(stdout);
    }
  }
  printf("%d comprobaciones, %d fallos\n", hechas, fallos);
  return fallos ? 1 : 0;
}
