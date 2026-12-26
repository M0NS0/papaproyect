// Demiurgo · firmware — un universo en la pantalla de un ESP32.
//
// Aquí vive el tiempo: 32 pasos por segundo en el núcleo 1. El otro núcleo pinta y habla.
// Se maneja por tres sitios, y los tres dicen lo mismo, líneas de texto:
//   - el cerebro (cerebro/, con Claude) por WiFi,
//   - la página web o el monitor serie por USB,
//   - la propia placa: el dedo, el botón, la inclinación y el instinto.
// Una línea normal es Génesis y se cumple. Si empieza por ! es una orden para la placa.
#include "placa.h"
#include <WiFi.h>
#if defined(EMULADOR)
#include "red_emulada.h"
#endif

using namespace demiurgo;

Motor universo;
static Instinto instinto;
static volatile bool atento = false;  // hay una mente al otro lado que se ocupa
static uint32_t oido = 0;             // última vez que dijo algo
static Dedo lejano = {false, 0, 0};   // el de quien toca desde la página
static uint32_t lejanoHasta = 0;      // si la página calla de golpe, se levanta solo
static float tps = 0;

#ifndef PIN_BOTON
#define PIN_BOTON 0  // BOOT: lo llevan casi todas
#endif

static bool acompanado() { return atento && escuchan() && millis() - oido < 180000; }

