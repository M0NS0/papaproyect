// Demiurgo · placa.h — lo que se cuentan entre sí las piezas del firmware.
//
//   núcleo 1   main.cpp       la simulación, 32 pasos por segundo
//   núcleo 0   pantalla.cpp   el pincel: pinta por franjas y las manda por DMA mientras
//                             prepara la siguiente; entre fotogramas lee táctil e inclinación
//              enlace.cpp     WiFi, portal, y la conversación con el cerebro
//              memoria.cpp    ajustes y universos guardados en flash
#pragma once
#include <Arduino.h>
#include "motor.h"
#include "instinto.h"

extern demiurgo::Motor universo;

// ---- pantalla.cpp
bool enciendePantalla();                  // pantalla + memoria del motor + pincel
void ponBrillo(int porCiento);
void calibraTactil();
void pideFoto();                          // el pincel la manda, fila a fila, con el próximo fotograma
extern bool hayTactil;
extern int pantallaAncho, pantallaAlto, escala;  // píxeles de pantalla por átomo: 1 salvo falta de RAM
struct Dedo { bool pulsa; int x, y; };
Dedo miraDedo();                          // en átomos
bool miraInclinacion(float& gx, float& gy);
extern volatile float fps;
extern TaskHandle_t tareaPincel;

// ---- memoria.cpp
struct Ajustes {
  char red[33], clave[65], cerebro[64];
  int8_t giro;                            // 0..3; -1 = apaisada
  uint8_t brillo;
  int16_t zona;                           // minutos respecto a UTC
  bool calibrado;
  uint16_t tactil[8];
};
extern Ajustes ajustes;
void abreAjustes();
void guardaAjustes();
void abreMemoria();                       // los universos guardados
bool cargaUniverso(const char* id);
void cargaOtro();                         // uno al azar que no haya salido hace poco
void dictaMemoria();                      // cada paso: le da al motor lo que le quepa
void callaMemoria();                      // alguien de fuera toma la palabra
extern uint32_t dictado;                  // cuándo habló por última vez; 0 = este universo lo puso la placa
void cuentaLeyes();                       // manda las leyes del universo cargado desde aquí
void cuentaUniversos();
bool empiezaGuardar(const char* id);
void guardaLinea(const char* s);
bool terminaGuardar();
bool guardando();
bool borraUniverso(const char* id);

// ---- enlace.cpp
void abreEnlace();
void abrePortal();
bool leeCerebro(char& c);                 // lo que llega por la red, letra a letra
void dice(const char* fmt, ...) __attribute__((format(printf, 1, 2)));  // una línea para quien escuche
bool diceFila(const char* s, size_t n);   // una fila de la foto; espera si no cabe
bool escuchan();                          // ¿hay un cerebro por red o por USB?
void hablaPorSerie(bool si);              // el cerebro está al otro lado del USB
const char* cuentaRed();
extern char nombrePlaca[20];
extern TaskHandle_t tareaEnlace;
