// Demiurgo · amarilla.h — la ESP32-2432S028, la «Cheap Yellow Display».
//
// Con ese nombre se venden placas distintas. Las de un solo USB suelen llevar una pantalla
// ILI9341; las de dos (micro y C), una ST7789 que a veces ni contesta cuando se le pregunta
// quién es. LovyanGFX sabe distinguirlas, pero solo las busca si el chip es de los dos modelos
// más antiguos, y hay placas con otro. Aquí se pregunta siempre, y a quien calla se le toma por
// una ST7789. Si aun así se equivoca, !panel prueba con la otra.
#pragma once
#include <driver/gpio.h>

#if defined(EMULADOR)
#include "pantalla_emulada.h"
typedef BusFalso BusPantalla;
typedef TactilFalso TactilPantalla;
#else
typedef lgfx::Bus_SPI BusPantalla;
typedef lgfx::Touch_XPT2046 TactilPantalla;
#endif

enum : uint8_t { P_NO_SE, P_ILI9341, P_ST7789 };

// Lo que responden a «quién eres» (04) y a «cómo estás» (09), tres bytes cada vez. La ILI9341,
// ceros a lo primero y algo a lo segundo; la ST7789, 85 85 52 o parecido.
constexpr uint32_t CALLA = 0xFFFFFFFF;
static uint8_t reconoce(uint32_t id, uint32_t estado) {
  if (id == CALLA || id == 0xFFFFFF) return P_NO_SE;
  if (id) return P_ST7789;
  return estado && estado != CALLA ? P_ILI9341 : P_NO_SE;
}

class Pantalla : public lgfx::LGFX_Device {
  static constexpr int LEE = 12, ELIGE = 15;  // MISO y CS
  BusPantalla bus;
  lgfx::Panel_ILI9341 ili;
  lgfx::Panel_ST7789 st;
  lgfx::Light_PWM foco;
  TactilPantalla tactil;

  static void cablea(BusPantalla& b, uint32_t hz, bool dma) {
    auto c = b.config();
    c.spi_host = SPI2_HOST;
    c.spi_mode = 0;
    c.freq_write = hz;
    c.freq_read = min(hz, (uint32_t)16000000);
    c.dma_channel = dma ? SPI_DMA_CH_AUTO : SPI_DMA_DISABLED;
    c.pin_sclk = 14, c.pin_mosi = 13, c.pin_miso = LEE, c.pin_dc = 2;
    b.config(c);
  }
  static void ordena(BusPantalla& b, uint8_t orden) {
    b.beginTransaction();
    b.writeCommand(0, 8);  // con la pantalla sin elegir: deja el reloj en su sitio
    b.wait();
    lgfx::gpio_lo(ELIGE);
    b.writeCommand(orden, 8);
  }

  // Cada dato se pide dos veces, tirando flojo del cable hacia arriba y luego hacia abajo. Si al
  // otro lado no hay nadie, las respuestas son distintas.
  static uint32_t pregunta(BusPantalla& b, uint8_t orden) {
    uint32_t r[2] = {0, 0};
    for (int k = 0; k < 2; k++) {
      gpio_set_pull_mode((gpio_num_t)LEE, k ? GPIO_PULLDOWN_ONLY : GPIO_PULLUP_ONLY);
      ordena(b, orden);
      b.beginRead(1);
      for (int i = 0; i < 3; i++) r[k] |= (b.readData(8) & 255) << 8 * i;
      lgfx::gpio_hi(ELIGE);
      b.endRead();
      b.endTransaction();
    }
    return r[0] == r[1] ? r[0] : CALLA;
  }

  // La pantalla no tiene cable de reinicio propio: se reinicia con una orden, para no heredar
  // lo que le dijera el programa anterior.
  void presenta() {
    lgfx::gpio_hi(ELIGE);
    lgfx::pinMode(ELIGE, lgfx::pin_mode_t::output);
    BusPantalla b;
    cablea(b, 8000000, false);
    b.init();
    ordena(b, 0x01);
    b.wait();
    lgfx::gpio_hi(ELIGE);
    b.endTransaction();
    delay(130);
    id = pregunta(b, 0x04);
    estado = pregunta(b, 0x09);
    b.release();
  }

  bool init_impl(bool reinicia, bool limpia) override {
    presenta();
    cual = mandada ? mandada : reconoce(id, estado);
    if (!cual) cual = P_ST7789;
    const bool es_ili = cual == P_ILI9341;

    cablea(bus, 40000000, true);  // a 80 MHz algunas fallan, y a 40 da para un fotograma por paso
    lgfx::Panel_Device& p = es_ili ? (lgfx::Panel_Device&)ili : st;
    auto c = p.config();
    c.pin_cs = ELIGE;
    c.panel_width = c.memory_width = 240;
    c.panel_height = c.memory_height = 320;
    c.offset_rotation = es_ili ? 2 : 0;
    c.bus_shared = false;
    p.config(c);
    p.setBus(&bus);

    auto f = foco.config();
    f.pin_bl = 21, f.freq = 12000, f.pwm_channel = 7;
    foco.config(f);
    p.setLight(&foco);

    // El táctil tiene cables propios, que no son los de ningún SPI del chip: se le habla a mano.
    auto t = tactil.config();
    t.x_min = 300, t.x_max = 3900, t.y_min = 3700, t.y_max = 200;
    t.pin_int = -1;
    t.bus_shared = false;
    t.offset_rotation = es_ili ? 0 : 2;
    t.spi_host = -1;
    t.freq = 1000000;
    t.pin_sclk = 25, t.pin_mosi = 32, t.pin_miso = 39, t.pin_cs = 33;
    tactil.config(t);
    p.setTouch(&tactil);

    setPanel(&p);
    return LGFX_Device::init_impl(reinicia, limpia);
  }

 public:
  uint8_t mandada = P_NO_SE;            // la que diga la persona, sin preguntar
  uint8_t cual = P_NO_SE;               // la que se está usando
  uint32_t id = CALLA, estado = CALLA;  // lo que ha contestado
};
