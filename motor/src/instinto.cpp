// Demiurgo · instinto.cpp
#include "instinto.h"

namespace demiurgo {

enum : u8 { DE_PIE = 1, SIN_VIENTO = 2, UNA_VEZ = 4 };
struct Impulso {
  u8 ganas, pide;
  const char* si;   // si nombra algo que no existe en este universo, no se cumple
  const char* haz;  // órdenes Génesis separadas por |
};

// Cada impulso es una pequeña escena. Las órdenes son las mismas que escribe la IA.
static const Impulso IMPULSOS[] = {
    {9, DE_PIE, "fuego>0.25", "DI \"Que llueva.\"|EMISOR agua 50 1 ritmo=1100 ancho=100 vy=60 dura=6"},
    {5, DE_PIE | UNA_VEZ, "vacio>45", "DI \"Una estrella se cansa y cae.\"|EMISOR lava rnd(15,85) 1 ritmo=700 vy=95 vx=rnd(-50,50) dura=0.3|TRAS 1.2 HAZ TIEMBLA 5 0.7"},
    {4, DE_PIE | SIN_VIENTO, "vacio>30 y arena>5", "DI \"Las dunas echan a andar.\"|VIENTO 85*signo(rnd(-1,1)) -12|TRAS 6 HAZ VIENTO no"},
    {4, DE_PIE | SIN_VIENTO, "vacio>30 y nieve>1", "DI \"Ventisca.\"|VIENTO 70*signo(rnd(-1,1)) 0|EMISOR nieve 50 0 ritmo=500 ancho=120 dura=6|TRAS 6 HAZ VIENTO no"},
    {4, DE_PIE | SIN_VIENTO, "agua>12 y vacio>20", "DI \"Se levanta viento.\"|VIENTO 60*signo(rnd(-1,1)) 0|TRAS 5 HAZ VIENTO no"},
    {3, DE_PIE, "agua>8 y vacio>25", "DI \"Tormenta.\"|EMISOR agua 50 0 ritmo=900 ancho=100 vy=70 dura=7|TRAS 1.5 HAZ DESTELLO #cfe0ff ; PINTA chispa linea rnd(10,90) 0 rnd(10,90) 60|TRAS 4 HAZ DESTELLO #cfe0ff ; PINTA chispa linea rnd(10,90) 0 rnd(10,90) 55"},
    {4, UNA_VEZ, "agua>18", "DI \"Algo grande se acerca.\"|NACE tiburon 1|NACE pez 6"},
    {3, 0, "agua>18", "NACE medusa 3|EMISOR burbuja rnd(20,80) 98 ritmo=60 ancho=6 dura=5"},
    {5, 0, "neurona>8", "DI \"Una idea.\"|REPITE 3 HAZ EXCITA rnd(5,95) rnd(5,95) 5"},
    {4, UNA_VEZ, "tierra>5 y vacio>20", "DI \"Florece.\"|PINTA flor brotes 6 densidad=14 sobre=tierra|NACE abeja 4"},
    {3, UNA_VEZ, "hojas>2", "DI \"Los pájaros han encontrado el árbol.\"|NACE pajaro 9 5 25 6"},
    {2, UNA_VEZ, "hojas>3 y vacio>25", "DI \"Una chispa. Solo una.\"|PINTA fuego disco rnd(20,80) rnd(35,60) 3"},
    {4, UNA_VEZ, "lava>0.4", "DI \"La montaña tose.\"|TIEMBLA 7 2|EXPLOTA 50 45 9 lava"},
    {4, UNA_VEZ, "lava>0.4 y agua>5", "TIEMBLA 5 1.5|REPITE 4 HAZ EMISOR lava rnd(30,70) 40 ritmo=120 vy=-90 vx=rnd(-60,60) dura=1.5"},
    {3, 0, "pajaro>0", "NACE pajaro 5 100 rnd(10,40) 5"},
    {3, UNA_VEZ, "luciernaga>0", "NACE luciernaga 10"},
    {2, DE_PIE | UNA_VEZ, "vacio>40 y (arena>3 o agua>10 o oro>1)", "DI \"¿Y si el suelo fuera el cielo?\"|GRAVEDAD arriba|TRAS 3.5 HAZ GRAVEDAD abajo ; DI \"Mejor así.\""},
    {3, 0, "vivos>60", "EXPLOTA rnd(20,80) rnd(20,80) 14"},
    {2, 0, "vivos>8", "DI \"Hay {vivos} vidas en este cristal.\""},
    {2, UNA_VEZ, "hora>=21 o hora<6", "DI \"Son las {reloj}. Casi nadie mira.\""},
    {9, UNA_VEZ, "sala<12", "DI \"Se ha hecho de noche en tu lado.\"|LUZ 14|CIELO #02040b #060a18 #0c1226 estrellas=50"},
    {2, 0, "cambio<3", "DI \"Demasiado silencio.\"|TIEMBLA 6 1.5|EXPLOTA rnd(20,80) rnd(30,80) 9"},
    {1, 0, "1", "DESTELLO #ffffff|EXPLOTA rnd(20,80) rnd(30,80) 7"},
};
constexpr int N_IMPULSOS = sizeof IMPULSOS / sizeof IMPULSOS[0];
static_assert(N_IMPULSOS <= 32, "los impulsos ya hechos se apuntan en 32 bits");

void Instinto::renace() {
  actos = 0;
  hechos = 0;
  ultimo = -1;
  calma = 0;
  visto = -1;
}

bool Instinto::paso(Motor& m) {
  const float t = m.tiempo();
  if (visto < 0 || t < visto) {  // universo recién nacido: primero se deja mirar
    renace();
    proximo = t + azar.rango(16, 28);
    ultimaVez = t;
  }
  visto = t;
  if (m.habitado()) return false;  // allí ya hay alguien con ganas propias, y es su casa
  if (discreto || m.ocupado() || m.preguntando()) return false;
  if (m.construyendo()) calma = t + 90;  // a quien trabaja no se le molesta, y al acabar se deja ver lo hecho
  if (t < calma) return false;
  const int quieto = m.signos().quieto;
  if (t > paciencia || quieto > 25) return true;
  // Si no se mueve nada, se adelanta; pero deja que se vea lo último que hizo.
  if (t < proximo && (quieto < 6 || t < ultimaVez + 6)) return false;
  proximo = t + azar.rango(15, 32);
  ultimaVez = t;

  int total = 0, elegido = -1;
  if (m.piezas()) {  // una explosión o un terremoto dejarían la obra en el aire
    if (!m.aprendiz().cerrado) return false;
    actos++;
    m.linea("DI \"Lo tira. Cree que puede hacerlo mejor.\"\nAPRENDE puente");
    return false;
  }
  for (int k = 0; k < N_IMPULSOS; k++) {
    const Impulso& i = IMPULSOS[k];
    if (k == ultimo || ((i.pide & UNA_VEZ) && (hechos >> k & 1))) continue;
    if ((i.pide & DE_PIE) && !m.caeAbajo()) continue;
    if ((i.pide & SIN_VIENTO) && m.conFuerza()) continue;
    if (!m.cumple(i.si)) continue;
    total += i.ganas;
    if (azar.hasta(total) < i.ganas) elegido = k;  // sorteo con más papeletas para los que tienen más ganas
  }
  if (elegido < 0) return false;
  ultimo = elegido;
  hechos |= 1u << elegido;
  actos++;
  provoca(m, elegido);
  return false;
}

int Instinto::cuantos() { return N_IMPULSOS; }

void Instinto::provoca(Motor& m, int cual) {
  char b[MAX_LINEA];
  int n = 0;
  for (const char* c = IMPULSOS[entre(cual, 0, N_IMPULSOS - 1)].haz;; c++) {
    if (*c && *c != '|') {
      if (n < MAX_LINEA - 1) b[n++] = *c;
      continue;
    }
    b[n] = 0;
    m.linea(b);
    n = 0;
    if (!*c) break;
  }
}

}  // namespace demiurgo
