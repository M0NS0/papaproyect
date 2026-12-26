// Demiurgo · pantalla.cpp — el pincel.
//
// No hay memoria para un fotograma: se pinta en franjas de 4 filas. Mientras el DMA manda
// una por SPI, la CPU pinta la siguiente en el otro búfer. Todo lo que comparte cables con
// la pantalla (táctil, inclinación) se lee aquí, entre fotograma y fotograma.
#include "placa.h"
#include <esp_heap_caps.h>

constexpr int FILAS = 4;  // por franja; múltiplo de 4

#if defined(EMULADOR)
// En el emulador no hay pantalla: se pinta igual y se tira. El dedo llega con !dedo.
struct Pantalla {
  int width() { return 320; }
  int height() { return 240; }
};
#else
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#if defined(PANEL)
#ifndef PANEL_X
#define PANEL_X 0
#endif
#ifndef PANEL_Y
#define PANEL_Y 0
#endif
#ifndef PANEL_RGB
#define PANEL_RGB 0
#endif
#ifndef PANEL_INVIERTE
#define PANEL_INVIERTE 0
#endif
#ifndef PANEL_MHZ
#define PANEL_MHZ 40
#endif
class Pantalla : public lgfx::LGFX_Device {
  lgfx::PANEL panel;
  lgfx::Bus_SPI bus;
  lgfx::Light_PWM foco;
#ifdef TACTIL
  lgfx::TACTIL tactil;
#endif

 public:
  Pantalla() {
    auto b = bus.config();
    b.spi_host = SPI2_HOST;
    b.spi_mode = PIN_CS < 0 ? 3 : 0;  // las ST7789 sin patilla CS quieren el modo 3
    b.freq_write = PANEL_MHZ * 1000000;
    b.freq_read = 16000000;
    b.spi_3wire = PIN_MISO < 0;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = PIN_SCLK;
    b.pin_mosi = PIN_MOSI;
    b.pin_miso = PIN_MISO;
    b.pin_dc = PIN_DC;
    bus.config(b);
    panel.setBus(&bus);
    auto p = panel.config();
    p.pin_cs = PIN_CS;
    p.pin_rst = PIN_RST;
    p.pin_busy = -1;
    p.panel_width = PANEL_ANCHO;
    p.panel_height = PANEL_ALTO;
    p.offset_x = PANEL_X;
    p.offset_y = PANEL_Y;
    p.invert = PANEL_INVIERTE;
    p.rgb_order = PANEL_RGB;
    p.readable = false;
#ifdef TACTIL
    p.bus_shared = true;
#else
    p.bus_shared = false;
#endif
    panel.config(p);
#if PIN_BRILLO >= 0
    auto f = foco.config();
    f.pin_bl = PIN_BRILLO;
    f.invert = false;
    f.freq = 12000;
    f.pwm_channel = 7;
    foco.config(f);
    panel.setLight(&foco);
#endif
#ifdef TACTIL
    auto t = tactil.config();
    t.x_min = 300, t.x_max = 3900, t.y_min = 200, t.y_max = 3700;
    t.pin_int = -1;
    t.bus_shared = true;
    t.spi_host = SPI2_HOST;
    t.freq = 1000000;
    t.pin_sclk = PIN_SCLK;
    t.pin_mosi = PIN_MOSI;
    t.pin_miso = PIN_MISO;
    t.pin_cs = TACTIL_CS;
    tactil.config(t);
    panel.setTouch(&tactil);
#endif
    setPanel(&panel);
  }
};
#else
#define LGFX_AUTODETECT
#include <LGFX_AUTODETECT.hpp>
typedef LGFX Pantalla;
#endif
#endif  // EMULADOR

static Pantalla lcd;
static uint16_t* franja[2];
int pantallaAncho, pantallaAlto, escala = 1;
bool hayTactil = false;
volatile float fps = 0;
TaskHandle_t tareaPincel = nullptr;

// Lo que otras tareas le piden al pincel; se atiende entre fotogramas.
static volatile bool quiereFoto = false, quiereCalibrar = false;
static volatile int quiereBrillo = -1;
static volatile uint32_t dedo = 0;  // pulsa | x << 12 | y

