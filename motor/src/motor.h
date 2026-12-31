// Demiurgo · motor.h
//
// Un universo donde CADA PÍXEL ES UN ÁTOMO.
//
// Un átomo ocupa un solo byte: 4 bits dicen qué elemento es y 4 bits su energía
// (vida que le queda, excitación o textura). Ese mismo byte es el índice de la
// paleta, así que pintar un átomo cuesta una lectura de tabla. Una pantalla de
// 320x240 son 76.800 átomos en 77 KB: caben en la RAM interna de un ESP32.
//
// Encima de la materia hay campos de baja resolución (temperatura, aire, luz,
// gravedad) y criaturas con posición continua. Todo se influye entre sí: la lava
// calienta el aire, el aire caliente sube y arrastra el humo, el hielo cercano se
// funde, y la luz de la lava ilumina la cueva.
//
// Las leyes de cada universo no están programadas aquí: llegan como texto en el
// lenguaje Génesis (genesis.cpp), que es lo que escribe la IA.
#pragma once
#include "base.h"
#include "expresion.h"

// Los bucles más calientes van a la RAM rápida del ESP32; en otros sitios, nada.
#ifndef CALIENTE
#define CALIENTE
#endif

namespace demiurgo {

constexpr int MAX_ELEM = 16;    // el vacío + 15 materias
constexpr int MAX_ESP = 8;      // especies de criaturas
constexpr int MAX_REGLA = 20;   // reflejos CADA / TRAS / CUANDO
constexpr int MAX_EMISOR = 12;
constexpr int MAX_LINEA = 256;  // bytes por línea de Génesis
constexpr int MAX_PUNTOS = 26;  // píxeles del cuerpo de una criatura
constexpr int MAX_META = 360;   // píxeles de un texto formado por criaturas
constexpr int MAX_ESTRELLAS = 120;
constexpr int LADO = 8;         // bloque de luz, temperatura y gravedad
constexpr int LADO_F = 16;      // bloque del aire
constexpr int LADO_C = 32;      // casilla para buscar vecinos entre criaturas
constexpr int MAX_PIEZA = 12;   // piezas rígidas
constexpr int LARGO_MAX = 10;   // pivotes de la más larga
constexpr int N_CUENTAS = 8;    // del aprendiz: intentos, fallos, puestas, epoca, cerrado; del habitante: animo, confianza, obras
constexpr int TPS = 32;         // pasos por segundo de universo
constexpr u8 BORDE = 0x0F;      // átomo imposible que rodea la pantalla
constexpr u8 NADIE = 0xFF;
constexpr float AIRE_DENS = 10;

enum Tipo : u8 { SOLIDO, POLVO, LIQUIDO, GAS };
enum ModoBorde : u8 { CERRADO, ABIERTO, ENVUELVE };
enum ModoGravedad : u8 { G_UNIFORME, G_CENTRO, G_FUERA, G_CERO };
enum ModoCriatura : u8 { LIBRE, VUELA, NADA, ANDA };
enum Olfato : u8 { H_NADA = 0xFF, H_LUZ = 0xF0, H_CALOR = 0xF1 };  // o el id de un elemento
enum ModoDedo : u8 { D_MUEVE, D_VIERTE, D_EMPUJA, D_ATRAE, D_BORRA, D_EXPLOTA, D_NACE, D_NADA };

struct Elem {
  // Primero lo que lee el bucle caliente; en total 64 bytes, para indexar con un desplazamiento.
  Tipo tipo;
  bool activo;         // hace algo por sí solo
  bool calma;          // rodeado de lo mismo no puede moverse ni reaccionar
  bool interno;        // ...pero sí dar luz o calor, envejecer, latir o cambiar de estado
  u8 dens;             // el aire vale 10: por debajo flota, por encima se hunde
  u8 cae;              // átomos que baja por paso
  u8 fluye;            // alcance lateral de un líquido
  u8 espesa;           // 0..255, probabilidad de quedarse quieto
  u8 resbala;          // 0..255, facilidad para deshacer montones
  u8 vidaN;            // energía que pierde cada vez
  u8 muere;            // en qué se convierte al agotarse
  u8 pulso;
  u16 vidaP;           // con qué probabilidad (sobre 65536); 0 = eterno
  u16 quimica;         // con qué elementos reacciona (un bit por elemento)
  u8 luz, lr, lg, lb;  // cuánta luz da y de qué color
  i16 temp;            // temperatura propia, si conTemp
  i16 calorA, frioA;   // umbrales de cambio de estado
  u8 calorEn, frioEn;  // en qué se convierte; NADIE = no cambia
  bool conTemp, usado;
  bool provisional;    // nombrado pero todavía sin definir
  bool blando;         // follaje: las criaturas lo atraviesan
  bool cambia;         // tiene cambios de estado por temperatura
  u8 brilla, nCol, col[4][3];
  char nombre[14];
  u8 raro;             // lo que le hace dar rodeos en cada paso: casi todo lo que cae o corre, nada
  u8 relleno[2];
};
static_assert(sizeof(Elem) == 64, "Elem debe medir 64 bytes");

enum : u8 {
  RARO_VIVE = 1, RARO_REACCIONA = 2, RARO_CAMBIA = 4,   // vida o pulso; química; cambios de estado
  RARO_SOLIDO = 8, RARO_ESPESO = 16, RARO_BRILLA = 32,    // no se mueve; se mueve a ratos; da luz o tiene su propio calor
};

struct Reac {
  u16 prob;  // sobre 65535 en cada contacto
  u8 a, b;   // en qué se convierten
  u8 max;    // solo si el segundo toca a lo sumo `max` del primero (0 = da igual)
  u8 dir;    // máscara de direcciones relativas a "abajo" (0 = todas)
};
// Si una pareja tiene varias reacciones, `prob` es la suma y los 4 bits altos de `max`
// dicen dónde empieza su lista en `otras`; allí, cuál es la siguiente (0 = no hay más).
constexpr int MAX_OTRAS = 15;

// Reacción con todo un tipo de materia: "acido+solido=vacio+vacio".
struct Comodin {
  u8 a, tipo, c, d, max, dir;
  u16 prob;
  bool suma;
};
constexpr int MAX_COMODIN = 6;

struct Especie {
  char nombre[14];
  bool usada, social, bola;    // bola: se pinta redonda, no a casillas
  ModoCriatura modo;
  u8 col[2][3];
  float vel, frena, caos, ve, junta, gira, peso;
  float vidaP;                 // probabilidad de morir por paso
  u16 en;                      // máscara de elementos por los que se mueve
  u8 come, deja, muere, busca, evita, caza;
  u8 cria, hambre;             // comidas para reproducirse; cuartos de segundo sin comer hasta morir
  u8 luz;
  float tam, escala, radio;    // tamaño pedido, píxeles por casilla del cuerpo y radio final
  u8 nPts, medio;              // medio: mitad del cuerpo, en medias casillas
  i8 base;                     // fila de los pies
  i8 pts[MAX_PUNTOS][3];       // cuerpo en medias casillas: adelante, vientre, tono
  i8 atrae[MAX_ESP];
  u8 figura;                   // 0 nada, 1 fórmula, 2 texto
  Expresion f;
};

// Criatura o átomo en vuelo (esp == BALA lleva un átomo que se posará al chocar).
constexpr u8 BALA = 0xFE;
struct Part {
  Flot x, y, vx, vy;
  // cel: el átomo que lleva una bala, o los cuartos de segundo que una criatura lleva sin
  // comer. ener: comidas acumuladas. fase: para mover colas y alas.
#if defined(__XTENSA__)
  union {
    Octeto<0> esp;
    Octeto<1> cel;
    Octeto<2> ener;
    Octeto<3> fase;
  };
#else
  u8 esp, cel, ener, fase;
#endif
};
static_assert(sizeof(Part) == 20, "Part debe medir 20 bytes");

struct Emisor {
  bool vivo, criatura;
  u8 que;
  Expresion x, y;
  float ritmo, acum, vx, vy, abre, ancho, resta;
};

// Una pieza rígida, con sus pivotes de encaje. x, y: su centro. No es materia: va por encima.
enum EstadoPieza : u8 { P_ESPERA, P_MANO, P_SUELTA, P_PUESTA, P_CAE, P_VUELVE };
struct Pieza {
  float x, y, a, vx, vy, va;
  float casaX, casaY;  // su sitio en la fila de arriba
  float obraX, obraY;  // y en la obra, si está puesta
  float brillo;
  u8 largo, col[3];
  EstadoPieza estado;
  u8 lado, nivel;
};

// Quien las mueve (piezas.cpp). Mide en pivotes desde el borde de cada orilla.
enum FaseAprendiz : u8 { A_NADA, A_ELIGE, A_LLEVA, A_TANTEA, A_CAE, A_DERRUMBE, A_HECHO };
struct Aprendiz {
  FaseAprendiz fase;
  bool tocado, cerrado;
  u8 lado, nivel[2];
  i8 cual, vuelo, punta[2];   // qué pieza lleva, cuánto la hará volar y hasta dónde llega cada lado
  int ancho, quieta;
  int epoca, intentos, fallos, puestas, seguidos;
  float reloj, orillaX[2], orillaY[2], metaX, metaY, manoX, duda, temblor;
  float desvio, cree, pulso;  // lo que se le va la mano, lo que cree que se le va y lo que le tiembla
  Veces si[LARGO_MAX + 1][LARGO_MAX], no[LARGO_MAX + 1][LARGO_MAX];  // veces que vio aguantar y caer cada vuelo
};

// Alguien que vive en la pantalla (habitante.cpp).
constexpr int N_RASGO = 23;      // en qué se fija al juzgar una obra
constexpr int MAX_CASA = 6;      // obras en pie a la vez
constexpr int N_DUDA = 5;        // ideas que compara antes de empezar
constexpr int MAX_FAVORITA = 4;  // las que recuerda aunque ya no existan
constexpr int N_MOTA = 26;       // puñados de materia en el aire
constexpr u8 VENTANA = 0xFE;
enum Proyecto : u8 {
  P_LEVANTA, P_PLANTA, P_LLUEVE, P_VIDA, P_DERRIBA, P_JUEGA, P_DUERME, P_LLAMA, P_MIRA, P_REPARA, P_MUNDO, P_RECOGE,
  P_GESTO, P_LEY, P_DIBUJA, P_VETE, P_ESCONDE, P_MUDA, N_PROYECTO, P_NADA,
  V_CURIOSEA, V_COGE, V_SIGUE, V_POSA, V_BAILA, V_GUION, N_VISITA  // lo que hace de visita (visita.cpp), y cuando lo dirigen
};
constexpr int N_VIEJOS = P_GESTO;  // los que ya había cuando se guardaban recuerdos de la versión 1
enum Clase : u8 { CASA, ESCENA, ARTE, ALQUIMIA, SUENO, N_CLASES };  // de mundos
constexpr float CORAZON_ASOMA = 0.9f, CORAZON_LLENO = 2.1f;  // segundos con el dedo quieto
constexpr int MAX_GESTO = 80, MAX_VISTO = 24, MAX_TRAZO = 40, N_FORMA = 6;
enum Caracter : u8 { OSADIA, SOCIABLE, GENIO, ORDEN, N_CARACTER };
struct Idea { u8 cuerpo, techo, huecos, ancho, alto, m1, m2, m3, azar; };  // en casillas de `lado` átomos
struct Casa {
  Idea idea;
  i16 x, base, plena, queda;  // cuánto llegó a haber y cuánto queda
  float orgullo;
  bool viva;
};
enum ModoMota : u8 { M_LIBRE, M_PONE, M_VUELVE, M_ORO, M_SOPLA };
struct Mota {  // posición en 1/16 de átomo, velocidad en 1/32 por paso y edad en pasos
  i16 x, y, tx, ty;
  i8 vx, vy;
  u8 t, elem, modo;
};
// Lo que sobrevive a un apagón. La placa lo guarda tal cual.
constexpr u8 VERSION_RECUERDOS = 2;
// Las épocas de un artista: le da por algo y le dura unos cuantos mundos.
enum Etapa : u8 { E_NINGUNA, E_COLOR, E_NOCHE, E_CLASE, E_ESPEJO, E_MANIA, E_LETRAS, N_ETAPA };
enum Forma_ : u8 { O_LOBULOS, O_HONDO, O_OJOS, O_GIRO, O_TALLA, O_ADORNO };  // su cuerpo, en seis números
struct Recuerdos {
  u8 version, tono, confianza, nFavorita;
  char nombre[8];
  u8 caracter[N_CARACTER];
  i8 propio[N_RASGO], tuyo[N_RASGO], gusto[N_VIEJOS];
  u8 nota[MAX_FAVORITA];
  Idea favorita[MAX_FAVORITA];
  u16 obras, rotas, mundos, regalos, golpes, caricias;
  // --- desde la versión 2. Lo de arriba no se toca: así quien se guardó entonces sigue siendo el mismo.
  u16 minutos;                                   // los que lleva vivo
  i8 gustoNuevo[N_PROYECTO - N_VIEJOS], clase[N_CLASES];
  i8 mana[MAX_GESTO];                            // qué tal se le da cada gesto, y cómo lo recibes
  u8 visto[MAX_VISTO], iVisto;                   // los últimos mundos, para no repetirse
  u8 forma[N_FORMA];
  u8 etapa, etapaTono, etapaQueda, nTrazo;
  i8 trazo[MAX_TRAZO][2];                        // lo último que has dibujado con el dedo, en % de su tamaño
};
constexpr int RECUERDOS_1 = __builtin_offsetof(Recuerdos, minutos);  // lo que medían antes
struct Habitante {
  Recuerdos r;
  bool vivo, tocaba, despierta, mar, conDia;
  bool fuera;                                                  // no está
  bool invitado;                                               // el mundo no es suyo: lo mira y juega, pero no manda en él
  u16 suelo;                                                   // de qué es aquí la tierra firme; 0: no hay
  u8 clase, salida, llamado, nTrazo, iDicha;
  i16 antojo, antojoGesto, gesto;                              // el mundo y el gesto que se le han metido en la cabeza; el último
  u8 saluda, proyecto, ultimo, penultimo, fase, modo, piensa, estrellas, lado;
  i8 toco, peor, rota, nueva;
  u16 guarda, basura;                                          // materias que no debe olvidar ahora; las que sobran
  float aburre, solo, cansa, rabia, miedo, animo, confianza;   // 0..1
  Gusto propio[N_RASGO], tuyo[N_RASGO], capricho[N_RASGO];     // su gusto, el que te supone y el antojo de hoy
  Gusto gusto[N_PROYECTO], ganas[N_PROYECTO], ganasClase[N_CLASES];
  float x, y, vx, vy, tx, ty, mx, my, ojoX, ojoY;              // dónde está, adónde va y qué mira
  float zoom, zoomMeta, sueno, pestaneo, caricia, late, golpe, susto;
  float visible, visibleMeta, asoma, giro;                     // cuánto se le ve; segundos que asoma los ojos
  float reloj, espera, edad, dura, dia, noche, claro;          // claro: la LUZ que ha pedido el mundo
  float vuelve, presente, cambioAntes, variedadAntes, salaAntes;
  float trazoPaso, trazoX, trazoY;
  float tocaT, pulsos, ausente, tuX, regaloX, regaloY, regaloT, oro;
  int roto, dado, cursor, sitioX, sitioY, id[5];
  Idea idea, duda[N_DUDA];
  i16 dudaX[N_DUDA], dudaY[N_DUDA];
  Casa casa[MAX_CASA];
  Mota mota[N_MOTA];
  u8 cielo[3][3];
  char voz[72];
  char cosa[14];                                               // de lo que está hablando ($X)
  u8 lleva, nLleva;                                            // de visita: un puñado de algo, y cuántos granos
  i16 frotaX, frotaY;
  i16 tras;                                                    // la criatura a la que sigue
  Gusto juego[N_VISITA - P_NADA];                              // cómo has recibido cada cosa que hace de visita
  float guion, frota;                                          // segundos que le quedan de hacer lo que le dicen; lo que se ha alejado el dedo
  u16 dichas[12];                                              // las últimas frases, para no repetirse
  float vozT, grito, agobio;                                   // agobio: segundos que lleva la placa sin llegar
};

// La pluma: una TRAZA en curso (pluma.cpp). Las medidas van en radios de la figura.
constexpr int N_TINTA = 6;
extern const char* const FIGURAS;
struct Pluma {
  bool viva, doble, pedida;     // pedida: la espera lo que venga detrás en la cola
  u8 fig, sim, por, ritmo, nMat, tinta, mat[N_TINTA];
  i8 sobre;
  int n, k;
  float x0, y0, r, g, a[7];     // dónde, cuánto mide, grosor y los números que la hacen única
  float x, y, vx, vy, px, py;   // lo que lleva entre un punto y otro
  float vaX, vaY;               // por dónde va, en la pantalla
  Azar az;
};
// Celdas que nacen y mueren según sus vecinas (pluma.cpp).
constexpr int MAX_CELDAS = 240;
struct Automata {
  bool vivo, linea;
  u8 que, en, deja, lado, cada, reloj;
  i16 y;
  u16 nacen, siguen;            // un bit por número de vecinas; en una línea, la regla
  float resta;
  u8 antes[MAX_CELDAS / 8], primera[MAX_CELDAS / 8];
};
// Quien se inventa las leyes (gramatica.cpp).
constexpr int N_VAR = 8, N_NIVEL = 6;
struct Inventor {
  Azar az;
  u32 semilla;
  bool vivo, gesto, pedido;
  u8 nivel, veces[N_NIVEL];
  i16 mundo;                    // cuál de los del repertorio, o -1
  const char* donde[N_NIVEL];   // por qué línea va cada norma abierta
  char var[N_VAR][14], primero[14];
  u8 pal[10][3];                // 0 tinta, 1..5 vivos, 6 papel, 7..9 cielo
};

enum TipoRegla : u8 { R_LIBRE, R_CADA, R_TRAS, R_CUANDO, R_TOQUE };
struct Regla {
  TipoRegla tipo;
  bool antes, gesto;  // gesto: la puso uno, y se irá con él
  float cuando;
  Expresion cond;
  u16 ini, largo;  // cuerpo dentro de textoReglas
};

enum TipoEvento : u8 { E_NADA, E_ERROR, E_RESPUESTA, E_TOQUE, E_UNIVERSO, E_NARRA, E_GUSTA };
struct Evento {
  TipoEvento tipo;
  char texto[160];  // E_RESPUESTA: "opción|pregunta". E_TOQUE: "x y" en %. E_GUSTA: "x y lo que hay ahí"
};

struct Signos {        // constantes vitales: lo que "siente" la IA
  float pct[MAX_ELEM + MAX_ESP + N_CUENTAS];  // % de cada elemento, nº de cada criatura, cuentas de quien construye
  float cambio;        // 0..100, qué parte de la materia se está moviendo
  float variedad;      // 0..100, entropía de la mezcla
  float calor;         // temperatura media
  int vivos;
  float quieto;        // segundos seguidos sin que pase casi nada
};

// Una orden PINTA en curso. Se teje fila a fila para que se vea nacer.
enum Forma : u8 {
  F_RECT, F_ELIPSE, F_ANILLO, F_LINEA, F_POLIGONO, F_TERRENO, F_TECHO,
  F_MANCHAS, F_PUNTOS, F_TEXTO, F_FORMULA, F_DIBUJO, F_BROTES, F_ARBOL
};
struct Obra {
  Forma forma;
  u8 que, densidad;
  i8 sobre;       // -1 tapa todo, -2 no tapa sólidos ni polvo; si no, solo reemplaza ese elemento
  u8 n;
  i16 y, y0, y1, x0, x1;
  float p[32];
  int cols, filas;
  Expresion f;
  char txt[MAX_LINEA];  // columnas del texto o casillas del dibujo
};

// Quien usa el motor le da la memoria. `enteros` avisa de que ese bloque solo se leerá y
// escribirá de 32 en 32 bits, por si hay una RAM especial donde ponerlo.
typedef void* (*Reserva)(size_t bytes, bool enteros);

class Motor {
 public:
  // --- vida
  bool iniciar(int ancho, int alto, int maxParticulas, Reserva reserva);
  void semilla(u32 s) { azar.semilla(s); }
  void tick();  // avanza 1/TPS segundos

