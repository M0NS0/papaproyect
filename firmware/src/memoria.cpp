// Demiurgo · memoria.cpp — lo que la placa recuerda sin luz: ajustes y universos.
//
// Los universos de fábrica van dentro del programa. Los que crea la IA y la persona decide
// guardar van a la flash como texto (menos de 3 KB cada uno) y entran en la misma ronda.
#include "placa.h"
#include <LittleFS.h>
#include <Preferences.h>
#include <bitset>
#include "universos.h"  // generado por herramientas/datos.py

Ajustes ajustes = {"", "", "", -1, 100, 60, false, {0}};
static Preferences cajon;

void abreAjustes() {
  cajon.begin("demiurgo", false);
  Ajustes a;
  if (cajon.getBytesLength("ajustes") == sizeof a && cajon.getBytes("ajustes", &a, sizeof a) == sizeof a) ajustes = a;
  ajustes.red[32] = ajustes.clave[64] = ajustes.cerebro[63] = 0;
}
void guardaAjustes() { cajon.putBytes("ajustes", &ajustes, sizeof ajustes); }

// ---------------------------------------------------------------- estantería
constexpr int MAX_GUARDADOS = 40, MAX_BYTES = 6000;
static bool hayDisco = false;
static int nGuardados = 0;
static char actual[32] = "";      // el universo que cargó la placa ("" = lo dictó alguien)
static const char* rollo = nullptr;  // de fábrica: lo que queda por dictar
static File libro;                // guardado: lo mismo, desde la flash
static File cuaderno;             // el que se está guardando
static char cuadernoId[32];
static int cuadernoBytes = 0;     // LittleFS no actualiza size() hasta cerrar el archivo
static std::bitset<N_DE_FABRICA + MAX_GUARDADOS> vistos;  // los que han salido ya en esta ronda
static int ultimo = 0;
uint32_t dictado = 0;

static bool limpiaId(const char* s, char* d) {
  int n = 0;
  for (; *s && *s > ' ' && n < 30; s++)
    if (isalnum((unsigned char)*s) || *s == '-' || *s == '_') d[n++] = tolower(*s);
  d[n] = 0;
  return n > 0;
}
static String ruta(const char* id) { return String("/u/") + id + ".gen"; }

static bool nombreGuardado(int k, char* d) {
  if (!hayDisco) return false;
  File dir = LittleFS.open("/u");
  for (File f = dir.openNextFile(); f; f = dir.openNextFile())
    if (k-- == 0) {
      String n = f.name();
      n = n.substring(n.lastIndexOf('/') + 1);
      if (n.endsWith(".gen")) n.remove(n.length() - 4);
      return limpiaId(n.c_str(), d);
    }
  return false;
}
static void cuentaDisco() {
  nGuardados = 0;
  char b[32];
  while (nGuardados < MAX_GUARDADOS && nombreGuardado(nGuardados, b)) nGuardados++;
}
void abreMemoria() {
  hayDisco = LittleFS.begin(true);
  if (!hayDisco) return;
  LittleFS.mkdir("/u");
  cuentaDisco();
}

void callaMemoria() {
  rollo = nullptr;
  if (libro) libro.close();
  actual[0] = 0;
}
// Un archivo abierto no se puede borrar ni sustituir.
static void suelta(const char* id) {
  if (!strcmp(id, actual)) callaMemoria();
}
bool cargaUniverso(const char* pedido) {
  char id[32];
  if (!limpiaId(pedido, id)) return false;
  const char* texto = nullptr;
  for (auto& u : DE_FABRICA)
    if (!strcmp(u.id, id)) texto = u.texto;
  File f;
  if (hayDisco && LittleFS.exists(ruta(id))) f = LittleFS.open(ruta(id));  // lo guardado manda sobre lo de fábrica
  if (!f && !texto) return false;
  callaMemoria();
  universo.vaciaCola();
  if (f) libro = f;
  else rollo = texto;
  strcpy(actual, id);
  dictado = 0;
  dice("C %s", id);
  return true;
}
void cargaOtro() {
  const int n = N_DE_FABRICA + nGuardados;
  int quedan = n, k = 0;
  for (int i = 0; i < n; i++) quedan -= vistos[i];
  if (quedan <= 0) {  // otra ronda, sin empezar por el que ya está puesto
    vistos.reset();
    vistos.set(ultimo);
    quedan = ultimo < n ? n - 1 : n;
  }
  for (int salta = random(quedan); vistos[k] || salta-- > 0;) k++;
  vistos.set(ultimo = k);
  char id[32];
  if (k < N_DE_FABRICA) cargaUniverso(DE_FABRICA[k].id);
  else if (nombreGuardado(k - N_DE_FABRICA, id)) cargaUniverso(id);
}