void ponBrillo(int porCiento) { quiereBrillo = constrain(porCiento, 0, 100) * 255 / 100; }
void calibraTactil() { quiereCalibrar = true; }
void pideFoto() { quiereFoto = true; }
Dedo miraDedo() {
  const uint32_t d = dedo;
  return {(d >> 31) != 0, (int)(d >> 12 & 4095), (int)(d & 4095)};
}

// ---------------------------------------------------------------- inclinación
// Un acelerómetro MPU6050, 6500 o 6886, que comparte bus con el táctil en las M5Stack.
#if !defined(EMULADOR)
static int imuPuerto = 1, imuDir = 0;
static volatile float gravX = 0, gravY = 1;
static constexpr uint32_t IMU_HZ = 400000;
#ifndef INCLINA_GIRO
#define INCLINA_GIRO 0  // cuartos de vuelta entre el chip y la pantalla
#endif
static void buscaInclinacion() {
  int sda = -1, scl = -1;
#if defined(INCLINA_SDA)
  sda = INCLINA_SDA, scl = INCLINA_SCL;
#elif !defined(PANEL)
  switch (lcd.getBoard()) {
    case lgfx::board_M5Stack:
    case lgfx::board_M5StackCore2:
    case lgfx::board_M5StickC:
    case lgfx::board_M5StickCPlus:
    case lgfx::board_M5StickCPlus2: sda = 21, scl = 22; break;
    case lgfx::board_M5AtomS3: sda = 38, scl = 39; break;
    default: break;
  }
#endif
  if (sda < 0) return;
  if (!lgfx::i2c::init(imuPuerto, sda, scl).has_value()) return;
  for (int dir = 0x68; dir <= 0x69 && !imuDir; dir++) {
    const auto quien = lgfx::i2c::readRegister8(imuPuerto, dir, 0x75, IMU_HZ);
    if (!quien.has_value()) continue;
    const int q = quien.value();
    if (q == 0x68 || q == 0x70 || q == 0x71 || q == 0x19) {
      lgfx::i2c::writeRegister8(imuPuerto, dir, 0x6B, 0, 0, IMU_HZ);  // despierta
      imuDir = dir;
    }
  }
}
static void leeInclinacion() {
  uint8_t b[4];
  if (!imuDir || !lgfx::i2c::readRegister(imuPuerto, imuDir, 0x3B, b, 4, IMU_HZ).has_value()) return;
  float x = -(int16_t)(b[0] << 8 | b[1]) / 16384.0f, y = (int16_t)(b[2] << 8 | b[3]) / 16384.0f;
  for (int k = 0; k < INCLINA_GIRO; k++) {
    const float z = x;
    x = -y, y = z;
  }
  gravX = gravX + (x - gravX) * 0.25f;
  gravY = gravY + (y - gravY) * 0.25f;
}
bool miraInclinacion(float& gx, float& gy) {
  gx = gravX, gy = gravY;
  return imuDir != 0;
}
#else
bool miraInclinacion(float&, float&) { return false; }
#endif

// ---------------------------------------------------------------- el led de detrás
// Las placas amarillas llevan un led de color: lo tiñe la luz media del universo.
#ifdef LED_R
static uint32_t suma[3], muestras;
static void enciendeLed() {
  for (int p : {LED_R, LED_G, LED_B}) ledcAttach(p, 5000, 8);
}
static void probetaLed(const uint16_t* f, int n) {
  for (int k = 0; k < n; k += 61) {
    const uint16_t v = __builtin_bswap16(f[k]);
    suma[0] += v >> 11 << 3, suma[1] += (v >> 5 & 63) << 2, suma[2] += (v & 31) << 3;
    muestras++;
  }
}
static void pintaLed() {
  static float c[3];
  const int pin[3] = {LED_R, LED_G, LED_B};
  for (int k = 0; k < 3; k++) {
    const float v = (float)suma[k] / (muestras ? muestras : 1);
    c[k] += (v - c[k]) * 0.12f;
    const int d = (int)(c[k] * c[k] / 900.0f);  // muy tenue: es un led que deslumbra
    ledcWrite(pin[k], LED_INVERTIDO ? 255 - min(d, 255) : min(d, 255));
    suma[k] = 0;
  }
  muestras = 0;
}
#endif