// ---------------------------------------------------------------- lo que cuenta la placa
static void saluda() {
  dice("H id=%s w=%d h=%d v=1 redonda=%d tactil=%d brillo=%d", nombrePlaca, universo.ancho(), universo.alto(), universo.redonda, hayTactil, ajustes.brillo);
  if (universo.nombreUniverso()[0]) dice("U %s", universo.nombreUniverso());
}
static void cuentaSignos() {
  const Signos& s = universo.signos();
  char m[300] = "", c[130] = "";
  int n = 0;
  for (int i = 1; i < MAX_ELEM && n < (int)sizeof m - 26; i++)
    if (universo.nombreElem(i) && s.pct[i] > 0.004f) n += snprintf(m + n, sizeof m - n, "%s%s:%.*f", n ? "," : "", universo.nombreElem(i), s.pct[i] < 1 ? 2 : 0, s.pct[i]);
  n = 0;
  for (int i = 0; i < MAX_ESP && n < (int)sizeof c - 20; i++)
    if (universo.nombreEsp(i) && s.pct[MAX_ELEM + i] > 0) n += snprintf(c + n, sizeof c - n, "%s%s:%d", n ? "," : "", universo.nombreEsp(i), (int)s.pct[MAX_ELEM + i]);
  dice("S t=%d calor=%d cambio=%d quieto=%d vivos=%d sala=%d m=%s s=%s u=%s", (int)universo.tiempo(), (int)s.calor, (int)s.cambio, (int)s.quieto, s.vivos,
       (int)universo.sala, m, c, universo.nombreUniverso());
}
static void cuentaEstado() {
  dice("I %s, %dx%d átomos de %dx%d píxeles, %.0f fotogramas y %.0f pasos por segundo", nombrePlaca, universo.ancho(), universo.alto(), escala, escala, (double)fps, (double)tps);
  dice("I memoria libre %u, mayor hueco %u, mínimo histórico %u; pilas %u %u %u", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
       (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT), (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
       (unsigned)uxTaskGetStackHighWaterMark(nullptr), (unsigned)uxTaskGetStackHighWaterMark(tareaPincel),
       (unsigned)(tareaEnlace ? uxTaskGetStackHighWaterMark(tareaEnlace) : 9999));
  dice("I %s; %s", cuentaRed(), acompanado() ? "hay una mente atenta" : "a su aire, por instinto");
}

// ---------------------------------------------------------------- órdenes para la placa
static const char* const AYUDA[] = {
    "Escribe Génesis y pasa. Por ejemplo: PINTA lava circulo 50 30 12",
    "!siguiente           otro universo de la memoria     !carga nombre   ese universo",
    "!lista               los que hay                     !borra nombre   olvida uno guardado",
    "!guarda nombre       guarda lo que escribas hasta !fin",
    "!wifi \"red\" \"clave\"  conecta con tu WiFi             !portal         configúrala desde el móvil",
    "!cerebro ip[:puerto] dónde está la IA (sin nada: que la busque sola)",
    "!estado   !brillo 0-100   !gira 0-3   !calibra (táctil)   !hora 17:05:00   !reinicia",
};
// Saca una palabra (o un texto entre comillas) y avanza.
static bool palabra(const char*& s, char* d, int tam) {
  while (*s == ' ') s++;
  const char fin = *s == '"' ? *s++ : ' ';
  int n = 0;
  while (*s && *s != fin) {
    if (n < tam - 1) d[n++] = *s;
    s++;
  }
  if (*s) s++;
  d[n] = 0;
  return n > 0 || fin == '"';
}
static void ordena(const char* s, bool porSerie) {
  char q[16], a[65];
  palabra(s, q, sizeof q);
  auto es = [&](const char* n) { return !strcasecmp(q, n); };
  auto numero = [&](int si_no) { return palabra(s, a, sizeof a) ? atoi(a) : si_no; };
  if (es("hola")) {
    if (porSerie) hablaPorSerie(true);
    saluda();
  } else if (es("adios")) {
    if (porSerie) hablaPorSerie(false);
    atento = false;
  } else if (es("late")) {  // solo mantiene viva la conversación
  } else if (es("eco")) {  // «lo de antes ya lo he recogido»: por el cable, el freno de quien dicta
    palabra(s, a, sizeof a);
    dice("O %s", a);
  } else if (es("atento")) atento = numero(1);
  else if (es("piensa")) universo.piensa(numero(1)), dictado = millis();
  else if (es("signos")) {
    const bool callada = porSerie && !escuchan();  // por USB solo salen solos si alguien ha dicho !hola
    if (callada) hablaPorSerie(true);
    cuentaSignos();
    if (callada) hablaPorSerie(false);
  } else if (es("foto")) pideFoto();
  else if (es("leyes")) cuentaLeyes();
  else if (es("olvida")) callaMemoria(), universo.vaciaCola();
  else if (es("siguiente")) cargaOtro();
  else if (es("lista")) cuentaUniversos();
  else if (es("estado")) cuentaEstado();
  else if (es("carga")) {
    if (!palabra(s, a, sizeof a) || !cargaUniverso(a)) dice("I no tengo ese universo; mira !lista");
  } else if (es("guarda")) {
    if (!palabra(s, a, sizeof a) || !empiezaGuardar(a)) dice("I no se puede guardar");
  } else if (es("fin")) dice(terminaGuardar() ? "I guardado" : "I no se ha guardado");
  else if (es("borra")) dice(palabra(s, a, sizeof a) && borraUniverso(a) ? "I olvidado" : "I no tengo ese universo guardado");
  else if (es("hora")) {
    int h = 0, m = 0, g = 0;
    if (palabra(s, a, sizeof a) && sscanf(a, "%d:%d:%d", &h, &m, &g) >= 2) universo.ponHora(h, m, g);
  } else if (es("brillo")) {
    ajustes.brillo = constrain(numero(100), 1, 100);
    ponBrillo(ajustes.brillo);
    guardaAjustes();
  } else if (es("gira")) {
    ajustes.giro = numero(-1);
    ajustes.calibrado = false;
    guardaAjustes();
    ESP.restart();
  } else if (es("calibra")) calibraTactil();
  else if (es("wifi")) {
    if (palabra(s, a, sizeof a)) {
      strlcpy(ajustes.red, a, sizeof ajustes.red);
      ajustes.clave[0] = 0;
      if (palabra(s, a, sizeof a)) strlcpy(ajustes.clave, a, sizeof ajustes.clave);
      guardaAjustes();
      dice("I guardado; reinicio para conectar con %s", ajustes.red);
      delay(200);
      ESP.restart();
    } else dice("I %s", cuentaRed());
  } else if (es("cerebro")) {
    ajustes.cerebro[0] = 0;
    if (palabra(s, a, sizeof a)) strlcpy(ajustes.cerebro, a, sizeof ajustes.cerebro);
    guardaAjustes();
    dice("I cerebro: %s", ajustes.cerebro[0] ? ajustes.cerebro : "el que encuentre en la red");
  } else if (es("portal")) abrePortal();
#if defined(EMULADOR)
  else if (es("router")) routerApagado = !numero(1);
#endif
  else if (es("reinicia")) ESP.restart();
  else if (es("dedo")) {  // !dedo x y pulsa
    lejano.x = numero(0), lejano.y = numero(0);
    if (numero(1)) lejano.pulsa = true, lejanoHasta = millis() + 1200;
    else lejanoHasta = millis() + 70;  // un toque breve también se tiene que notar
  } else
    for (const char* l : AYUDA) dice("I %s", l);
}

// ---------------------------------------------------------------- oídos
// Cada canal junta su línea aparte, para que red y USB no se mezclen.
struct Oido {
  char b[MAX_LINEA + 2];
  int n;
  bool llena;  // una línea entera que todavía no cabe en la cola del motor
};
static Oido red, serie;

static bool cumple(Oido& o, bool porSerie) {
  if (o.b[0] == '!') ordena(o.b + 1, porSerie);
  else if (guardando()) guardaLinea(o.b);
  else if (o.n) {
    if (universo.huecoCola() < o.n + 1) return false;
    const char* s = o.b + strspn(o.b, " \t");
    if (!strncasecmp(s, "UNIVERSO", 8) || !strncasecmp(s, "MUNDO", 5) || !strncasecmp(s, "ESCENA", 6)) callaMemoria();
    o.b[o.n] = '\n';
    universo.encolar(o.b, o.n + 1);
    dictado = millis();
  }
  return true;
}
static void escucha(Oido& o, bool porSerie) {
  for (int tope = 600; tope-- > 0;) {
    if (o.llena) {
      if (!cumple(o, porSerie)) return;
      o.llena = false;
      o.n = 0;
    }
    char c;
    if (porSerie) {
      if (!Serial.available()) return;
      c = Serial.read();
    } else if (!leeCerebro(c)) return;
    if (c == '\r') continue;
    if (c != '\n') {
      if (o.n < MAX_LINEA - 1) o.b[o.n++] = c;
      continue;
    }
    o.b[o.n] = 0;
    o.llena = true;
    oido = millis();
  }
}

// ---------------------------------------------------------------- sentidos
static void siente() {
  // Dedo
  static bool antes = false;
  Dedo d = miraDedo();
  if ((int32_t)(lejanoHasta - millis()) <= 0) lejano.pulsa = false;
  if (!d.pulsa && lejano.pulsa) d = lejano;
  if (d.pulsa || antes) universo.toque(d.x, d.y, d.pulsa);
  antes = d.pulsa;

  // Inclinación: el agua cae hacia donde cae de verdad
  float gx, gy;
  if (miraInclinacion(gx, gy)) universo.inclina(gx, gy);

  // Botón: corto, otro universo; largo, que la IA (o el instinto) haga algo; muy largo, la WiFi
#if !defined(EMULADOR)
  static uint32_t desde = 0;
  static bool larga = false;
  const bool pulsado = digitalRead(PIN_BOTON) == LOW;
  if (pulsado && !desde) desde = millis(), larga = false;
  if (desde && !larga && millis() - desde > 900) {
    larga = true;
    if (acompanado()) dice("B");
    else Instinto::provoca(universo, random(Instinto::cuantos()));
  }
  if (desde && pulsado && millis() - desde > 6000) abrePortal(), desde = millis() + 1000000;
  if (!pulsado && desde) {
    if (!larga && millis() - desde > 30) cargaOtro();
    desde = 0;
  }
#endif

  // Luz de la sala, medida contra la mayor que se ha visto: así vale cualquier sensor
#ifdef PIN_LUZ
  static uint32_t cuando = 0;
  static float tope = 300, suave = 0;
  if (millis() - cuando > 250) {
    cuando = millis();
    const float v = 4095 - analogRead(PIN_LUZ);
    suave = suave ? suave + (v - suave) * 0.3f : v;
    tope = max(tope * 0.99999f, suave);
    universo.sala = 100 * suave / tope;
  }
#endif
}

static void cuentaEventos() {
  Evento e;
  while (universo.siguienteEvento(e)) switch (e.tipo) {
      case E_ERROR: dice("E %s", e.texto); break;
      case E_RESPUESTA: dice("R %s", e.texto); break;
      case E_TOQUE: dice("T %s", e.texto); break;
      case E_UNIVERSO: dice("U %s", e.texto); break;
      default: break;
    }
}

// ---------------------------------------------------------------- vida
void setup() {
  Serial.setRxBufferSize(1024);
  Serial.begin(460800);
  pinMode(PIN_BOTON, INPUT_PULLUP);
  abreAjustes();
  if (!enciendePantalla()) {
    for (;;) {
      Serial.println("I no hay memoria para el universo en esta placa");
      delay(5000);
    }
  }
  universo.semilla(esp_random());
  instinto.semilla(esp_random());
  randomSeed(esp_random());
  abreMemoria();
  abreEnlace();
  saluda();
  // El nombre, hecho de granos de oro, dura lo que tarda en volver la gravedad.
  const char* const INTRO = "UNIVERSO \"\"\nCIELO #020208 #07060f #0d0a18\nGRAVEDAD no\nPINTA oro texto \"DEMIURGO\" 50 40 17\nPAUSA 1.8\n"
                            "LUZ 60\nDESTELLO #ffd890\nGRAVEDAD abajo\nEXPLOTA 50 60 20\nEXPLOTA 25 60 14\nEXPLOTA 75 60 14\nPAUSA 2.6\n";
  universo.encolar(INTRO, strlen(INTRO));
}

void loop() {
  static uint32_t proximo = micros(), segundo = millis(), relevo = 0;
  static int pasos = 0;
  static bool intro = true;

  escucha(serie, true);
  escucha(red, false);
  dictaMemoria();
  siente();
  universo.tick();
  cuentaEventos();
  pasos++;

  if (intro) {  // en cuanto termina la entradilla, el primer universo
    if (universo.tiempo() > 1 && !universo.ocupado()) intro = false, cargaOtro();
  } else {
    // Lo que dicta la mente o la persona se respeta: el instinto calla cinco minutos. Después
    // vuelve a hacer de las suyas y, si el universo se agota, pide relevo a quien esté atento;
    // si nadie releva en 45 segundos, la placa se las apaña.
    const bool alguien = acompanado();
    instinto.discreto = dictado && millis() - dictado < 300000;
    instinto.paciencia = alguien ? 900 : 180;
    if (instinto.paso(universo)) {
      if (!alguien) cargaOtro();
      else if (!relevo) relevo = millis(), dice("Z");
      else if (millis() - relevo > 45000) relevo = 0, cargaOtro();
    } else relevo = 0;
  }

  const uint32_t ya = millis();
  if (ya - segundo >= 2000) {
    tps = pasos * 1000.0f / (ya - segundo);
    pasos = 0;
    segundo = ya;
    if (escuchan()) cuentaSignos();
  }
  // Ritmo: si no llega, el universo va a cámara lenta en vez de a tirones.
  proximo += 1000000 / TPS;
  const int32_t falta = (int32_t)(proximo - micros());
  if (falta < -100000) proximo = micros();
  delay(falta > 1000 ? falta / 1000 : 1);
}
