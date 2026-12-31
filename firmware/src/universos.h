// Generado por herramientas/datos.py a partir de universos/. No se edita a mano.
#pragma once
struct DeFabrica { const char *id, *texto; };
static const DeFabrica DE_FABRICA[] = {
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
    {"galaxia", R"GEN(UNIVERSO "Mil soles"
CIELO #02020a #05040f #02020a estrellas=90
LUZ 40
GRAVEDAD cero
ELEMENTO polvillo solido c=#eaf2ff,#7f9fff,#6a3fc0,#140a2a vida=3 luz=1
ELEMENTO nucleo solido c=#fffbe8,#ffe6a0,#ffb860 luz=9 brilla=4
CRIATURA sol 340 libre punto c=#ffffff vel=16 inercia=92 deja=polvillo tam=1.8 grupo=-30 ve=9
PINTA nucleo elipse 50 50 5 4
FIGURA sol "min(cos(2*a-5*log(r+0.04)+t*0.5)-0.1,(1-r)*6)"
DEDO atrae
)GEN"},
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
    {"ojo", R"GEN(UNIVERSO "Alguien mira"
CIELO #0a0a14 #14101e #0a0a14
LUZ 40
GRAVEDAD cero
ELEMENTO fibra solido c=#f4ffe0,#7ff0a0,#1f8f7a,#0a2a2c vida=2.6 luz=2
ELEMENTO ambar solido c=#fff0b0,#ffb040,#8a4a10,#2a1606 vida=1.6 luz=2
ELEMENTO borde solido c=#ffffff,#a8b8e0,#3a4468 vida=1.2
CRIATURA parpado 110 libre punto c=#ffffff vel=34 inercia=85 deja=borde
CRIATURA iris 210 libre punto c=#e8ffd8 vel=22 inercia=80 deja=fibra tam=1.4
CRIATURA niña 60 libre punto c=#fff0c0 vel=16 inercia=85 caos=12 deja=ambar
FIGURA parpado "0.56*(1-(x/0.97)^2)*(1-0.95*(fract(t/6)<0.05))-abs(y)"
FIGURA iris "0.26+0.045*sin(16*atan2(y-(ty-50)/120,x-(tx-50)/80)+t)-hypot(x-(tx-50)/80,y-(ty-50)/120)"
FIGURA niña "0.08+(100-sala)/900-hypot(x-(tx-50)/80,y-(ty-50)/120)"
DEDO nada
DI "Te veo. Pasa el dedo despacio."
)GEN"},
    {"hormiguero", R"GEN(UNIVERSO "Hormiguero"
CIELO #8ec5e8 #bfe0f0 #f0e6c8
LUZ 95
ELEMENTO suelo solido c=#7a5232,#8a6040,#6a4528
ELEMENTO tunel solido blando c=#1a0f08,#24150b,#3a2413,#5a3a22 vida=8>suelo
PINTA suelo terreno 22 7
PINTA piedra manchas 7 5 0 45 100 95 sobre=suelo
PINTA hierba brotes 5 sobre=suelo
PINTA madera arbol 86 22
PINTA tunel elipse 50 60 9 5 sobre=suelo
PINTA tunel linea 50 20 50 60 2 sobre=suelo
CRIATURA obrera 60 nada forma=hormiga c=#ffcf80,#ffe8b0 en=tunel come=suelo busca=tunel vel=13 caos=12 ve=14 tam=0.9
CRIATURA mariposa 3
)GEN"},
    {"aurora", R"GEN(UNIVERSO "Aurora"
CIELO #030716 #071230 #10264a estrellas=110
LUZ 40
TEMPERATURA -12
BORDE envuelve
ELEMENTO aurora gas d=1 c=#d8ffe8,#3dff9a,#1f9fb0,#5a2a9a vida=2.4 luz=1
ELEMENTO suelo solido c=#eef6ff,#dce8f8,#c8d8f0
PINTA suelo terreno 84 9
PINTA madera arbol 10 32 tipo=pino
PINTA madera arbol 20 22 tipo=pino
PINTA madera arbol 88 36 tipo=pino
PINTA madera arbol 78 24 tipo=pino
CRIATURA velo 200 libre punto c=#d8ffe8 vel=20 inercia=80 deja=aurora caos=10
FIGURA velo "y+0.12-0.16*sin(x*2.36+t*0.4)-0.09*sin(x*4.72-t*0.7)"
CRIATURA reno 4 anda forma="....+.+|.....#.|#####..|#####..|#...#.." c=#8a6a4a,#e8d8c0 vel=4 tam=1.8
)GEN"},
    {"corazon", R"GEN(UNIVERSO "Un corazón"
CIELO #1a0410 #2a0818 #12030a
LUZ 95
GRAVEDAD cero
ELEMENTO musculo solido c=#fff0e8,#ff5a6a,#c01838,#8a1030 pulso=11 luz=1
PINTA musculo formula "(x*1.1)^2+(-y*1.1+0.16-0.62*sqrt(abs(x)))^2<0.72"
CADA 1.5 HAZ EXCITA 50 32 5
CADA 24 HAZ PINTA musculo formula "(x*1.1)^2+(-y*1.1+0.16-0.62*sqrt(abs(x)))^2<0.72" ; DESTELLO #ffffff ; EXCITA 50 50 70
DEDO borra 4
DI "La chispa corre de célula en célula. Hazle una herida y verás."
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
    {"neon", R"GEN(UNIVERSO "Neón bajo la lluvia"
CIELO #0a0618 #1e0e38 #4a1c58
LUZ 40
ESPEJO y
BORDE abierto
ELEMENTO agua liquido vida=0.8 c=#8fb0ff,#5a7fd0 luz=1
ELEMENTO torre solido c=#0e0c1e,#17122a,#201838
ELEMENTO ventana solido c=#ffcf7a,#ffb04a luz=2
ELEMENTO rosa solido c=#ff4fd8,#ff9af0 luz=7 brilla=3
ELEMENTO cian solido c=#3ff0ff,#b0ffff luz=7 brilla=2
REPITE 11 HAZ PINTA torre rect i*9.4 rnd(4,30) i*9.4+rnd(6,9.2) 50
PINTA torre rect 14 16 40 50
PINTA torre rect 58 22 88 50
REPITE 110 HAZ PINTA ventana circulo rnd(100) rnd(8,48) 0.6 sobre=torre
PINTA rosa texto "HOTEL" 27 27 10 sobre=todo
PINTA cian texto "RAMEN" 73 34 10 sobre=todo
PINTA rosa linea 50 6 50 40 1 sobre=todo
EMISOR agua 50 0 ritmo=700 ancho=110 vy=90 vx=12
CADA rnd(5,11) HAZ DESTELLO #8a5fd0
)GEN"},
    {"lobos", R"GEN(UNIVERSO "Lobos y ovejas"
CIELO #5a4028 #6a4c30 #5a4028
LUZ 100
GRAVEDAD cero
ELEMENTO pasto solido c=#4f9f3a,#5cad44,#438f32
PINTA pasto todo
REACCION vacio+pasto=pasto+pasto 1
CRIATURA oveja 50 libre forma=oveja c=#ffffff,#2a2a2a vel=6 caos=20 inercia=80 come=pasto cria=170 hambre=9 grupo=8 ve=16
CRIATURA lobo 5 libre forma="##...##|.######|.#...#." c=#22222c,#000000 vel=9 caos=15 inercia=85 caza=oveja cria=4 hambre=16 ve=20 tam=1.4
CADA 15 HAZ DI "{oveja} ovejas y {lobo} lobos."
CUANDO oveja<6 y t>5 HAZ NACE oveja 12 rnd(100) rnd(100) 12
CUANDO lobo<1 y t>5 HAZ TRAS 10 HAZ NACE lobo 3 rnd(100) rnd(100) 5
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
    {"ardora", R"GEN(UNIVERSO "Mar de ardora"
CIELO #02030c #050a1c #0a1630 estrellas=120
LUZ 14
ELEMENTO ardora solido c=#eaffff,#3ff0ff,#0a5a90,#041a38 pulso=12 luz=3
PINTA ardora formula "y>0.18+0.03*sin(x*5)+0.02*sin(x*13)"
PINTA roca poligono 0 62 10 58 18 66 26 78 34 100 0 100 sobre=todo
PINTA madera arbol 8 26 y=58
CADA rnd(2,4) HAZ EXCITA rnd(30,100) rnd(66,95) 2
CUANDO toque HAZ EXCITA tx ty 5
CRIATURA luciernaga 5
DI "Hay noches en que el mar se enciende al tocarlo."
)GEN"},
    {"reloj", R"GEN(UNIVERSO "Hora de arena"
CIELO #1a1420 #2b1c28 #45302e
LUZ 80
ELEMENTO letra solido c=#ffe9b0,#e0a030 vida=9>arena brilla=3
PINTA letra texto "{reloj}" 50 34 34
CADA 12 HAZ PINTA letra texto "{reloj}" 50 34 34 ; QUITA arena
)GEN"},
    {"luciernagas", R"GEN(UNIVERSO "La hora en luciérnagas"
CIELO #050a1c #0a1630 #14284a estrellas=70
LUZ 26
PINTA tierra terreno 88 9
PINTA hierba brotes 7 densidad=80 sobre=tierra
PINTA madera arbol 5 30
PINTA madera arbol 96 26
CRIATURA lucero 280 libre punto c=#e8ff8a,#b0e040 vel=22 inercia=70 caos=20 luz=3 tam=1.8
FIGURA lucero texto "{reloj}" 50 40 26
CADA 30 HAZ FIGURA lucero no ; TRAS 3 HAZ FIGURA lucero texto "{reloj}" 50 40 26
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
    {"meteoros", R"GEN(UNIVERSO "Defiende la ciudad"
CIELO #0a0f24 #1c1f42 #5a3550 estrellas=80
LUZ 62
PINTA tierra terreno 90 5 30
ELEMENTO muro solido c=#5b6573,#8b97a4
ELEMENTO ventana solido c=#ffd76a luz=4
ELEMENTO meteoro polvo d=90 cae=3 c=#fff6c0,#ffa030,#ff5a10 luz=7 vida=5>humo
REPITE 9 HAZ PINTA muro rect 6+i*10 rnd(68,80) 13+i*10 92
PINTA ventana puntos 70 0 70 100 90 sobre=muro
REACCION meteoro+muro=fuego+fuego 60
REACCION meteoro+ventana=fuego+fuego 60
REACCION fuego+muro=fuego+humo 3
DEDO explota 10
CADA max(0.5,2.6-t/35) HAZ EMISOR meteoro rnd(5,95) 0 ritmo=500 vx=rnd(-25,25) vy=40 dura=0.25
CUANDO muro<2.5 y t>5 HAZ DI "La ciudad ha caído. Aguantaste {t} segundos." ; QUITA reglas
DI "Toca los meteoros antes de que lleguen."
)GEN"},
    {"jardin", R"GEN(UNIVERSO "Un jardín en un minuto"
CIELO #6fb8e8 #b0dcf0 #f8ecd0
LUZ 100
PINTA tierra terreno 86 8
ELEMENTO tallo solido blando c=#3f9f4a,#57b85a,#2f8a3e
ELEMENTO boton solido blando c=#ffe27a,#ffc93a
ELEMENTO petalo solido blando c=#ff5f8f,#ff9ac0,#ffd0e0
ELEMENTO azulete solido blando c=#5f7fff,#9ab0ff,#d8e0ff
PINTA tallo brotes 1 densidad=9 sobre=tierra
REACCION tallo+vacio=tallo+tallo 40 max=1 dir=vertical
REACCION tallo+vacio=tallo+tallo 5 max=1 dir=arriba tambien
REACCION tallo+vacio=tallo+boton 3 max=1 dir=arriba tambien
REACCION boton+vacio=boton+petalo 12 max=1
REACCION boton+vacio=boton+azulete 8 max=1 tambien
CRIATURA abeja 6 busca=boton
CRIATURA mariposa 6 busca=petalo
CADA 60 HAZ QUITA tallo ; QUITA petalo ; QUITA azulete ; QUITA boton ; PINTA tallo brotes 1 densidad=9 sobre=tierra
DEDO boton 1
)GEN"},
    {"lampara", R"GEN(UNIVERSO "Lámpara de lava"
CIELO #1a0a12 #2a0f1c #1a0a12
LUZ 45
GRAVEDAD cero
ELEMENTO cristalera solido c=#3b2a44,#5c4468
ELEMENTO licor liquido d=50 c=#5a1440,#6a1a4c
ELEMENTO cera solido blando c=#ffb040,#f0702a,#b8321e,#6a1838 vida=0.8>licor luz=2
PINTA licor rect 26 4 74 96
PINTA cristalera rect 23 0 26 100
PINTA cristalera rect 74 0 77 100
PINTA cristalera rect 23 96 77 100
PINTA cristalera rect 23 0 77 4
CRIATURA burbujon 13 nada bola en=licor,cera c=#ffd870,#ff6a1a vel=5 inercia=97 tam=8 grupo=25 ve=20 deja=cera luz=1
CRIATURA gota 26 nada bola en=licor,cera c=#ffd870,#ff6a1a vel=7 inercia=97 tam=4 grupo=25 ve=16 deja=cera
FUERZA "-x*y*3+0.6*sin(t*0.3+y*3)" "2.2-5.5*(abs(x+0.12*sin(t*0.2))<0.24)"
DEDO mueve
)GEN"},
    {"caja", R"GEN(UNIVERSO "La caja que gira"
CIELO #14101e #1e182c #281e3c
LUZ 95
ELEMENTO tintarosa liquido d=70 fluye=8 c=#ff4f8a,#ff7aa8
ELEMENTO tintacian liquido d=50 fluye=8 c=#2ad1e0,#5af0f0
ELEMENTO tintasol liquido d=30 fluye=8 c=#ffd23f,#ffe98a
ELEMENTO clavo solido c=#f4ecff,#c8b8e8
REPITE 15 HAZ PINTA clavo circulo 12+(i%5)*19 20+floor(i/5)*30 3
PINTA tintarosa rect 0 76 100 100
PINTA tintacian rect 0 58 100 76
PINTA tintasol rect 0 42 100 58
CADA 9 HAZ GRAVEDAD 90+90*floor(t/9)
DEDO clavo 3
)GEN"},
    {"galerna", R"GEN(UNIVERSO "Galerna"
CIELO #0a0e18 #1a2434 #33445a
LUZ 52
ELEMENTO rayo solido c=#ffffff,#d8e8ff vida=0.15 luz=10
ELEMENTO lluvia liquido d=40 cae=7 c=#a8c4ff,#7090d0 vida=1.2
ELEMENTO luzfaro solido c=#fff6c0,#ffd860 luz=9
ELEMENTO agua fluye=12
PINTA agua rect 0 56 100 100
PINTA roca poligono 76 100 82 58 88 52 95 52 100 60 100 100 sobre=todo
DIBUJA 91 43 9 m=ladrillo b=marmol l=luzfaro ".lll.|.bbb.|.mmm.|.bbb.|.mmm.|bbbbb|mmmmm"
CRIATURA barco 1 anda forma="...#...|...##..|...###.|#######|.#####." c=#f0e0c0,#6a4028 tam=3 vel=5 caos=0
EMISOR lluvia 50 0 ritmo=300 ancho=100 vx=-60 vy=90
CADA 0.1 HAZ GRAVEDAD 90+26*sin(t*0.9)
CADA rnd(4,8) HAZ DESTELLO #cfe0ff ; PINTA rayo linea 40+30*sin(floor(t)) 0 44+30*sin(floor(t)) 20 1 ; PINTA rayo linea 44+30*sin(floor(t)) 20 38+30*sin(floor(t)) 38 1 ; PINTA rayo linea 38+30*sin(floor(t)) 38 42+30*sin(floor(t)) 58 1
)GEN"},
    {"cueva", R"GEN(UNIVERSO "Gruta de cristal"
CIELO #0a1420 #0e1c2c #143040
LUZ 48
PINTA roca todo
PINTA vacio formula "noise(x*2.2+3,y*2.6)>0.46"
ELEMENTO cristal luz=3 brilla=6
PINTA cristal brotes 9 densidad=14 sobre=roca
PINTA agua rect 0 78 100 100
ELEMENTO hongo solido c=#7dffcf,#1fb98f luz=6 brilla=3
PINTA hongo brotes 3 densidad=14 sobre=roca
CRIATURA luciernaga 18
CRIATURA medusa 6
EMISOR agua 35 5 ritmo=50
DI "Bajo la montaña, los hongos inventaron la luz."
)GEN"},
    {"escarcha", R"GEN(UNIVERSO "Escarcha en la ventana"
CIELO #0a1228 #1c2c58 #3a4a7a
LUZ 75
TEMPERATURA -8
GRAVEDAD cero
ELEMENTO vaho gas d=4 c=#22345e,#1c2c50
ELEMENTO escarcha solido c=#ffffff,#d8ecff,#a8d0f0 brilla=2 calor=4>vaho
ELEMENTO aliento gas d=5 c=#8fa8c8,#5a7298 temp=70 vida=1.2
PINTA vaho todo densidad=26
PINTA escarcha puntos 14 0 0 100 0
PINTA escarcha puntos 14 0 100 100 100
PINTA escarcha puntos 10 0 0 0 100
PINTA escarcha puntos 10 100 0 100 100
REACCION escarcha+vaho=escarcha+escarcha 60 max=2
DEDO aliento 7
CADA 90 HAZ PINTA vaho formula "r<1.2" sobre=escarcha
DI "Échale el aliento: tu dedo es cálido."
)GEN"},
    {"reinos", R"GEN(UNIVERSO "Piedra, papel, tijera"
CIELO #101018 #ffffff #101018
LUZ 100
GRAVEDAD cero
ELEMENTO puño solido c=#ff3d5a,#ff5a4a,#e02a4a
ELEMENTO papel solido c=#ffd23f,#ffdf6a,#f7b52a
ELEMENTO tijera solido c=#2ad1c9,#22b4d0,#46dcd0
PINTA puño todo
PINTA papel formula "ruido(x*4,y*4)>0.5" sobre=todo
PINTA tijera formula "ruido(x*4+9,y*4+5)>0.56" sobre=todo
REACCION puño+tijera=puño+puño 20
REACCION tijera+papel=tijera+tijera 20
REACCION papel+puño=papel+papel 20
CADA 5 HAZ PINTA tijera disco rnd(100) rnd(100) rnd(16,34) sobre=todo
CADA 7 HAZ PINTA papel disco rnd(100) rnd(100) rnd(16,34) sobre=todo
CADA 6 HAZ PINTA puño disco rnd(100) rnd(100) rnd(16,34) sobre=todo
DEDO tijera 6
)GEN"},
    {"neuronas", R"GEN(UNIVERSO "Lo que piensa la noche"
CIELO #02030a #04061a #060414
LUZ 20
PINTA neurona formula "ruido(x*3,y*3)>0.42"
CADA 1.2 HAZ EXCITA rnd(100) rnd(100) 3
DEDO explota
)GEN"},
    {"caldo", R"GEN(UNIVERSO "Caldo primordial"
CIELO #04050a #070912 #0b0d1a
LUZ 25
BORDE envuelve
ELEMENTO brasaroja solido c=#ff5a4f,#7a1f2a,#1a0810 vida=1.5 luz=2
ELEMENTO brasaverde solido c=#6ee56a,#1f6a3a,#08180f vida=1.5 luz=2
ELEMENTO brasazul solido c=#5aa8ff,#1f3f8a,#080f20 vida=1.5 luz=2
CRIATURA rojo 100 libre punto c=#ffd0c8 tam=2 vel=17 inercia=80 ve=16 luz=2 grupo=35 deja=brasaroja
CRIATURA verde 100 libre punto c=#dcffd8 tam=2 vel=17 inercia=80 ve=16 luz=2 grupo=-20 deja=brasaverde
CRIATURA azul 80 libre punto c=#d8e8ff tam=2 vel=17 inercia=80 ve=16 luz=2 grupo=15 deja=brasazul
ATRAE rojo verde 60
ATRAE verde rojo -35
ATRAE verde azul 55
ATRAE azul rojo 45
ATRAE rojo azul -30
CADA 45 HAZ ATRAE rojo verde rnd(-80,80) ; ATRAE verde azul rnd(-80,80) ; ATRAE azul rojo rnd(-80,80) ; DI "Cambian de amores."
DEDO empuja
)GEN"},
    {"caravana", R"GEN(UNIVERSO "Caravana"
CIELO #2a1a4a #c0506a #ffb060 estrellas=20
LUZ 66
ELEMENTO piramide solido blando c=#6a3a4e,#7a4656
PINTA piramide poligono 58 90 75 38 92 90
PINTA piramide poligono 80 90 91 54 102 90
PINTA arena terreno 76 18
CRIATURA camello 6 anda forma="......##|..##..#.|.######.|.######.|.#.#.#.#" c=#4a2414,#3a1c10 vel=5 caos=0 junta=100 grupo=20 tam=2.2
CRIATURA buitre 3 vuela forma=pajaro c=#2a1420 vel=8 tam=1.6
CADA 16 HAZ VIENTO 50 -8 ; TRAS 3 HAZ VIENTO no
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
    {"principio", R"GEN(UNIVERSO "En el principio"
CIELO #000000 #000000 #000000
LUZ 30
GRAVEDAD cero
BORDE envuelve
ELEMENTO luzpura solido c=#ffffff,#ffd27a,#d0408a,#241046 vida=1.6 luz=3
CRIATURA quark 0 libre punto c=#ffffff vel=40 inercia=97 caos=3 ve=11 grupo=-100 deja=luzpura luz=2 tam=2
DI "Al principio no había nada."
PAUSA 4
CALLA
PAUSA 1
DESTELLO #ffffff
NACE quark 340 50 50 3
PAUSA 4
DI "Luego hubo demasiado de todo."
PAUSA 6
ATRAE quark quark 90
DI "Y después, todo empezó a echarse de menos."
PAUSA 9
CIELO #02020a #060414 #02020a estrellas=60
ELEMENTO luzpura solido c=#eaf2ff,#7f9fff,#6a3fc0,#140a2a vida=3
ATRAE quark quark -30
FIGURA quark "min(cos(2*a-5*log(r+0.04)+t*0.5)-0.1,(1-r)*6)"
PAUSA 6
DI "Trece mil millones de años más tarde, alguien lo está mirando."
)GEN"},
    {"puente", R"GEN(UNIVERSO "El puente"
CIELO #f4f6f9 #e6ebf0 #cdd6de
LUZ 100
ELEMENTO orilla solido c=#c4ccd4,#b4bdc7
PINTA orilla rect 0 74 22 100
PINTA orilla rect 78 74 100 100
PIEZAS 10 largo=6,8,6,4,6,8,6,8,6,6 c=#c91a09,#0055bf,#f2cd37,#237841,#fe8a18
APRENDE puente
DI "Hay alguien aquí que quiere cruzar. No sabe cómo."
CUANDO epoca>1 y cerrado<1 HAZ DI "Época {epoca}. {fallos} fallos de {intentos}: ya sabe un poco más."
CUANDO epoca>2 y cerrado<1 HAZ DI "Época {epoca}. Ha aprendido hasta dónde puede volar una pieza."
CUANDO epoca>3 y cerrado<1 HAZ DI "Época {epoca}. Esta vez casi no duda."
CUANDO cerrado>0 HAZ TITULO "Ya se puede cruzar" ; DI "{intentos} intentos, {fallos} caídas, {epoca} épocas. Nadie le dijo cómo."
CUANDO toque HAZ SI cerrado>0 HAZ APRENDE puente ; DI "Lo tira para volver a hacerlo. Se acuerda de todo."
)GEN"},
    {"alguien", R"GEN(UNIVERSO "Alguien"
CIELO #05050c #0a0a18 #101022 estrellas=50
HABITANTE
)GEN"},
    {"dali", R"GEN(UNIVERSO "El tiempo blando"
CIELO #1f5f86 #f6cf7a #c98a3a
LUZ 100
ELEMENTO llano solido c=#e6b05a,#e2a94f,#dea24a luz=1
ELEMENTO hondo solido c=#c07a36,#b87232,#c6823c luz=1
ELEMENTO sombra solido c=#6e4029,#653a26,#75452c luz=1
ELEMENTO mar solido c=#4f9fb0,#5fb0bc,#438fa4,#8fd0cc brilla=1 luz=1
ELEMENTO risco solido c=#cf9038,#c68a34,#d89a42 luz=1
ELEMENTO mesa solido c=#4a2a20,#42261e,#522f24 luz=1
ELEMENTO rama solido c=#b79a72,#9c8060,#87694c luz=1
ELEMENTO esfera solido c=#e4f0ee,#d8eaec,#eef5ee luz=2
ELEMENTO aro solido c=#e8b23a,#c98a22,#ffd76a luz=1
ELEMENTO aguja solido c=#2a1c2a,#33222e
ELEMENTO huevo solido c=#fbf3df,#f6ead0,#fffaf0 luz=1
ELEMENTO gota liquido c=#f2f6ec,#f0d080,#b8d4d8 d=60 fluye=1 espesa=50 luz=2 vida=7
PINTA llano rect 0 45 100 100
PINTA hondo formula "y>0.28+0.9*ruido(x*1.3,y*26)-0.3" 0 45 100 100 sobre=llano
PINTA sombra formula "y>0.95+0.9*ruido(x*1.1+5,y*22)-0.35" 0 45 100 100 sobre=todo
PINTA mar rect 40 41 100 46
PINTA risco poligono 72 47 74 36 78 31 82 30.5 83.6 32.8 87 24 88.4 31 89.5 31.8 90.5 29.4 91.5 31.4 92.6 29.8 93.6 32.6 95.6 30 98.5 34 100 47 sobre=todo
PINTA aguja linea 79.6 34.6 82 36 0.9 sobre=risco
PINTA aguja linea 82 36 84.4 35.4 0.9 sobre=risco
PINTA sombra linea 89 33.6 92.4 33.2 0.7 sobre=risco
PINTA sombra poligono 72 47 100 47 100 41 90 40 80 44 sobre=risco
PINTA mesa poligono 0 62 21 62 27 66 27 100 0 100 sobre=todo
PINTA rama poligono 0 62 21 62 27 66 0 66 sobre=mesa
PINTA rama linea 9 64 11 40 3.6
PINTA rama linea 11 41 8 22 2.8
PINTA rama linea 8 23 13 9 1.7
PINTA rama linea 9 28 2 16 1.5
PINTA rama linea 10.5 34 24 29 2.4
PINTA rama linea 24 29 44 31 1.8
PINTA aro formula "abs(x+0.42)<0.165+0.03*sin(y*9) y y>-0.46-0.05*cos((x+0.42)*9) y y<0.02+0.14*sin((x+0.42)*8+1)" sobre=todo
PINTA esfera formula "abs(x+0.42)<0.135+0.03*sin(y*9) y y>-0.425-0.05*cos((x+0.42)*9) y y<-0.02+0.14*sin((x+0.42)*8+1)" sobre=aro
PINTA aguja linea 33.5 38 36.5 47 1.2 sobre=esfera
PINTA aguja linea 33.5 38 31 42 1.2 sobre=esfera
PINTA aro poligono 10 60 24 59 31 63 32.5 74 31.5 84 28.5 87 26 82 25.5 70 21 65 9 64 sobre=todo
PINTA esfera poligono 12 61 23 60.5 29.6 64 31 74 30 82 28.6 84.5 27.4 80 27 69 22 63.8 11 63 sobre=aro
PINTA aguja linea 27 65 29.5 76 1.2 sobre=esfera
PINTA aguja linea 27 65 17 62 1.1 sobre=esfera
PINTA sombra poligono 50 73 62 73 46 80 36 79 sobre=todo
PINTA aguja elipse 57 53 4.6 4 sobre=todo
PINTA aguja elipse 61.6 51 2.2 3 sobre=todo
PINTA aguja linea 63 52 65 57 1 sobre=todo
PINTA aguja linea 65 57 66.6 54.6 0.7 sobre=todo
PINTA aguja linea 53.6 54 52.4 63 0.8 sobre=todo
PINTA aguja linea 52.4 63 53 73 0.6 sobre=todo
PINTA aguja linea 55.4 55 56.2 64 0.8 sobre=todo
PINTA aguja linea 56.2 64 55.4 74 0.6 sobre=todo
PINTA aguja linea 59 55 58.4 63 0.8 sobre=todo
PINTA aguja linea 58.4 63 59.4 73 0.6 sobre=todo
PINTA aguja linea 60.8 54 62 62 0.8 sobre=todo
PINTA aguja linea 62 62 61.4 74 0.6 sobre=todo
PINTA aro rect 55 48 59 49.4 sobre=todo
PINTA rama poligono 55.8 48 58.4 48 57.6 38 57.1 36.4 56.6 38 sobre=todo
PINTA sombra poligono 78 90 86 92 60 98 50 97 sobre=todo
PINTA huevo elipse 82 80 8.5 12 sobre=todo
PINTA aguja linea 78 71 81 74 0.8 sobre=huevo
PINTA aguja linea 81 74 83 71 0.8 sobre=huevo
PINTA aguja linea 83 71 87 75 0.8 sobre=huevo
CRIATURA mariposa 2
NACE hormiga 10 10 60 6
EMISOR gota 60.4+3*sin(t*0.7) 36+9*fract(t/80) ritmo=3
EMISOR gota 37 57 ritmo=0.6
EMISOR gota 29 88 ritmo=0.5
PINTA aro circulo 62 19 13.5
PINTA esfera circulo 62 19 11.75 sobre=aro
CADA 4 HAZ PINTA aro formula "hypot((x-0.32)/0.27,(y+0.62)/(0.27*(1+(y>-0.62)*fract(t/80)*(0.25+(1+0.5*sin(x*9))*max(0,sin(x*34-6.2))^2))))<1" 52 19 72 48 sobre=vacio
PAUSA 0.5
CADA 4 HAZ PINTA esfera formula "hypot((x-0.32)/0.235,(y+0.62)/(0.235*(1+(y>-0.62)*fract(t/80)*(0.25+(1+0.5*sin(x*9))*max(0,sin(x*34-6.2))^2))))<1" 52 19 72 48 sobre=aro
PAUSA 0.5
CADA 4 HAZ PINTA esfera circulo 62 19 11.75 sobre=vacio
CADA 4 HAZ PINTA esfera circulo 62 19 11.75 sobre=aguja ; REPITE 12 HAZ PINTA aguja disco 62+7.4*sin(i*pi/6) 19-(10-(cos(i*pi/6)<0)*fract(t/80)*4)*cos(i*pi/6) 0.8 sobre=esfera
CADA 4 HAZ PINTA aguja linea 62 19 62+6*sin(minuto*pi/30) 19-8*cos(minuto*pi/30) 1 sobre=esfera ; PINTA aguja linea 62 19 62+3.8*sin((hora+minuto/60)*pi/6) 19-5*cos((hora+minuto/60)*pi/6) 1.6 sobre=esfera
CUANDO fract(t/80)<0.03 HAZ PINTA gota rect 50 33 74 48 sobre=esfera ; PINTA gota rect 50 33 74 48 sobre=aro
CADA 90 HAZ PINTA aro formula "abs(x+0.42)<0.165+0.03*sin(y*9) y y>-0.46-0.05*cos((x+0.42)*9) y y<0.02+0.14*sin((x+0.42)*8+1)" 24 24 46 62 sobre=todo
CADA 90 HAZ PINTA esfera formula "abs(x+0.42)<0.135+0.03*sin(y*9) y y>-0.425-0.05*cos((x+0.42)*9) y y<-0.02+0.14*sin((x+0.42)*8+1)" 24 24 46 62 sobre=aro
CADA 90 HAZ PINTA aguja linea 33.5 38 36.5 47 1.2 sobre=esfera ; PINTA aguja linea 33.5 38 31 42 1.2 sobre=esfera
CADA 90 HAZ PINTA aro poligono 10 60 24 59 31 63 32.5 74 31.5 84 28.5 87 26 82 25.5 70 21 65 9 64 sobre=vacio
CADA 90 HAZ PINTA esfera poligono 12 61 23 60.5 29.6 64 31 74 30 82 28.6 84.5 27.4 80 27 69 22 63.8 11 63 sobre=aro
CADA 30 HAZ SI mariposa<8 HAZ NACE mariposa 1 82 66 3
CUANDO sin(t/45)<-0.5 HAZ CIELO #070b24 #6a3a62 #2a1a30 estrellas=80 ; LUZ 30
CUANDO sin(t/45)>-0.3 y t>60 HAZ CIELO #1f5f86 #f6cf7a #c98a3a ; LUZ 100
CUANDO toque HAZ PINTA gota rect tx-3 ty-2 tx+3 ty+30 sobre=esfera ; PINTA gota rect tx-3 ty-2 tx+3 ty+30 sobre=aro ; PINTA gota disco tx ty 5 sobre=esfera
DEDO gota 3
)GEN"},
};
constexpr int N_DE_FABRICA = sizeof DE_FABRICA / sizeof DE_FABRICA[0];