  // --- lenguaje Génesis
  void linea(const char* s);           // ejecuta una línea ya mismo
  int encolar(const char* s, int n);   // añade texto en streaming; devuelve cuántos bytes cupieron
  int huecoCola() const { return TAM_COLA - 1 - usadoCola(); }
  void vaciaCola();                    // olvida lo que falte por ejecutar
  bool ocupado() const { return usadoCola() > 0 || obraViva || disolucion > 0 || pausa > 0 || pluma.viva || inventor.vivo; }

  // --- persona
  void toque(int x, int y, bool pulsado);
  void ponHora(int h, int m, int s);
  void inclina(float gx, float gy);    // acelerómetro: hacia dónde cae de verdad (0,1 = placa de pie)
  void piensa(bool si) { pensando = si; }  // mientras la IA piensa, una chispa recorre el borde
  bool redonda = false;                // pantalla circular: aparta los textos de las esquinas
  float holgura = 1;                   // pasos que da la placa de los que debería: con menos de 1, va a cámara lenta
  float sala = 100;                    // luz de la habitación, 0..100, si la placa tiene sensor
  bool compania = false;               // que quien vive aquí se pase por todos los universos, también por los que ya tienen lo suyo
  void nogusta();                      // lo han quitado antes de tiempo

  // --- pantalla: rellena `filas` filas desde y0 en RGB565 (invertir = bytes cambiados, para SPI).
  // Puede llamarse desde otro núcleo mientras tick() trabaja: el pintor solo lee, y lo que
  // podría cambiar a medias (criaturas, botones) lo copia antes de usarlo.
  void pintar(int y0, int filas, u16* destino, bool invertir);

