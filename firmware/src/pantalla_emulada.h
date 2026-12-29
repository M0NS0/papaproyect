// Demiurgo · pantalla_emulada.h — una pantalla de mentira para el emulador.
//
// QEMU no tiene pantalla. Este bus se hace pasar por el controlador de una: dice quién es,
// entiende las órdenes que importan (ventana, postura, colores, dormir) y guarda una miniatura
// de lo que se vería en el cristal. Así se prueba sin placa que el firmware la reconoce, la
// despierta sin prisas, la orienta bien y acierta con el dedo. Lo que no prueba son los cables.
#pragma once
#include <soc/efuse_reg.h>

uint32_t fusible() { return REG_READ(EFUSE_BLK3_RDATA0_REG); }

struct Cristal {
  static constexpr int CELDA = 8, ANCHO = 240 / CELDA, ALTO = 320 / CELDA;
  uint16_t visto[ALTO][ANCHO];   // en la postura del cristal: 240 de ancho y 320 de alto
  uint8_t mira = 044;            // con cuál de los 8x8 píxeles de cada celda se queda (fila y columna)
  // 0: ST7789, 1: ILI9341, 2: una ST7789 que no contesta. Lo elige pruebas/placa.py en los
  // fusibles del chip, que en una placa de verdad están a cero.
  const uint8_t quien = fusible() & 3;
  uint8_t orden = 0, postura = 0;
  bool negativo = false, despierta = false, encendida = false;
  bool alReves = false;          // la ILI9341 puede recorrer sus filas de abajo arriba
  bool conPrisas = false;        // se le habló antes de tiempo
  uint32_t reinicio = 0, sueno = 0;
  int n = 0;                     // bytes recibidos desde la última orden
  int xs = 0, xe = 239, ys = 0, ye = 319, x = 0, y = 0;
  uint8_t alto = 0;              // primera mitad del píxel que está llegando
  uint32_t mudo = 0;

  void manda(uint8_t c) {
    const uint32_t ya = millis();
    if (reinicio && ya - reinicio < 5) conPrisas = true;
    orden = c, n = 0;
    switch (c) {
      case 0x01: reinicio = ya | 1, postura = 0, negativo = despierta = encendida = alReves = false; break;
      case 0x11:
        if (!reinicio || ya - reinicio < 120) conPrisas = true;
        despierta = true, sueno = ya;
        break;
      case 0x10: despierta = false; break;
      case 0x20: negativo = false; break;
      case 0x21: negativo = true; break;
      case 0x28: encendida = false; break;
      case 0x29: encendida = true; break;
      case 0x2C: x = xs, y = ys; break;
      default: break;
    }
  }
  void dato(uint8_t d) {
    const int k = n++;
    if (orden == 0x36 && !k) postura = d;
    if (orden == 0xB6 && k == 1) alReves = d & 0x40;
    if (orden == 0x2A || orden == 0x2B) {
      int& v = orden == 0x2A ? (k < 2 ? xs : xe) : (k < 2 ? ys : ye);
      v = k & 1 ? v | d : d << 8;
    }
    if (orden != 0x2C) return;
    if (!(k & 1)) {
      alto = d;
      return;
    }
    if (((y & 7) << 3 | (x & 7)) == mira) pinta(alto << 8 | d);
    if (++x > xe) {
      x = xs;
      if (++y > ye) y = ys;
    }
  }
  void pinta(uint16_t v) {
    int px = postura & 0x20 ? y : x, py = postura & 0x20 ? x : y;  // filas por columnas
    if (postura & 0x40) px = 239 - px;
    if (postura & 0x80) py = 319 - py;
    if (quien == 1) px = 239 - px, py = alReves ? 319 - py : py;  // y sus columnas van al revés que las de la otra
    if (px < 0 || px > 239 || py < 0 || py > 319) return;
    if (!(postura & 0x08)) v = v << 11 | (v & 0x07E0) | v >> 11;  // el cristal es azul, verde, rojo
    visto[py / CELDA][px / CELDA] = negativo ? ~v : v;
  }
  uint8_t contesta() {
    static const uint8_t ID[2][3] = {{0x85, 0x85, 0x52}, {0, 0, 0}}, ESTADO[4] = {0, 0x61, 0, 0};
    const int k = n++;
    if (quien > 1) return mudo++ / 3 & 1 ? 0 : 0xFF;  // un cable suelto da lo que se le pida
    if (orden == 0x04) return k < 3 ? ID[quien][k] : 0;
    return orden == 0x09 && k < 4 ? ESTADO[k] : 0;
  }
};
static Cristal cristal;

