// Demiurgo · enlace.cpp — la conversación con el cerebro.
//
// Por TCP o por USB viajan las mismas líneas de texto. La placa busca al cerebro sola: grita
// «DEMIURGO?» por la red local y se conecta a quien conteste. Si no conoce ninguna WiFi, abre
// la suya para que la configures desde el móvil. Esta tarea nunca toca el motor: deja lo que
// llega en un búfer y la simulación lo recoge cuando le viene bien.
#include "placa.h"
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_mac.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <freertos/message_buffer.h>
#include <freertos/stream_buffer.h>
#if defined(EMULADOR)
#include "red_emulada.h"  // QEMU no tiene radio: una tarjeta de red hace sus veces
#define WiFi wifiEmulada
#else
constexpr int PRISA = 1;
#endif

constexpr int PUERTO_TCP = 7778, PUERTO_UDP = 7779;
constexpr uint32_t SIN_WIFI = 30000 / PRISA;     // sin encontrarla este tiempo, se abre el portal
constexpr uint32_t BUSCA_WIFI = 45000 / PRISA;   // y cada tanto se vuelve a buscar
constexpr uint32_t PORTAL = 900000;              // pasado este tiempo ya no se anuncia
constexpr int MAX_RENGLON = 640;

char nombrePlaca[20] = "demiurgo";
TaskHandle_t tareaEnlace = nullptr;
static StreamBufferHandle_t entrada = nullptr;     // del cerebro al motor
static MessageBufferHandle_t salida = nullptr;     // de la placa al cerebro, línea a línea
static MessageBufferHandle_t fotos = nullptr;      // las filas de la foto, que pueden esperar
// Los tres búferes viven en los 8 KB de RAM lenta del reloj, que casi nadie usa.
RTC_NOINIT_ATTR static uint8_t memEntrada[1025], memSalida[2049], memFotos[1101];
static StaticStreamBuffer_t cajaEntrada;
static StaticMessageBuffer_t cajaSalida, cajaFotos;
static SemaphoreHandle_t turno = nullptr;          // salida la usan dos tareas
static volatile bool conectado = false, porSerie = false, quierePortal = false;
static char estadoRed[80] = "sin WiFi configurada";

bool escuchan() { return conectado || porSerie; }
void hablaPorSerie(bool si) { porSerie = si; }
const char* cuentaRed() { return estadoRed; }

bool leeCerebro(char& c) { return entrada && xStreamBufferReceive(entrada, &c, 1, 0) == 1; }

static void entrega(const char* s, size_t n) {
  // Por el USB sale todo menos los signos, que solo interesan a un cerebro.
  if (porSerie || s[0] != 'S') Serial.write((const uint8_t*)s, n);
  if (conectado && xSemaphoreTake(turno, pdMS_TO_TICKS(50))) {
    xMessageBufferSend(salida, s, n, s[0] == 'S' ? 0 : pdMS_TO_TICKS(80));
    xSemaphoreGive(turno);
  }
}
void dice(const char* fmt, ...) {
  char b[MAX_RENGLON];
  va_list a;
  va_start(a, fmt);
  int n = vsnprintf(b, sizeof b - 1, fmt, a);
  va_end(a);
  n = constrain(n, 0, (int)sizeof b - 2);
  for (int k = 0; k < n; k++)
    if (b[k] == '\n') b[k] = ' ';
  b[n++] = '\n';
  entrega(b, n);
}
bool diceFila(const char* s, size_t n) {
  if (porSerie) Serial.write((const uint8_t*)s, n);
  if (conectado) return xMessageBufferSend(fotos, s, n, pdMS_TO_TICKS(1500)) == n;
  return porSerie;
}

// Algo que decirle a la persona en la pantalla: es una línea de Génesis más, y no puede caer en
// mitad de otra que esté llegando.
static bool entera = true;
static bool narra(const char* s) {
  return entera && xStreamBufferSend(entrada, s, strlen(s), pdMS_TO_TICKS(100));
}

// ---------------------------------------------------------------- portal
static WebServer* web = nullptr;
static WiFiUDP* dns = nullptr;
static char clavePortal[9];
static uint32_t portalDesde = 0, aviso = 0;
static bool portalPedido = false;  // lo abrió la persona, y no que la WiFi haya fallado