// ---------------------------------------------------------------- foto para la IA
// La IA ve lo mismo que la persona: el fotograma reducido, en RGB565 y base64. Todo sale por
// diceFila, también el principio y el fin: si fueran por otra cola, adelantarían a las filas.
static int fotoPaso = 2;
static void empiezaFoto() {
  fotoPaso = max(1, (universo.ancho() + 80) / 160);
  char b[24];
  diceFila(b, snprintf(b, sizeof b, "F %d %d\n", universo.ancho() / fotoPaso, universo.alto() / fotoPaso));
}
static bool filasFoto(int y, int n, const uint16_t* f) {
  static char b[12 + (240 * 2 + 2) / 3 * 4 + 4];
  static const char* const B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  const int w = universo.ancho(), ancho = w / fotoPaso, alto = universo.alto() / fotoPaso;
  for (int q = 0; q < n; q++) {
    if ((y + q) % fotoPaso || (y + q) / fotoPaso >= alto) continue;
    const int hondo = min(fotoPaso, n - q);
    int k = snprintf(b, sizeof b, "f %d ", (y + q) / fotoPaso);
    uint32_t bits = 0;
    int nb = 0;
    for (int x = 0; x < ancho; x++) {
      uint32_t r = 0, g = 0, z = 0, m = 0;
      for (int j = 0; j < hondo; j++)
        for (int i = 0; i < fotoPaso; i++, m++) {
          const uint16_t v = __builtin_bswap16(f[(q + j) * w + x * fotoPaso + i]);
          r += v >> 11, g += v >> 5 & 63, z += v & 31;
        }
      bits = bits << 16 | (r / m) << 11 | (g / m) << 5 | z / m;
      for (nb += 16; nb >= 6; nb -= 6) b[k++] = B64[bits >> (nb - 6) & 63];
    }
    if (nb) b[k++] = B64[bits << (6 - nb) & 63];
    b[k++] = '\n';
    if (!diceFila(b, k)) return false;
  }
  return true;
}

// ---------------------------------------------------------------- pincel
static inline void mandaFranja(uint16_t* f, int filas) {
#if !defined(EMULADOR)
  lcd.writePixelsDMA((const lgfx::swap565_t*)f, pantallaAncho * filas);
#endif
}

static void pincel(void*) {
  const int w = universo.ancho(), h = universo.alto(), alto = FILAS / escala;
  int k = 0;
  uint32_t antes = micros();
  for (;;) {
    const bool foto = quiereFoto;
    if (foto) empiezaFoto();
    bool posando = foto;
#if !defined(EMULADOR)
    lcd.startWrite();
    lcd.setAddrWindow(0, 0, pantallaAncho, pantallaAlto);
#endif
    for (int y = 0; y < h; y += alto) {
      uint16_t* const f = franja[k ^= 1];
      const int n = min(alto, h - y);
      // A media resolución se pinta al final del búfer y se amplía hacia el principio.
      uint16_t* const p = escala == 1 ? f : f + pantallaAncho * FILAS * 3 / 4;
      universo.pintar(y, n, p, true);
      if (posando) posando = filasFoto(y, n, p);
#ifdef LED_R
      probetaLed(p, w * n);
#endif
      if (escala == 2)
        for (int j = 0; j < n; j++) {
          uint16_t* const d = f + 2 * j * pantallaAncho;
          for (int x = 0; x < w; x++) d[2 * x] = d[2 * x + 1] = p[j * w + x];
          memcpy(d + pantallaAncho, d, pantallaAncho * 2);
        }
      mandaFranja(f, n * escala);
    }
#if !defined(EMULADOR)
    lcd.endWrite();
#endif
    if (foto) {
      quiereFoto = false;
      if (posando) diceFila("F fin\n", 6);
    }

    // Entre fotogramas: dedo, inclinación y encargos.
#if !defined(EMULADOR)
    static int sueltos = 0;
    int32_t tx, ty;
    if (hayTactil && lcd.getTouch(&tx, &ty)) {
      dedo = 0x80000000u | (uint32_t)constrain(tx / escala, 0, w - 1) << 12 | (uint32_t)constrain(ty / escala, 0, h - 1);
      sueltos = 0;
    } else if (++sueltos > 1) {  // los táctiles resistivos parpadean: se espera a la segunda
      dedo = dedo & 0x7FFFFFFFu;
    }
    leeInclinacion();
    if (quiereBrillo >= 0) {
      lcd.setBrightness(quiereBrillo);
      quiereBrillo = -1;
    }
    if (quiereCalibrar) {
      quiereCalibrar = false;
      lcd.fillScreen(TFT_BLACK);
      lcd.setTextDatum(lgfx::middle_center);
      lcd.drawString("Toca las puntas de las flechas", pantallaAncho / 2, pantallaAlto / 2);
      lcd.calibrateTouch(ajustes.tactil, TFT_WHITE, TFT_BLACK, 20);
      ajustes.calibrado = true;
      guardaAjustes();
    }
#endif
#ifdef LED_R
    pintaLed();
#endif
    const uint32_t ahora = micros();
    fps = fps + (1e6f / (ahora - antes) - fps) * 0.1f;
    antes = ahora;
    vTaskDelay(1);  // deja respirar al sistema en este núcleo
  }
}