  // --- telemetría
  const Signos& signos() const { return sig; }
  bool siguienteEvento(Evento& e);
  const char* nombreUniverso() const { return universo; }
  const char* nombreElem(int i) const { return elem[i].usado ? elem[i].nombre : nullptr; }
  const char* nombreEsp(int i) const { return esp[i].usada ? esp[i].nombre : nullptr; }
  void colorElem(int i, u8* rgb) const;
  Tipo tipoElem(int i) const { return elem[i].tipo; }
  int ancho() const { return w; }
  int alto() const { return h; }
  float tiempo() const { return t; }
  int nParticulas() const { return nPart; }
  const u8* atomos() const { return g; }
  int zancada() const { return S; }
  int memoria() const { return bytesUsados; }

  // --- acceso para pruebas y herramientas
  u8 atomo(int x, int y) const { return g[idx(x, y)]; }
  void ponAtomo(int x, int y, u8 id) { g[idx(x, y)] = nace(id); }
  int buscaElem(const char* nombre, int n) const;
  int buscaEsp(const char* nombre, int n) const;
  float temperaturaEn(int x, int y) const { return T[bloque(x, y)]; }
  bool cumple(const char* formula);         // ¿se cumple? (falso si nombra algo que aquí no existe)
  bool caeAbajo() const { return modoG == G_UNIFORME && gDicho == 64; }
  bool construyendo() const { return apr.fase != A_NADA && apr.fase != A_HECHO; }
  int piezas() const { return nPieza; }
  const Aprendiz& aprendiz() const { return apr; }
  const Pieza& unaPieza(int i) const { return pieza[i]; }
  bool habitado() const { return hab.vivo; }
  float corazon() const { return corazonT; }
  const Habitante& habitante() const { return hab; }
  const Inventor& invento() const { return inventor; }
  const Recuerdos& recuerdos();             // lo que hay que guardar para que mañana sea el mismo
  bool recuerda(const void* r, int n);      // también los de versiones anteriores
  int cuentaHabitante(char* b, int tam) const;
  const char* nombreHecho() const;
  bool conFuerza() const { return hayFuerza; }
  bool preguntando() const { return nOpcion > 0; }