static const char PAGINA[] = R"HTML(<!doctype html><html lang=es><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1"><title>Demiurgo</title>
<style>body{font:17px/1.45 system-ui,sans-serif;background:#f4c21d;color:#1d1a10;margin:0;padding:24px}main{max-width:26em;margin:auto}h1{margin:0 0 .2em}label{display:block;margin:1em 0 .3em;font-weight:600}
input{box-sizing:border-box;width:100%;font:inherit;padding:12px;border:2px solid #1d1a10;border-radius:8px;background:#fffaf0}button{font:inherit;font-weight:700;margin-top:1.4em;padding:13px 22px;border:0;border-radius:8px;background:#1d1a10;color:#f4c21d}small{display:block;margin-top:.3em}</style>
<main><h1>Demiurgo</h1><p>Dile a la placa cuál es tu WiFi (de 2,4 GHz). Lo demás lo encuentra sola.</p><form method=post action=/guarda>
<label for=r>Red</label><input id=r name=red list=redes required maxlength=32 autocapitalize=off autocomplete=off><datalist id=redes>%REDES%</datalist>
<label for=c>Contraseña</label><input id=c name=clave type=password maxlength=63>
<label for=b>Dónde está el cerebro (opcional)</label><input id=b name=cerebro maxlength=63 placeholder="se busca solo" autocapitalize=off autocomplete=off><small>La IP del ordenador donde lo ejecutas, si no aparece solo.</small>
<input type=hidden name=zona id=z><button>Conectar</button></form></main><script>z.value=-new Date().getTimezoneOffset()</script>)HTML";

static String sinHtml(String s) {
  s.replace("&", "&amp;"), s.replace("<", "&lt;"), s.replace("\"", "&quot;");
  return s;
}
static void sirvePortada() {
  const char* const corte = strstr(PAGINA, "%REDES%");
  web->setContentLength(CONTENT_LENGTH_UNKNOWN);  // a trozos: la página entera no cabe dos veces en RAM
  web->send(200, "text/html; charset=utf-8", "");
  web->sendContent(PAGINA, corte - PAGINA);
  const int n = WiFi.scanComplete();
  for (int k = 0; k < n && k < 15; k++) web->sendContent("<option value=\"" + sinHtml(WiFi.SSID(k)) + "\">");
  web->sendContent(corte + 7, strlen(corte + 7));
  web->sendContent("");
}
// Un DNS de juguete: se pregunte lo que se pregunte, la respuesta es esta placa. Así el
// móvil cree que hay que iniciar sesión y abre la página él solo.
static void contestaDns() {
  static uint8_t b[300];
  while (dns->parsePacket() > 0) {
    int n = dns->read(b, sizeof b - 16);
    if (n < 17 || (b[2] & 0x80)) continue;
    int fin = 12;
    while (fin < n && b[fin]) fin += b[fin] + 1;  // salta el nombre preguntado
    fin += 5;
    if (fin > n) continue;
    const IPAddress yo = WiFi.softAPIP();
    const uint8_t r[16] = {0xC0, 12, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4, yo[0], yo[1], yo[2], yo[3]};
    const bool ipv4 = b[fin - 3] == 1;
    b[2] = 0x84, b[3] = 0, b[4] = 0, b[5] = 1, b[6] = 0, b[7] = ipv4, b[8] = b[9] = b[10] = b[11] = 0;
    if (ipv4) memcpy(b + fin, r, 16);
    dns->beginPacket(dns->remoteIP(), dns->remotePort());
    dns->write(b, fin + (ipv4 ? 16 : 0));
    dns->endPacket();
  }
}
static void recibeAjustes() {
  strlcpy(ajustes.red, web->arg("red").c_str(), sizeof ajustes.red);
  strlcpy(ajustes.clave, web->arg("clave").c_str(), sizeof ajustes.clave);
  String c = web->arg("cerebro");
  c.trim();
  strlcpy(ajustes.cerebro, c.c_str(), sizeof ajustes.cerebro);
  ajustes.zona = constrain((int)web->arg("zona").toInt(), -840, 840);
  guardaAjustes();
  web->send(200, "text/html; charset=utf-8", "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><body style='font:18px system-ui;background:#f4c21d;padding:24px'><h1>Hecho</h1><p>La placa se reinicia y se conecta. Ya puedes volver a tu WiFi.</p>");
  delay(800);
  ESP.restart();
}
void abrePortal() { quierePortal = true; }

// La WiFi de Arduino pide búferes para descargar vídeo; aquí viajan cuatro líneas de texto.
// El enlazador desvía su arranque por aquí (-Wl,--wrap) para que no se coma la memoria.
extern "C" esp_err_t __real_esp_wifi_init(const wifi_init_config_t*);
extern "C" esp_err_t __wrap_esp_wifi_init(const wifi_init_config_t* c) {
  wifi_init_config_t w = *c;
#if !defined(BOARD_HAS_PSRAM)
  w.static_rx_buf_num = 4;
  w.dynamic_rx_buf_num = 10;
  w.dynamic_tx_buf_num = 10;
  w.ampdu_rx_enable = 0;
  w.ampdu_tx_enable = 0;
#endif
  return __real_esp_wifi_init(&w);
}

static void conecta() { WiFi.begin(ajustes.red, ajustes.clave[0] ? ajustes.clave : nullptr); }

static void montaPortal(bool pedido) {
  portalPedido = pedido;
  portalDesde = millis();
  aviso = 0;
  if (web) return;  // ya lo estaba: que vuelva a decir la clave
  // La clave se ve en la pantalla: solo quien está delante puede configurar la placa.
  snprintf(clavePortal, sizeof clavePortal, "%08u", (unsigned)(esp_random() % 100000000u));
  WiFi.mode(ajustes.red[0] ? WIFI_AP_STA : WIFI_AP);
  // Mientras busca una WiFi que no aparece, la radio salta de canal y echa al móvil de la nuestra:
  // así no habría quien la configurase. Que deje de insistir; ya la buscaremos de vez en cuando.
  if (ajustes.red[0] && WiFi.status() != WL_CONNECTED) WiFi.setAutoReconnect(false), WiFi.disconnect();
  WiFi.softAP("Demiurgo", clavePortal, 1, 0, 2);
  WiFi.scanNetworks(true);
  dns = new WiFiUDP;
  dns->begin(53);
  web = new WebServer(80);
  web->on("/guarda", HTTP_POST, recibeAjustes);
  web->onNotFound([] {
    if (web->uri() == "/" || web->hostHeader() == WiFi.softAPIP().toString()) return sirvePortada();
    web->sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");  // así el móvil abre la página solo
    web->send(302, "text/plain", "");
  });
  web->begin();
  snprintf(estadoRed, sizeof estadoRed, "portal abierto: WiFi Demiurgo, clave %s", clavePortal);
  dice("I %s", estadoRed);
}
static void cierraPortal() {
  web->stop(), dns->stop();
  delete web;
  delete dns;
  web = nullptr, dns = nullptr;
  WiFi.softAPdisconnect(true);
  WiFi.setAutoReconnect(true);
  dice("I portal cerrado");
}
static void atiendePortal(bool hay) {
  static uint32_t busca = 0;
  contestaDns();
  web->handleClient();
  const uint32_t ya = millis(), lleva = ya - portalDesde;
  // Si se abrió porque faltaba la WiFi, sobra en cuanto vuelve. Si lo pidió alguien, espera.
  if (hay && (!portalPedido || lleva > PORTAL)) return cierraPortal();
  // Se busca solo si no hay un móvil dentro, a medio configurar.
  if (!hay && ajustes.red[0] && lleva > BUSCA_WIFI && ya - busca > BUSCA_WIFI && !WiFi.softAPgetStationNum()) busca = ya, conecta();
  // El aviso sale al abrirlo (tras la entradilla) y dos veces más; luego no molesta.
  if ((!aviso || ya - aviso > 300000) && ya > 9000 && lleva < PORTAL && !enCarta()) {
    char red[33], b[260];
    strlcpy(red, ajustes.red, sizeof red);
    for (char* p = red; *p; p++)
      if (*p == '"' || (uint8_t)*p < ' ') *p = '\'';
    // La clave, en grande, que en una pantalla pequeña la frase no cabe entera. La primera vez
    // dura lo que se tarda en sacar el móvil y teclearla.
    const int dura = aviso ? 20 : 50, n = snprintf(b, sizeof b, "TITULO \"%s\" %d\n", clavePortal, dura);
    if (hay || !red[0]) snprintf(b + n, sizeof b - n, "DI \"Es la clave de la WiFi Demiurgo. Únete desde el móvil para darme una mente.\" %d\n", dura);
    else snprintf(b + n, sizeof b - n, "DI \"Es la clave de la WiFi Demiurgo: únete desde el móvil si la tuya ha cambiado. No encuentro %s.\" %d\n", red, dura);
    if (narra(b)) aviso = ya;
  }
}

// ---------------------------------------------------------------- cerebro
static WiFiClient enchufe;
static WiFiUDP megafono;

static bool buscaCerebro(IPAddress& ip, uint16_t& puerto) {
  puerto = PUERTO_TCP;
  if (ajustes.cerebro[0]) {  // dicho a mano
    char b[64];
    strlcpy(b, ajustes.cerebro, sizeof b);
    if (char* p = strchr(b, ':')) *p = 0, puerto = atoi(p + 1);
    return ip.fromString(b) || WiFi.hostByName(b, ip) == 1;
  }
  static bool abierto = false;
  if (!abierto) abierto = megafono.begin(PUERTO_UDP);
  megafono.beginPacket(IPAddress(255, 255, 255, 255), PUERTO_UDP);
  megafono.print("DEMIURGO?");
  megafono.endPacket();
  for (int k = 0; k < 20; k++) {
    delay(50);
    while (megafono.parsePacket() > 0) {  // también oímos nuestro propio grito: se ignora
      char b[24] = "";
      const int n = megafono.read(b, sizeof b - 1);
      b[max(n, 0)] = 0;
      int p;
      if (sscanf(b, "DEMIURGO %d", &p) == 1) {
        ip = megafono.remoteIP();
        puerto = p;
        return true;
      }
    }
  }
  return false;
}

static void cuelga() {
  enchufe.stop();
  conectado = false;
  if (!entera) entera = true, narra("\n");  // lo que quedó a medias acaba aquí
  strlcpy(estadoRed, "con WiFi, buscando el cerebro", sizeof estadoRed);
}
static void conversa() {
  static uint32_t intento = 0, ultimaVoz = 0;
  if (!conectado) {
    if (intento && millis() - intento < 4000) return;
    intento = millis() | 1;
    IPAddress ip;
    uint16_t puerto;
    if (!buscaCerebro(ip, puerto) || !enchufe.connect(ip, puerto, 2500)) return;
    enchufe.setNoDelay(true);
    xMessageBufferReset(salida);
    xMessageBufferReset(fotos);
    conectado = true;
    ultimaVoz = millis();
    snprintf(estadoRed, sizeof estadoRed, "hablando con el cerebro en %s:%u", ip.toString().c_str(), puerto);
    dice("I %s", estadoRed);
    xStreamBufferSend(entrada, "\n!hola\n", 7, pdMS_TO_TICKS(500));  // que la simulación se presente
    return;
  }
  if (!enchufe.connected() || millis() - ultimaVoz > 40000) return cuelga();
  static uint8_t b[MAX_RENGLON];
  // Lo que dice el cerebro, según quepa: si no cabe, TCP lo hace esperar.
  size_t hueco = xStreamBufferSpacesAvailable(entrada);
  int n = min((int)min(hueco, sizeof b), enchufe.available());
  if (n > 0 && (n = enchufe.read(b, n)) > 0) {
    xStreamBufferSend(entrada, b, n, 0);
    entera = b[n - 1] == '\n';
    ultimaVoz = millis();
  }
  // Y lo que cuenta la placa, siempre líneas enteras.
  for (int k = 0; k < 8; k++) {
    size_t m = xMessageBufferReceive(salida, b, sizeof b, 0);
    if (!m) m = xMessageBufferReceive(fotos, b, sizeof b, 0);
    if (!m) break;
    if (enchufe.write(b, m) != m) return cuelga();
  }
}

// ---------------------------------------------------------------- caídas
// Encender la radio es el mayor tirón de corriente que da la placa. Con un cable flojo se apaga, y
// al volver en sí lo intenta otra vez, sin fin. A la segunda caída seguida se queda sin radio, que
// lo demás funciona sin ella, hasta que se la pidan (!portal, !wifi, el botón) o se desenchufe.
RTC_NOINIT_ATTR static uint32_t caidas;  // sobrevive a los reinicios, no a los apagones
static const char* deQueCae() {
#if defined(EMULADOR)
  caidas = fusible() >> 4;  // las que quiera la prueba
  return caidas ? "me falta corriente" : nullptr;
#else
  const char* q = nullptr;
  switch (esp_reset_reason()) {
    case ESP_RST_BROWNOUT: q = "me falta corriente"; break;
    case ESP_RST_PANIC: q = "me da un fallo"; break;
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: q = "me quedo atascada"; break;
    default: break;
  }
  caidas = !q ? 0 : caidas < 9 ? caidas + 1 : 1;
  return q;
#endif
}
static void esperaPermiso(const char* deQue) {
  char b[130];
  snprintf(estadoRed, sizeof estadoRed, "sin WiFi: al encenderla %s", deQue);
  dice("I %s", estadoRed);
  snprintf(b, sizeof b, "DI \"Sigo sin WiFi: al encenderla %s.%s\" 15\n", deQue, strstr(deQue, "corriente") ? " Prueba con otro cable." : "");
  for (bool dicho = false; !quierePortal; delay(50))
    if (!dicho && millis() > 9000) dicho = narra(b);  // tras la entradilla
}

static void enlace(void*) {
  if (const char* deQue = deQueCae()) {
    delay(1000);  // que la placa se presente antes
    if (caidas > 1) esperaPermiso(deQue);
    else dice("I vengo de una caída: %s", deQue);
  }
  const uint32_t desde0 = millis();
  uint32_t desde = desde0;  // la última vez que hubo WiFi
  bool habia = false;
  if (ajustes.red[0]) {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(nombrePlaca);
    WiFi.setAutoReconnect(true);
    conecta();
    snprintf(estadoRed, sizeof estadoRed, "conectando con la WiFi %s", ajustes.red);
  } else {
    quierePortal = true;
  }
  for (;;) {
    const bool hay = WiFi.status() == WL_CONNECTED;
    if (hay && !habia) {
      configTime(ajustes.zona * 60, 0, "pool.ntp.org", "time.google.com");
      strlcpy(estadoRed, "con WiFi, buscando el cerebro", sizeof estadoRed);
      dice("I conectada a %s como %s", ajustes.red, WiFi.localIP().toString().c_str());
    } else if (!hay && habia) {
      cuelga();
      snprintf(estadoRed, sizeof estadoRed, "sin WiFi: %s no aparece", ajustes.red);
    }
    habia = hay;
    if (caidas && millis() - desde0 > 60000) caidas = 0;  // aguanta
    if (quierePortal) quierePortal = false, montaPortal(true);
    if (web) atiendePortal(hay);
    if (hay) {
      desde = millis();
      conversa();
      // El reloj de internet, si el cerebro no ha dado ya la hora
      static uint32_t reloj = 0;
      if (!conectado && (!reloj || millis() - reloj > 600000)) {
        struct tm h;
        if (getLocalTime(&h, 5)) {
          reloj = millis();
          char b[24];
          snprintf(b, sizeof b, "!hora %d:%d:%d\n", h.tm_hour, h.tm_min, h.tm_sec);
          narra(b);
        }
      }
    } else if (ajustes.red[0] && !web && millis() - desde > SIN_WIFI) {
      montaPortal(false);  // ¿ha cambiado la WiFi, o está apagado el router?
    }
    vTaskDelay(pdMS_TO_TICKS(conectado ? 8 : 30));
  }
}

void abreEnlace() {
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(nombrePlaca, sizeof nombrePlaca, "demiurgo-%02x%02x", mac[4], mac[5]);
  entrada = xStreamBufferCreateStatic(sizeof memEntrada - 1, 1, memEntrada, &cajaEntrada);
  salida = xMessageBufferCreateStatic(sizeof memSalida - 1, memSalida, &cajaSalida);
  fotos = xMessageBufferCreateStatic(sizeof memFotos - 1, memFotos, &cajaFotos);
  turno = xSemaphoreCreateMutex();
#if defined(EMULADOR)
  enciendeRedEmulada();
#endif
  if (!entrada || !salida || !fotos || !turno) return;
  xTaskCreatePinnedToCore(enlace, "enlace", 6144, nullptr, 2, &tareaEnlace, 0);
}
