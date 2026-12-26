// Demiurgo · red_emulada.cpp — un controlador mínimo para la tarjeta de red de QEMU.
#if defined(EMULADOR)
#include "red_emulada.h"
#include <esp_mac.h>
#include <esp_netif.h>
#include "placa.h"

WiFiEmulada wifiEmulada;
volatile bool routerApagado = false;

void WiFiEmulada::begin(const char* red, const char* clave) {
  dice("I busca la WiFi «%s» con la clave «%s»", red, clave ? clave : "");
  busca = true, unida = false, desde = millis();
}
wl_status_t WiFiEmulada::status() {
  if (unida && routerApagado) unida = false, busca = insiste, desde = millis();
  if (busca && millis() - desde > 1500) {  // lo que tarda en encontrarla, o en rendirse
    unida = !routerApagado, busca = !unida && insiste;
    desde = millis();
  }
  return unida ? WL_CONNECTED : WL_DISCONNECTED;
}

// ---------------------------------------------------------------- open_eth
constexpr uint32_t TARJETA = 0x3ff69000;
constexpr int RECIBE = 6, TRAMA = 1536;
struct Descriptor { volatile uint32_t largo, donde; };  // el 0 envía; los demás reciben
static Descriptor* const D = (Descriptor*)(TARJETA + 0x400);
static volatile uint32_t& reg(int n) { return ((volatile uint32_t*)TARJETA)[n]; }
constexpr uint32_t LISTA = 0x8000, ULTIMO = 0x2000;

static uint8_t *sale, *entra[RECIBE];
static esp_netif_t* nif;
static SemaphoreHandle_t cerrojo;

static esp_err_t manda(void*, void* b, size_t n) {
  if (n > TRAMA) return ESP_FAIL;
  if (routerApagado) return ESP_OK;  // al aire, y nadie la oye
  xSemaphoreTake(cerrojo, portMAX_DELAY);
  memcpy(sale, b, n);
  D[0].donde = (uint32_t)sale;
  D[0].largo = max(n, (size_t)60) << 16 | LISTA | ULTIMO | 0x1800;  // relleno y suma, a cuenta de la tarjeta
  while (D[0].largo & LISTA) {}
  xSemaphoreGive(cerrojo);
  return ESP_OK;
}
static void escuchaTarjeta(void*) {
  for (int k = 0;; vTaskDelay(1))
    for (; !(D[1 + k].largo & LISTA); k = (k + 1) % RECIBE) {
      const int n = (int)(D[1 + k].largo >> 16) - 4;
      uint8_t* const b = n > 14 && !routerApagado ? (uint8_t*)malloc(n) : nullptr;
      if (b) memcpy(b, entra[k], n), esp_netif_receive(nif, b, n, b);
      D[1 + k].largo = LISTA | (k == RECIBE - 1 ? ULTIMO : 0);
    }
}
void enciendeRedEmulada() {
  cerrojo = xSemaphoreCreateMutex();
  Network.begin();
  static int asa = 1;
  esp_netif_inherent_config_t base = ESP_NETIF_INHERENT_DEFAULT_ETH();
  esp_netif_driver_ifconfig_t tarjeta = {};
  tarjeta.handle = &asa;
  tarjeta.transmit = manda;
  tarjeta.transmit_wrap = [](void* h, void* b, size_t n, void*) { return manda(h, b, n); };
  tarjeta.driver_free_rx_buffer = [](void*, void* b) { free(b); };
  esp_netif_config_t todo = {&base, &tarjeta, ESP_NETIF_NETSTACK_DEFAULT_ETH};
  nif = esp_netif_new(&todo);
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_ETH);
  esp_netif_set_mac(nif, mac);
  esp_netif_dhcpc_stop(nif);
  esp_netif_ip_info_t ip = {};
  ip.ip.addr = ESP_IP4TOADDR(10, 0, 2, 15), ip.netmask.addr = ESP_IP4TOADDR(255, 255, 255, 0), ip.gw.addr = ESP_IP4TOADDR(10, 0, 2, 2);
  esp_netif_set_ip_info(nif, &ip);

  sale = (uint8_t*)heap_caps_malloc(TRAMA, MALLOC_CAP_DMA);
  reg(0) = 0x800, reg(0) = 0;  // reinicio
  reg(8) = 1;                  // un descriptor para enviar
  D[0].largo = ULTIMO;
  for (int k = 0; k < RECIBE; k++) {
    entra[k] = (uint8_t*)heap_caps_malloc(TRAMA, MALLOC_CAP_DMA);
    D[1 + k].donde = (uint32_t)entra[k];
    D[1 + k].largo = LISTA | (k == RECIBE - 1 ? ULTIMO : 0);
  }
  reg(0) = 0xa023;             // en marcha: envía, recibe, oye a todos y pone la suma
  esp_netif_action_start(nif, nullptr, 0, nullptr);
  esp_netif_action_connected(nif, nullptr, 0, nullptr);
  esp_netif_set_default_netif(nif);
  xTaskCreatePinnedToCore(escuchaTarjeta, "tarjeta", 3072, nullptr, 18, nullptr, 0);
}
#endif
