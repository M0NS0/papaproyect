// Demiurgo · expresion.h
// Fórmulas que escribe la IA ("sin(x*6+t)*0.4", "0.5-r", "agua<10") compiladas a
// un código de pila diminuto. Se evalúan miles de veces por segundo en el chip.
#pragma once
#include "base.h"

namespace demiurgo {

enum Variable : u8 {
  V_X,        // -1 izquierda .. 1 derecha
  V_Y,        // -1 arriba .. 1 abajo (misma escala que x en el lado corto)
  V_R,        // distancia al centro
  V_A,        // ángulo alrededor del centro, en radianes
  V_T,        // segundos desde que nació el universo
  V_TX,       // último toque, en % de la pantalla
  V_TY,
  V_HORA,
  V_MINUTO,
  V_SEGUNDO,
  V_CAMBIO,   // agitación del universo, 0..100
  V_VIVOS,    // criaturas vivas en total
  V_CALOR,    // temperatura media en °C
  V_I,        // vuelta de REPITE, desde 0
  V_SALA,     // luz de la habitación, 0..100 (100 si la placa no tiene sensor)
  N_VARIABLES
};

struct Entorno {
  float v[N_VARIABLES];
  const float* poblacion;  // [0..15] % de pantalla de cada elemento, [16..23] nº de cada criatura
  Azar* azar;
};

// Traduce un nombre propio del universo ("agua", "pez") a su índice en
// Entorno::poblacion, o -1 si no existe.
typedef int (*Resolutor)(void* yo, const char* nombre, int n);

struct Expresion {
  static constexpr int MAX_COD = 56, MAX_CTE = 14, MAX_PILA = 12;
  u8 cod[MAX_COD];
  u8 n = 0, nc = 0;
  float cte[MAX_CTE];

  bool vacia() const { return n == 0; }
  void fija(float v) {
    n = 2;
    nc = 1;
    cod[0] = 0;
    cod[1] = 0;
    cte[0] = v;
  }
  // Compila s[0..largo). Devuelve false (y deja la expresión vacía) si no se entiende.
  bool compila(const char* s, int largo, Resolutor res, void* yo);
  float evalua(const Entorno& e) const;
  static bool esFuncion(const char* s, int n);  // ¿acaba s en el nombre de una función?
};

}  // namespace demiurgo