void dictaMemoria() {
  if (rollo) {
    rollo += universo.encolar(rollo, strlen(rollo));
    if (!*rollo && universo.encolar("\n", 1)) rollo = nullptr;
  } else if (libro) {
    char b[128];
    const int n = libro.read((uint8_t*)b, min((int)sizeof b, universo.huecoCola()));
    if (n > 0) universo.encolar(b, n);
    else if (!libro.available() && universo.encolar("\n", 1)) libro.close();
  }
}

// Manda por la red o el USB el texto del universo que está en marcha, si salió de aquí.
void cuentaLeyes() {
  if (!actual[0]) return dice("L");
  auto manda = [](const char* s, int n) {
    while (n && (s[n - 1] == '\r' || s[n - 1] == ' ')) n--;
    if (n) dice("L %.*s", n, s);
  };
  if (hayDisco && LittleFS.exists(ruta(actual))) {
    File f = LittleFS.open(ruta(actual));
    while (f.available()) {
      const String l = f.readStringUntil('\n');
      manda(l.c_str(), l.length());
    }
  } else {
    for (auto& u : DE_FABRICA)
      if (!strcmp(u.id, actual))
        for (const char* s = u.texto; *s;) {
          const char* fin = strchrnul(s, '\n');
          manda(s, fin - s);
          s = *fin ? fin + 1 : fin;
        }
  }
  dice("L");  // una L sola cierra la lista
}
void cuentaUniversos() {
  for (auto& u : DE_FABRICA) dice("I de fábrica: %s", u.id);
  char b[32];
  for (int k = 0; k < nGuardados && nombreGuardado(k, b); k++) dice("I guardado: %s", b);
}

bool guardando() { return cuadernoId[0] != 0; }
bool empiezaGuardar(const char* pedido) {
  if (!hayDisco || !limpiaId(pedido, cuadernoId)) return cuadernoId[0] = 0, false;
  if (nGuardados >= MAX_GUARDADOS && !LittleFS.exists(ruta(cuadernoId))) return cuadernoId[0] = 0, false;
  cuaderno = LittleFS.open("/borrador", "w");
  cuadernoBytes = 0;
  if (!cuaderno) cuadernoId[0] = 0;
  return guardando();
}
void guardaLinea(const char* s) {
  if (cuaderno && cuadernoBytes <= MAX_BYTES) cuadernoBytes += cuaderno.println(s);
}
bool terminaGuardar() {
  if (!guardando()) return false;
  bool bien = cuaderno && cuadernoBytes > 8 && cuadernoBytes <= MAX_BYTES;
  cuaderno.close();
  if (bien) {
    suelta(cuadernoId);
    LittleFS.remove(ruta(cuadernoId));
    bien = LittleFS.rename("/borrador", ruta(cuadernoId));
  }
  cuadernoId[0] = 0;
  cuentaDisco();
  return bien;
}
bool borraUniverso(const char* pedido) {
  char id[32];
  if (!hayDisco || !limpiaId(pedido, id) || !LittleFS.exists(ruta(id))) return false;
  suelta(id);
  if (!LittleFS.remove(ruta(id))) return false;
  cuentaDisco();
  return true;
}
