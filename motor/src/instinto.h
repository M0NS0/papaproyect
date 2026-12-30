// Demiurgo · instinto.h
// Lo que hace un universo cuando no hay una IA al otro lado: de vez en cuando se toma el
// pulso y provoca algo que tenga sentido con lo que hay en pantalla.
#pragma once
#include "motor.h"

namespace demiurgo {

class Instinto {
 public:
  float paciencia = 180;   // segundos que vive un universo antes de pedir relevo
  bool discreto = false;   // alguien acaba de dictar: no se toca nada
  int actos = 0;           // lo que lleva hecho en este universo
  void semilla(u32 s) { azar.semilla(s); }
  void renace();           // hay universo nuevo: empieza de cero
  // Llamar a menudo. Devuelve true cuando toca pasar a otro universo.
  bool paso(Motor& m);
  static int cuantos();
  static void provoca(Motor& m, int cual);  // ese impulso, ahora mismo

 private:
  Azar azar;
  float proximo = 0, ultimaVez = 0, visto = -1, calma = 0;
  u32 hechos = 0;
  int ultimo = -1;
};

}  // namespace demiurgo
