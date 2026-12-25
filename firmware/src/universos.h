// Generado por herramientas/datos.py a partir de universos/. No se edita a mano.
#pragma once
struct DeFabrica { const char *id, *texto; };
static const DeFabrica DE_FABRICA[] = {
    {"acuario", R"GEN(UNIVERSO "Arrecife"
CIELO #1a6fa0 #0d4a80 #06284f
LUZ 90
PINTA arena terreno 90 9
PINTA roca manchas 6 7 0 78 100 96
PINTA coral brotes 9 densidad=14 sobre=roca
PINTA alga brotes 24 densidad=5 sobre=arena
PINTA agua todo
CRIATURA pez 16
CRIATURA pez2 9 nada forma=pez c=#3df0d0,#1a4fd8 vel=9 tam=0.8 junta=60 grupo=14
CRIATURA tiburon 1 tam=1.6
CRIATURA medusa 4
EMISOR burbuja 22 88 ritmo=9
EMISOR burbuja 71 90 ritmo=6
)GEN"},
    {"bosque", R"GEN(UNIVERSO "Bosque al alba"
CIELO #2a3a66 #c58f8f #ffd9a0
PINTA tierra terreno 74 16
PINTA agua rect 0 82 100 100
PINTA madera arbol 14 50
PINTA madera arbol 34 38 tipo=pino
PINTA madera arbol 46 52 tipo=pino
PINTA madera arbol 70 58
PINTA madera arbol 90 44 tipo=palmera
PINTA hierba brotes 5 sobre=tierra
PINTA flor brotes 3 densidad=6 sobre=tierra
CRIATURA mariposa 6
CRIATURA oveja 5
CRIATURA pajaro 8
)GEN"},
    {"calei", R"GEN(UNIVERSO "Caleidoscopio"
CIELO #05020f #0a0420 #12062e
LUZ 60
ESPEJO xy
ELEMENTO tinta solido c=#fff0fa,#ff2d87,#7a0f5a,#1a0420 luz=3 vida=5
ELEMENTO cobalto solido c=#e8fbff,#3aa0ff,#2b2dff,#0a0838 luz=3 vida=4.5
ELEMENTO sol solido c=#fffbe0,#ffb020,#c03000,#200500 luz=3 vida=4
CRIATURA rosa 26 libre punto c=#ff9ad0 vel=26 inercia=90 deja=tinta tam=3 luz=2
CRIATURA azul 26 libre punto c=#9fd8ff vel=24 inercia=90 deja=cobalto tam=3 luz=2
CRIATURA dorada 20 libre punto c=#ffe08a vel=22 inercia=90 deja=sol tam=3 luz=2
FIGURA rosa "r-0.62-0.3*cos(6*a+t)"
FIGURA azul "r-0.42-0.3*sin(4*a-t*0.7)"
FIGURA dorada "r-0.2-0.12*cos(8*a+t*2)"
)GEN"},
    {"cueva", R"GEN(UNIVERSO "Gruta de cristal"
CIELO #04060c #070d18 #0a1420
LUZ 30
PINTA roca todo
PINTA vacio formula "noise(x*2.2+3,y*2.6)>0.5"
PINTA cristal brotes 7 densidad=8 sobre=roca
PINTA agua rect 0 78 100 100
ELEMENTO hongo solido c=#7dffcf,#1fb98f luz=4 brilla=3
PINTA hongo brotes 3 densidad=7 sobre=roca
CRIATURA luciernaga 14
CRIATURA medusa 5
EMISOR agua 35 5 ritmo=50
DI "Bajo la montaña, los hongos inventaron la luz."
)GEN"},
    {"fuego", R"GEN(UNIVERSO "Incendio"
CIELO #05060c #1a1220 #301a1a estrellas=70
LUZ 45
PINTA piedra terreno 82 10
PINTA hierba brotes 4
PINTA madera arbol 25 45
PINTA madera arbol 60 55
PINTA madera arbol 85 40
CRIATURA luciernaga 12
TRAS 3 HAZ PINTA fuego circulo 27 70 5
)GEN"},
    {"fuegosart", R"GEN(UNIVERSO "Fiesta sobre la ciudad"
CIELO #04050f #0b0f2a #1f1d44 estrellas=60
LUZ 40
ELEMENTO torre solido c=#10142a,#1c2340
ELEMENTO ventana solido c=#ffd27a,#ffb347 luz=2
REPITE 12 HAZ PINTA torre rect i*8.6 100-rnd(12,42) i*8.6+rnd(6,8.4) 100
REPITE 60 HAZ PINTA ventana circulo rnd(100) rnd(62,95) 0.6 sobre=torre
PINTA agua rect 0 94 100 100 sobre=todo
ELEMENTO rubi polvo d=25 cae=1 c=#ffffff,#ff6d8a,#ff2050,#5a0010 vida=1.4 luz=8
ELEMENTO jade polvo d=25 cae=1 c=#ffffff,#8dffb0,#20e070,#004a20 vida=1.4 luz=8
ELEMENTO zafiro polvo d=25 cae=1 c=#ffffff,#8dc8ff,#3a68ff,#0a1460 vida=1.4 luz=8
CADA rnd(0.8,1.8) HAZ EMISOR rubi rnd(10,90) rnd(12,45) ritmo=4500 abre=66 dura=0.04
CADA rnd(0.9,2) HAZ EMISOR jade rnd(10,90) rnd(12,45) ritmo=4500 abre=60 dura=0.04
CADA rnd(1,2.2) HAZ EMISOR zafiro rnd(10,90) rnd(12,45) ritmo=4500 abre=74 dura=0.04
)GEN"},
    {"isla", R"GEN(UNIVERSO "La isla que respira"
CIELO #0b1030 #35265c #d9705a estrellas=50
LUZ 85
PINTA agua rect 0 68 100 100
PINTA piedra poligono 30 100 44 40 52 40 72 100
PINTA vacio poligono 46 38 50 38 49 62 47 62
PINTA lava rect 46 50 50 62
PINTA tierra elipse 82 78 16 9
PINTA planta puntos 30 72 66 92 72
CRIATURA pez 14
CRIATURA pajaro 9
EMISOR lava 48 52 ritmo=25 vy=-70 abre=22
DI "Una isla joven escupe fuego sobre el mar."
)GEN"},
    {"neuronas", R"GEN(UNIVERSO "Lo que piensa la noche"
CIELO #02030a #04061a #060414
LUZ 20
PINTA neurona formula "ruido(x*3,y*3)>0.42"
CADA 1.2 HAZ EXCITA rnd(100) rnd(100) 3
DEDO explota
)GEN"},
    {"nieve", R"GEN(UNIVERSO "Aldea bajo la nieve"
CIELO #0d1530 #27365e #5b6b8f estrellas=30
LUZ 60
TEMPERATURA -6
PINTA tierra terreno 80 8
PINTA nieve brotes 2 densidad=95 sobre=tierra
DIBUJA 30 68 30 l=ladrillo t=madera v=luzcalida "..ttt..|.ttttt.|ttttttt|.lllll.|.lvlvl.|.lllll."
ELEMENTO luzcalida solido c=#ffe9a0,#ffb63a luz=6
DIBUJA 66 70 24 l=ladrillo t=madera v=luzcalida "..tt..|.tttt.|tttttt|.llll.|.lvvl.|.llll."
PINTA madera arbol 48 32 hojas=nieve
PINTA madera arbol 90 26 hojas=nieve
EMISOR nieve 50 0 ritmo=70 ancho=110
EMISOR humo 27 53 ritmo=14
VIENTO 0.15 0
CRIATURA persona 3
)GEN"},
    {"planeta", R"GEN(UNIVERSO "Un planeta pequeño"
CIELO #02030a #060818 #0a0820 estrellas=110
GRAVEDAD centro
PINTA roca circulo 50 50 22
PINTA lava circulo 50 50 9
PINTA tierra anillo 50 50 24 6
PINTA agua anillo 50 50 29 5
PINTA hierba brotes 3 densidad=60 sobre=tierra
PINTA madera arbol 50 16 y=22
PINTA madera arbol 73 14 y=52
PINTA madera arbol 38 13 y=74
CRIATURA oveja 3
CRIATURA pajaro 6
)GEN"},
    {"reloj", R"GEN(UNIVERSO "Hora de arena"
CIELO #1a1420 #2b1c28 #45302e
LUZ 80
ELEMENTO letra solido c=#ffe9b0,#e0a030 vida=9>arena brilla=3
PINTA letra texto "{reloj}" 50 34 34
CADA 12 HAZ PINTA letra texto "{reloj}" 50 34 34 ; QUITA arena
)GEN"},
};
constexpr int N_DE_FABRICA = sizeof DE_FABRICA / sizeof DE_FABRICA[0];