// ---------------------------------------------------------------- arranque
static void* bloques[40];
static int nBloques = 0;
static bool rejillaFuera = false;
static void* pide(size_t n, bool enteros) {
  const uint32_t donde = enteros ? MALLOC_CAP_32BIT | MALLOC_CAP_INTERNAL  // la RAM de instrucciones que sobra
                         : MALLOC_CAP_8BIT | (rejillaFuera && n > 40000 ? MALLOC_CAP_SPIRAM : MALLOC_CAP_INTERNAL);
  void* p = heap_caps_malloc(n, donde);
  if (p && nBloques < 40) bloques[nBloques++] = p;
  return p;
}

// El motor quiere RAM interna, que es mucho más rápida. Si no cabe: primero menos criaturas,
// luego la rejilla de átomos en PSRAM y, si no hay, átomos de 2x2 píxeles.
static bool creaMotor() {
  const struct { int escala, criaturas; bool fuera; } plan[] = {{1, 400, false}, {1, 260, false}, {1, 400, true}, {2, 400, false}};
  constexpr size_t RESERVA = 76 * 1024;  // lo que van a querer la WiFi, las franjas y las tareas
  for (auto& p : plan) {
    rejillaFuera = p.fuera;
    escala = p.escala;
    if (universo.iniciar(pantallaAncho / escala, pantallaAlto / escala, p.criaturas, pide) &&
        heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) > RESERVA)
      return true;
    while (nBloques) heap_caps_free(bloques[--nBloques]);
  }
  return false;
}

bool enciendePantalla() {
#if !defined(EMULADOR)
  lcd.init();
  if (ajustes.giro >= 0) lcd.setRotation(ajustes.giro);
  else if (lcd.width() < lcd.height()) lcd.setRotation(1);
  lcd.fillScreen(TFT_BLACK);
  lcd.setBrightness(ajustes.brillo * 255 / 100);
  hayTactil = lcd.touch() != nullptr;
  if (hayTactil && ajustes.calibrado) lcd.setTouchCalibrate(ajustes.tactil);
#endif
  pantallaAncho = lcd.width();
  pantallaAlto = lcd.height();
#if defined(PANEL_REDONDO) && PANEL_REDONDO
  universo.redonda = true;
#endif
  if (!creaMotor()) return false;
  for (auto& f : franja)
    if (!(f = (uint16_t*)heap_caps_malloc(pantallaAncho * FILAS * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL))) return false;
#if !defined(EMULADOR)
  buscaInclinacion();
#endif
#ifdef LED_R
  enciendeLed();
#endif
  return xTaskCreatePinnedToCore(pincel, "pincel", 4096, nullptr, 1, &tareaPincel, 0) == pdPASS;
}