 private:
  // ---- geometría
  int w = 0, h = 0, S = 0;                  // pantalla y zancada de la rejilla
  int nbx = 0, nby = 0, nb = 0;             // bloques de 8
  int nfx = 0, nfy = 0, nf = 0;             // bloques de aire
  int ncx = 0, ncy = 0;                     // casillas de criaturas
  int desp[8];                              // desplazamiento a cada vecino
  int giros[13];                            // lo mismo en redondo, de -2 a 10: para mirar a los lados sin dar la vuelta
  inline int idx(int x, int y) const { return (y + 1) * S + x + 4; }
  inline int bloque(int x, int y) const { return (y >> 3) * nbx + (x >> 3); }
  inline bool dentro(int x, int y) const { return (unsigned)x < (unsigned)w && (unsigned)y < (unsigned)h; }

  // ---- memoria grande
  u8* g = nullptr;                          // los átomos
  u32* mov = nullptr;                       // ya se movió en este paso (anillo de unas 25 filas)
  int mascMov = 0;
  Flot* T = nullptr;                        // temperatura
  u16* ac = nullptr;                        // luz emitida en este paso (rgb)
  u8* luz = nullptr;                        // luz difundida (rgb, 128 = plena)
  u8* cieloA = nullptr;                     // cuánto cielo llega a cada bloque
  u8* opaco = nullptr;
  u8* gAng = nullptr;                       // hacia dónde es "abajo" (256 = vuelta)
  u8* vAng = nullptr;                       // viento: dirección
  u8* vMag = nullptr;                       // viento: fuerza en 1/32 px por paso
  Flot *ux = nullptr, *uy = nullptr, *pres = nullptr, *aux = nullptr, *auy = nullptr;
  Flot *fx = nullptr, *fy = nullptr;        // campo de fuerza escrito por la IA
  Part* part = nullptr;
  u16* sigue = nullptr;
  u16* cabeza = nullptr;
  i16* alturas = nullptr;                   // relieve de la obra en curso
  int* filaL = nullptr;                     // luz y cielo de la pareja de filas que se pinta
  int filaLista = -1;
  u32 cieloRB = 0, cieloG = 0;              // el cielo de esa pareja, sin luces, en 8.8
  i8 ola[72];                               // vaivén de la luz en el agua, en esa pareja
  int maxPart = 0, nPart = 0;
  u8 lejos = 0;  // máscara de las especies que miran más allá de lo que tocan
  int bytesUsados = 0;

