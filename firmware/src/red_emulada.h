// Demiurgo · red_emulada.h — la WiFi del perfil «emulador».
//
// QEMU no imita la radio del ESP32, pero le pone una tarjeta de red (open_eth). Con ella corre de
// verdad todo lo que va encima: el portal, la búsqueda del cerebro y la conversación por TCP. Lo
// que es radio se finge aquí: un router que se enciende y se apaga (!router 0), y tres vecinas.
#pragma once
#include <Network.h>
#include <WiFi.h>

constexpr int PRISA = 8;             // las esperas de la WiFi, ocho veces más cortas
extern volatile bool routerApagado;
void enciendeRedEmulada();

struct WiFiEmulada {
  bool mode(int) { return true; }
  bool setHostname(const char*) { return true; }
  bool setAutoReconnect(bool si) { return insiste = si; }
  void begin(const char* red, const char* clave);
  void disconnect() { unida = busca = false; }
  wl_status_t status();
  IPAddress localIP() { return softAPIP(); }
  bool softAP(const char*, const char*, int, int, int) { return true; }
  bool softAPdisconnect(bool) { return true; }
  int softAPgetStationNum() { return 0; }
  IPAddress softAPIP() { return IPAddress(10, 0, 2, 15); }  // la que QEMU espera de su invitado
  void scanNetworks(bool) {}
  int scanComplete() { return 3; }
  String SSID(int k) { return k == 0 ? "Casa \"Cía\" & <2G>" : k == 1 ? "vecina" : "OTRA_1234"; }
  int hostByName(const char* n, IPAddress& ip) { return Network.hostByName(n, ip); }

 private:
  bool insiste = true, busca = false, unida = false;
  uint32_t desde = 0;
};
extern WiFiEmulada wifiEmulada;