// El dedo: !toca x y ms, en píxeles del cristal. Como en las de verdad, los números que da no
// son del todo los que espera la biblioteca, y por eso se puede calibrar.
static volatile int toqueX, toqueY;
static volatile uint32_t toqueHasta = 0;
class TactilFalso : public lgfx::Touch_XPT2046 {
 public:
  bool init() override { return _inited = true; }
  uint_fast8_t getTouchRaw(lgfx::touch_point_t* t, uint_fast8_t) override {
    if ((int32_t)(toqueHasta - millis()) <= 0) return 0;
    t->x = 3700 - toqueX * 3250 / 239, t->y = 380 + toqueY * 3200 / 319, t->size = 1;
    return 1;
  }
};

class BusFalso : public lgfx::IBus {
  lgfx::Bus_SPI::config_t c;
  uint8_t* buf[2] = {nullptr, nullptr};
  uint32_t caben = 0;
  bool cual = false;

 public:
  const lgfx::Bus_SPI::config_t& config() const { return c; }
  void config(const lgfx::Bus_SPI::config_t& k) { c = k; }
  lgfx::bus_type_t busType() const override { return lgfx::bus_spi; }
  bool init() override { return true; }
  void release() override {}
  void beginTransaction() override {}
  void endTransaction() override {}
  void wait() override {}
  bool busy() const override { return false; }
  void initDMA() override {}
  void addDMAQueue(const uint8_t* d, uint32_t n) override { writeBytes(d, n, true, false); }
  void execDMAQueue() override {}
  uint8_t* getDMABuffer(uint32_t n) override {
    if (n > caben)
      for (auto& b : buf) b = (uint8_t*)realloc(b, n);
    caben = max(caben, n);
    return buf[cual = !cual];
  }
  void flush() override {}
  bool writeCommand(uint32_t d, uint_fast8_t) override { return cristal.manda(d), true; }
  void writeData(uint32_t d, uint_fast8_t bits) override {
    for (; bits >= 8; bits -= 8, d >>= 8) cristal.dato(d);
  }
  void writeDataRepeat(uint32_t d, uint_fast8_t bits, uint32_t veces) override {
    while (veces--) writeData(d, bits);
  }
  void writePixels(lgfx::pixelcopy_t* p, uint32_t n) override {
    uint8_t b[64];
    while (n) {
      const uint32_t k = min(n, (uint32_t)(sizeof b * 8 / p->dst_bits));
      p->fp_copy(b, 0, k, p);
      writeBytes(b, k * p->dst_bits / 8, true, false);
      n -= k;
    }
  }
  void writeBytes(const uint8_t* d, uint32_t n, bool datos, bool) override {
    while (n--) datos ? cristal.dato(*d++) : cristal.manda(*d++);
  }
  void beginRead() override { cristal.n = 0; }
  void beginRead(uint_fast8_t) override { beginRead(); }
  void endRead() override {}
  uint32_t readData(uint_fast8_t) override { return cristal.contesta(); }
  bool readBytes(uint8_t* d, uint32_t n, bool) override {
    while (n--) *d++ = cristal.contesta();
    return true;
  }
  void readPixels(void*, lgfx::pixelcopy_t*, uint32_t) override {}
};