  // ---- leyes
  Elem elem[MAX_ELEM];
  Reac reac[MAX_ELEM][MAX_ELEM], otras[MAX_OTRAS];
  Comodin comodin[MAX_COMODIN];
  int nComodin = 0;
  Especie esp[MAX_ESP];
  Emisor emisor[MAX_EMISOR];
  Regla regla[MAX_REGLA];
  static constexpr int TAM_REGLAS = 3072;
  char textoReglas[TAM_REGLAS];
  int usadoReglas = 0;
  char universo[40];
  bool vivoUniverso = false, sinCompania = false;  // sinCompania: aquí no quiere a nadie

  // ---- ambiente
  ModoGravedad modoG = G_UNIFORME;
  float gAngulo = 64, gFuerza = 1, gcx = 0, gcy = 0;
  float gDicho = 64, gGiro = 0;             // lo que manda el universo y lo que gira la placa
  u8 gLenta = 0, gExtra = 0;                // gravedad débil: a veces no cae; fuerte: cae más lejos
  ModoBorde borde = CERRADO;
  float ambiente = 1, ambienteMeta = 1;
  float tAmb = 20;
  bool climaDicho = false;
  float cielo[3][3], cieloMeta[3][3];
  int nEstrellas = 0;
  u16 estrella[MAX_ESTRELLAS][2];
  u8 espejo = 0;
  Expresion fuerzaX, fuerzaY;
  bool hayFuerza = false, aireVivo = false;
  float temblor = 0, temblorFuerza = 0;
  float destello[3];
  int sacudeX = 0;

  // ---- tiempo y azar
  Azar azar;
  u32 nTick = 0;
  float t = 0;
  int hh = 0, mm = 0, ss = 0;
  float relojAc = 0;
  bool conHora = false;

  // ---- dedo
  bool dedoAbajo = false;
  int dedoX = 0, dedoY = 0, dedoPX = 0, dedoPY = 0;
  float toqueX = 50, toqueY = 50;
  ModoDedo dedoModo = D_MUEVE;
  u8 dedoQue = 0;
  float dedoR = 6;
  u32 dedoTick = 0;
  // Dejar el dedo quieto encima de algo es decir «esto me gusta»: sale un corazón, y mientras se
  // llena el dedo no hace otra cosa.
  float quietoT = 0, corazonT = 0;          // lo que lleva quieto; lo que le queda al corazón ya dado
  i16 quietoX = 0, quietoY = 0, corazonX = 0, corazonY = 0;
  bool corazonDado = false;                 // uno por cada vez que se apoya
  bool quieta() const { return quietoT > CORAZON_ASOMA; }

  // ---- cola de texto que llega en streaming
  static constexpr int TAM_COLA = 2048;
  char cola[TAM_COLA];
  int colaIni = 0, colaFin = 0;
  int usadoCola() const { return (colaFin - colaIni + TAM_COLA) % TAM_COLA; }
  float pausa = 0;
  int disolucion = 0;
  char pendiente[MAX_LINEA];  // el UNIVERSO que espera a que se disuelva el anterior
  Obra obra;
  Obra obraYa;                // la de un reflejo: se pinta de golpe
  bool obraViva = false, tejiendo = false, deCola = false;
  int profundidad = 0;
  float vueltaRep = 0;        // la "i" de REPITE
  bool midiendo = false;      // ensayo de una PINTA: mide hueco y total sin tocar nada
  int medida[2] = {0, 0};

  // ---- piezas rígidas
  Pieza pieza[MAX_PIEZA];
  int nPieza = 0;
  float pivote = 9, altoPieza = 11;
  Aprendiz apr;

  Habitante hab = {};
  Pluma pluma = {};
  Automata automata = {};
  Inventor inventor = {};
  i16 hecho = -1;                           // el último gesto (o final, desde 256)
  bool deGesto = false;                     // lo que se ejecuta ahora viene de un gesto

  // ---- textos superpuestos
  char narra[160];
  float narraT = 0;
  int narraN = 0;
  char titulo[48];
  float tituloT = 0, tituloE = 0;           // segundos que le quedan y que lleva
  char pregunta[96];
  char opcion[3][24];
  int nOpcion = 0;
  float preguntaT = 0;
  bool pensando = false;
  float chispa = 0, chispaS = 0;            // la chispa del borde: brillo y vueltas que lleva
  u16 metas[MAX_META][2];
  int nMetas = 0;

  // ---- signos vitales
  Signos sig;
  u32 censo[MAX_ELEM];
  int censoFila = 0;
  u32 cambios = 0;
  float cambioSuave = 0;
  static constexpr int MAX_EVENTO = 6;
  Evento evento[MAX_EVENTO];
  int evIni = 0, evFin = 0;

  // ---- paleta: r | g<<8 | b<<16 | banderas<<24
  u32 lut[256];
  static constexpr u32 L_EMITE = 0x80000000u, L_GAS = 0x40000000u;
  int tinte[3] = {256, 256, 256};           // el cielo tiñe la luz que reparte (256 = nada)
  bool hayOlas = false;
  u16 mascDensos = 0, mascGases = 0, mascLiquidos = 0, mascBlandos = 0, mascSueltos = 0;

  // ---- estado del bloque que se está simulando (evita releerlo por átomo)
  int bi = 0;
  u8 bAng = 64, bVAng = 0, bVMag = 0, bPar = 0;

  // motor.cpp — materia
  void pasoMateria();
  void pasoPresion();
  void redondea();
  void tramo(int y, int xa, int xb);
  struct Fila;
  void celda(const Fila& z, u8* p, u8 c, const Elem& e);  // siempre dentro de tramo()
  void interior(u8* q, const Elem& e, int b);
  bool cambiaEstado(u8* p, u32 r);
  bool reacciona(int i, u8 id, int j, u8 v, int k);
  bool alBorde(int i, int j, u8 c);
  inline bool movido(int i) const { return mov[(i & mascMov) >> 5] >> (i & 31) & 1; }
  inline void marca(int i) { mov[(i & mascMov) >> 5] |= 1u << (i & 31); }
  void limpiaMov(int y) {  // olvida lo que quedara apuntado de otra fila
    if (y < 0 || y >= h) return;
    for (int q = (y + 1) * S >> 5, b = ((y + 2) * S + 31) >> 5; q < b; q++) mov[q & (mascMov >> 5)] = 0;
  }
  inline u8 nace(int id) {
    if (!id) return 0;
    if (id >= MAX_ELEM && !(id = resuelve(id))) return 0;
    const Elem& e = elem[id];
    if (e.vidaP) return (u8)(id << 4 | (12 + (azar.sig() >> 30)));
    if (e.pulso) return (u8)(id << 4);
    return (u8)(id << 4 | (azar.sig() >> 28));
  }
  void censa();
  void latido();

  // campos.cpp — aire, calor y luz
  void pasoAire();
  void pasoCalor();
  void pasoLuz();
  void pasoCielo();
  void calculaGravedad();
  void vientoEn(float x, float y, float& vx, float& vy) const;

  // criaturas.cpp
  void pasoCriaturas();
  void criatura(int i);
  void anda(Part& p, Especie& e, float ax, float ay);
  bool bala(int i);
  void posaBala(const Part& p);
  void matar(int i);
  int nuevaPart(float x, float y, float vx, float vy, u8 especie, u8 cel);
  void lanza(float x, float y, float vx, float vy, u8 cel) { nuevaPart(x, y, vx, vy, BALA, cel); }
  void pasoEmisores();
  void pasoDedo();
  void explota(float x, float y, float r, int que);
  void excita(float x, float y, float r, int que);
  inline bool pasa(const Especie& e, int x, int y) const {
    return dentro(x, y) && ((e.en | mascGases | mascBlandos) >> (g[idx(x, y)] >> 4) & 1);
  }

  // piezas.cpp
  void ponPiezas(int n, const u8* largos, int nl, const u8 (*col)[3], int nc);
  void quitaPiezas();
  bool aprende();  // falso si no hay piezas o no ve dos orillas a la misma altura
  void pasoPiezas();
  bool choca(float x, float y, float& nx, float& ny, float& d) const;
  int muevePieza(Pieza& p);
  bool buscaOrillas();
  float fe(int l, int o) const;
  float lugar(int s, float u) const;
  void cabe(int l, int s, int& o0, int& o1) const;
  void elige();
  void apunta(int l, int o, bool bien);
  void suceso(bool bien, bool aprendido);
  void recoge(Pieza& p);
  void derrumba();
  void pintaPiezas(int y0, int filas, u16* d, bool inv, bool vuelta);

  // pluma.cpp
  void trazaYa(int fig, float x, float y, float r);
  void pasoPluma();
  int matPluma(float x, float y);
  void gota(float x, float y, float g_, int id);
  void moja(float x, float y, bool raya, float g_, int id);
  void pasoAutomata();

  // gramatica.cpp
  bool inventa(int que, const char* tema, int n, u32 semilla_);
  void pasoInventor();
  void abre(const char* bloque);
  int expande(const char* s, const char* fin, char* d, int n, int tam, Azar& z, int prof);
  void directiva(char* s);
  void empiezaMundo(int k, u32 semilla_);
  bool haceGesto(int k, u32 semilla_);  // k < 0: el que sea
  bool haceFinal(int k, u32 semilla_);
  static int claseMundo(int k);
  static const char* nombreMundo(int k);
  static const char* nombreGesto(int k);
  static int cuantosMundos();
  int buscaMundo(const char* s, int n);
  int buscaGesto(const char* s, int n);
  static int buscaFinal(const char* s);
  static int cuantosGestos();
  int gestoDe(const char* solo, u32 semilla_);  // uno que ahora pueda hacerse; `solo`: entre cuáles
  void paleta(const char* tipo, int n);

  // visita.cpp
  void pasoCorazon();
  void pintaCorazon(int y0, int filas, u16* d, bool inv);
  bool enSuCasa() const { return hab.vivo && !hab.invitado; }
  void vieneDeVisita();
  int escogeVisita();
  void empiezaVisita(int p);
  void pasoVisita();
  void sueltaLoQueLleva();
  int posadero(int x) const;                    // a qué altura se puede sentar ahí
  void guion(int que, float x, float y, int id);  // lo que le manda hacer quien lo dirige
  void sienta(int que);

  // habitante.cpp
  void habita(bool invitado = false);
  void naceHabitante();
  void creceHabitante();
  void pasoHabitante();
  void dedoHabitante();
  void premia(float r);
  void habla(int motivo, float dura);
  bool di(const char* lineas, float dura);      // una de esas líneas, con sus huecos rellenos
  void hazlo(const char* f, int na = 0, int nb_ = 0, int nc = 0, const char* s = nullptr);
  void haceSitio(int cuantos, bool bichos = false);
  int materia(int cual);
  void materiasDe(const Idea& q, int id[5]);
  static int altoTecho(const Idea& q);
  static int casilla(const Idea& q, int i, int j);
  static void rasgos(const Idea& q, float* f);
  Idea ocurrencia();
  float apetece(const Idea& q);
  void aprendeDeTi(const Idea& q, float r);
  void sugiere(int que, float cuanto);
  int firme(int x) const;
  bool buscaSitio(int ancho, int& x0, int& base);
  void echaMota(float x, float y, int tx, int ty, int id, int modo);
  int motasLibres() const;
  void pasoMotas();
  bool ponCasilla(const Idea& q, int x0, int base, int id[5], int& cursor, bool soloHuecos);
  int cuentaCasa(const Casa& z) const;
  int escombro();
  void hunde(Casa& z);
  int escoge();
  void empieza(int p);
  void trabaja();
  void termina(float contento);
  int eligeMundo();
  void nuevoMundo(int k, u32 semilla_);         // borra y empieza otro, sin moverse él
  bool imagina(int k, u32 semilla_);            // y además se pone con ello
  void mundoListo();
  void sigueLaObra();
  bool muestraGesto(int k);                     // lo hace, si puede
  void juzgaGesto();
  void seVa();
  void regresa();
  void pasoAusente();
  void cambiaCuerpo();
  void apuntaTrazo();
  float simpatia(int gesto) const;
  static void colorHabitante(int tono, int v, int* c);
  void tonoHabitante(int* c) const;
  void pintaHabitante(int y0, int filas, u16* d, bool inv, bool vuelta);
  void pintaVoz(int y0, int filas, u16* d, bool inv);

  // pintor.cpp
  void calculaLut();
  int luzAmbiente() const {  // 0..256. El ojo no es lineal: LUZ 30 es penumbra, no negrura
    const float r = raiz(entre(ambiente, 0.0f, 1.0f));
    return (int)((0.09f + 0.91f * r * raiz(r)) * 256.0f);
  }
  void pintaFranja(int y0, int filas, u16* d, bool inv, bool vuelta);
  void preparaFila(int y);
  void pintaFila(int y, u16* d, bool inv);
  void pintaCriaturas(int y0, int filas, u16* d, bool inv, bool vuelta);
  void pintaTextos(int y0, int filas, u16* d, bool inv);
  void pintaChispa(int y0, int filas, u16* d, bool inv);
  int botonera(int& ya, int& yb, int (&x)[4]) const;  // los botones de una pregunta: cuántos y dónde
  void letras(int y0, int filas, u16* d, bool inv, int x, int y, const char* s, int n, int esc, const int* color, int alfa);
  static void mezcla(u16& d, bool inv, int r, int gg, int b, int a);
  int anchoTexto(const char* s, int n, int esc) const;
  int renglones(const char* s, int n, int ancho, int esc, i16 (*r)[2], int maxR) const;

  // genesis.cpp
  void borraTodo(bool conAlguien = false);
  void nuevoUniverso();
  void ponClima(float grados);
  void quitaFuerza();
  void ejecuta(const char* s, int n);
  void pasoCola();
  void pasoReglas();
  void quitaRegla(int i);
  void emite(TipoEvento tipo, const char* texto);
  int asegura(const char* s, int n);
  int resuelve(int cod);
  void completaElem(int id);
  void aplicaComodines(int id);
  void olvidaComodin(const Comodin& c);
  bool ponReaccion(int a, int b, int c, int d, int prob, int max, int dir, bool suma);
  bool sumaReaccion(Reac& r, const Reac& n);
  void borraReaccion(Reac& r);
  void borraElem(int id);
  bool olvidaElem(int id);
  void refrescaMascaras();
  int aseguraEsp(const char* s, int n);
  int siembra(int k, int n, float x, float y, float r);
  Entorno entorno() const;
  void entornoEn(Entorno& e, float px, float py) const;
  int interpola(const char* s, int n, char* d, int tam);
  Obra& pideObra();
  void empiezaObra(Obra& o);
  void avanzaObra();
  int tejeFila(Obra& o, int y);
  bool suelo_(int x, int y, int salvo) const {  // ¿hay tierra firme aquí?
    if (!dentro(x, y)) return false;
    const int id = g[idx(x, y)] >> 4;
    return id && id != salvo && elem[id].tipo <= POLVO && !elem[id].blando;
  }
  friend struct Interprete;
};

// Descodifica un carácter UTF-8 y avanza. Devuelve 0 al final.
int leeUtf8(const char*& s, const char* fin);
struct Glifo;
const Glifo* glifo(int codigo);

}  // namespace demiurgo
