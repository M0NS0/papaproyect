// Demiurgo · repertorio.h — con qué se inventa.
//
// No son universos: son maneras de que salga uno. Las normas se explican en gramatica.cpp.
#pragma once
#include "motor.h"

namespace demiurgo {

struct Norma { const char *nombre, *texto; };
struct Mundo { const char* nombre; u8 clase; const char *gestos, *leyes; };
struct Gesto { const char* nombre; u8 suelto; const char *si, *leyes; };  // suelto: lo que pesa donde nadie lo pide
struct Final { const char *nombre, *si, *leyes; };

static const char CLASES[] = "casa/pueblo,minimundo/escena,arte/cuadro/lienzo,alquimia/experimento,sueno";

static const char SILABAS_[] = "ka\nlu\nmi\nro\nte\nsu\nna\nvi\nzo\nbe\nfi\ngu\nla\nno\npe\nri\nsa\ntu\nxi\nlo\nme\nni\nkra\nbru\nsil\nmor\nven\ntar\nlum\nzar\nqui\nol";
// Palabras que en una orden significan otra cosa
static const char RESERVADAS[] =
    "polvo,solido,liquido,gas,todo,no,si,rosa,luz,calor,nada,vuela,anda,libre,cae,luna,sala,vivos,cambio,suyo,mina,mira,"
    "centro,radio,trazo,turno,paso,alto,bola,tubo,arbol,pino,roble,puntos,linea,texto,rect";

// Cinco colores que se llevan bien
static const u32 COMPANIAS[][5] = {
    {0x264653, 0x2a9d8f, 0xe9c46a, 0xf4a261, 0xe76f51}, {0xd9ed92, 0x76c893, 0x34a0a4, 0x1a759f, 0x184e77}, {0xffcdb2, 0xffb4a2, 0xe5989b, 0xb5838d, 0x6d6875},
    {0x003049, 0xd62828, 0xf77f00, 0xfcbf49, 0xeae2b7}, {0x5f0f40, 0x9a031e, 0xfb8b24, 0xe36414, 0x0f4c5c}, {0xf72585, 0x7209b7, 0x3a0ca3, 0x4361ee, 0x4cc9f0},
    {0x606c38, 0x283618, 0xfefae0, 0xdda15e, 0xbc6c25}, {0x8ecae6, 0x219ebc, 0x023047, 0xffb703, 0xfb8500}, {0xcdb4db, 0xffc8dd, 0xffafcc, 0xbde0fe, 0xa2d2ff},
    {0x335c67, 0xfff3b0, 0xe09f3e, 0x9e2a2b, 0x540b0e}, {0x2b2d42, 0x8d99ae, 0xedf2f4, 0xef233c, 0xd90429}, {0x05668d, 0x028090, 0x00a896, 0x02c39a, 0xf0f3bd},
    {0xff6f59, 0x254441, 0x43aa8b, 0xb2b09b, 0xef3054}, {0x0b132b, 0x1c2541, 0x3a506b, 0x5bc0be, 0x6fffe9}, {0xf9dc5c, 0xe8eddf, 0x242423, 0x333533, 0xcfdbd5},
    {0x780116, 0xf7b538, 0xdb7c26, 0xd8572a, 0xc32f27}, {0x9bf6ff, 0xa0c4ff, 0xbdb2ff, 0xffc6ff, 0xfdffb6}, {0x13070c, 0x5f1a37, 0xb33951, 0xe3d081, 0x91c7b1},
};
constexpr int N_COMPANIAS = sizeof COMPANIAS / sizeof COMPANIAS[0];

// ================================================================ trozos con los que se hace lo demás
static const Norma NORMAS[] = {
    // --- fórmulas: donde valen más de 0 hay materia
    {"campo", R"G(2:ruido(x*[2~6],y*[2~6])-[0.45~0.60]
sin(x*[4~13])*cos(y*[4~13])-[-0.20~0.45]
2:sin(r*[8~28]+a*[0|1|2|3|5|-2])-[0.00~0.70]
sin(a*[3~9]+r*[3~14])-[0.00~0.60]
ruido(r*[3~9],a*[1~3])-[0.45~0.60]
2:sin(x*[5~14]+[1~5]*ruido(x*2,y*[2~5]))-[0.00~0.60]
sin(y*[6~22]+[2~6]*ruido(x*[1~3],y*2))-[0.00~0.60]
fract(x*[1~4]+ruido(x*3,y*3)*[0.5~2.0])-[0.50~0.80]
mod(floor(x*[3~9])+floor(y*[3~9]),[2~4])-0.5
sin(x*[3~9]+sin(y*[3~9])*[1~3])-[0.10~0.60]
[0.05~0.12]-abs(fract(ruido(x*[1~3],y*[1~3])*[4~9])-0.5)*[0.4~1.0]
0.12-abs(sin(x*[3~8])*cos(y*[3~8])-[-0.30~0.30])
[0.2~0.5]-hypot(fract(x*[1.0~3.0])-0.5,fract(y*[1.0~3.0])-0.5)
abs(sin(a*[2~7]))*[0.6~1.0]-r)G"},
    {"silueta", R"G([0.5~0.8]-r
[0.45~0.75]-hypot(x*[0.6~1.6],y*[0.6~1.6])
[0.4~0.7]+0.1*sin(a*[3~12])-r
[0.4~0.6]+[0.05~0.25]*ruido(a*2+9,[1~9])-r
[0.6~0.8]-max(abs(x),abs(y))
[0.6~0.9]-abs(x)-abs(y)
max([0.3~0.5]-hypot(x-[0.2~0.5],y),[0.3~0.5]-hypot(x+[0.2~0.5],y))
0.6-r*(1+0.4*abs(cos(a*[1.5|2|2.5|3])))
min(0.75-r,r-[0.25~0.45])
0.55-hypot(x,y*1.2-abs(x)*0.7))G"},
    {"donde", "[5~95] [5~95]\n[20~80] [15~70]\n50 50"},
    {"aqui", "[10~90] [15~85] [2~7]"},
    {"figura", R"G(espiral
2:rosa
lisaju
espiro
girasol
atractor
helecho
estrella
raices
cuerdas)G"},
    {"trazos", R"G(TRAZA &[tintas|tintas|unas] &[figura] [20~80] [25~75] [18~45] grosor=[0.6~1.6] por=[radio|angulo|ruido|paso|trazo]
TRAZA &[tintas|unas] [rosa|espiro|raices|helecho|lisaju|estrella] 50 50 [30~48] sim=[3~9] grosor=[0.5~1.2] por=[radio|paso|ruido]
TRAZA &[tintas|unas] [flujo|goteo|circuito] n=[1500~3500] grosor=[0.6~1.4] por=[trazo|ruido|alto])G"},
    {"tintas", "t1,t2,t3,t4,t5\nt1,t2,t3\nt2,t4,t5\nt5,t3,t1,t2"},
    {"unas", "t1,t3\nt2,t5\nt4\nt1\nt3,t4,t2"},
    {"una", "t1\nt2\nt3\nt4\nt5"},
    {"pinceles", R"G(ELEMENTO t1 solido c=[$1|$1,$1+]
ELEMENTO t2 solido c=[$2|$2,$2-]
ELEMENTO t3 solido c=[$3|$3,$3+]
ELEMENTO t4 solido c=[$4|$4,$4-]
ELEMENTO t5 solido c=[$5|$5,$5+])G"},
    {"lienzo", R"G(GRAVEDAD cero
LUZ 100
!paleta [papel|noche|dia|ocaso|papel]
CIELO $7 $8 $9
&pinceles)G"},
    {"tinta", "ELEMENTO tinta solido c=$0,$0+"},

    // --- cielos y climas
    {"cielo", R"G(CIELO $7 $8 $9 estrellas=[0|0|30~90]
~
CIELO $7 $8 $9
~
CIELO $7 $8 $9 estrellas=[40~110]
%50 EMISOR estrella [10~90] [3~15] ritmo=0.1 dura=30)G"},
    {"clima", R"G(VIENTO [-60~60] [-10~10]
~
FUERZA "-y*[1~4]" "x*[1~4]"
~
CADA [9~20] HAZ VIENTO rnd(-90,90) rnd(-10,10)
~
EMISOR nieve 50 0 ritmo=[40~120] ancho=110 vy=20
~
EMISOR agua [20~80] 0 ritmo=[60~160] ancho=[10~60] vy=50 dura=[6~20]
~
CADA [12~30] HAZ DESTELLO #cfe0ff ; PINTA chispa linea rnd(10,90) 0 rnd(10,90) rnd(40,80) ; TIEMBLA 2 0.3
~
CADA [20~40] HAZ GRAVEDAD arriba ; TRAS 2 HAZ GRAVEDAD abajo
~
LUZ [20~60])G"},

    // --- terrenos: qué se pisa
    {"terreno", R"G(PINTA tierra terreno [78~90] [4~22]
PINTA hierba terreno [77~89] [5~22] sobre=vacio densidad=[15~40]
%60 PINTA hierba brotes [2~5] densidad=[20~60] sobre=tierra
~
TEMPERATURA 32
PINTA arena terreno [78~88] [8~30]
~
TEMPERATURA -5
PINTA roca terreno [84~92] [5~18]
PINTA nieve terreno [80~88] [5~16] sobre=vacio
~
PINTA roca terreno [80~88] [10~35]
%60 PINTA musgo brotes 1 densidad=60 sobre=roca
~
PINTA grava terreno [84~92] [4~14]
~
$E=&nom
$F=&nom
ELEMENTO $E solido c=$4-,$4,$3-
ELEMENTO $F solido blando c=$2,$2+,$1
PINTA $E terreno [76~88] [6~30]
PINTA $F brotes [2~9] densidad=[15~70] sobre=$E
~
$E=&nom
$F=&nom
ELEMENTO $E polvo d=80 resbala=[10~90] c=$3,$3-,$4
ELEMENTO $F solido c=$1,$2 brilla=[0~5]
PINTA $E terreno [76~88] [6~26]
PINTA $F brotes [3~14] densidad=[4~20] sobre=$E)G"},
    {"vegetal", R"G(*[2~6] PINTA madera arbol [6~94] [16~42] tipo=[roble|pino|palmera|roble]
~
ELEMENTO hojas solido blando c=$1,$2,$3
*[2~6] PINTA madera arbol [6~94] [18~45] tipo=[roble|roble|pino]
~
$H=&nom
ELEMENTO $H solido blando c=$1,$5,$1+
PINTA $H brotes [6~24] densidad=[5~30]
REACCION $H+vacio=$H+$H [2~12] max=1 dir=[arriba|vertical|arriba]
TRAS [4~14] HAZ REACCION $H+vacio=$H+$H 0
~
ELEMENTO tallo solido c=$3-,$3
ELEMENTO sombrero solido c=$1,$1+,$6 luz=[0~3]
*[3~7] &hongo
~
PINTA flor brotes [2~6] densidad=[10~40])G"},
    {"hongo", R"G($G=[6~94]
$H=[62~74]
PINTA tallo linea $G $H $G 90 [2~4] sobre=vacio
PINTA sombrero elipse $G $H [5~13] [3~8] sobre=vacio)G"},

    // --- seres
    {"especie", R"G(CRIATURA $D [6~30] [libre|vuela|vuela|anda] forma=&cuerpo c=$[1~5],$[1~5] vel=[5~26] inercia=[40~92] caos=[2~30] ve=[8~24] junta=[0~60] grupo=[-20~40] tam=[0.6~1.6]
CRIATURA $D [40~160] libre punto c=$[1~5],$6 vel=[8~26] inercia=[60~92] caos=[2~20] ve=[8~20] junta=[0~90] grupo=[-10~40] luz=[0~4]
CRIATURA $D [3~9] [vuela|anda|libre] forma=&cuerpo c=$[1~5],$[1~5] vel=[4~14] inercia=[60~92] caos=[2~14] tam=[1.6~3.2] luz=[0~4])G"},
    {"fauna", R"G($D=&nom
>especie
%50 $D=&nom
%50 >especie
~
CRIATURA [pajaro|mariposa|abeja|murcielago] [5~16] c=$[1~5],$[1~5]
%50 CRIATURA [oveja|gato|persona|hormiga|cangrejo|arana] [2~7] c=$[1~5],$6
~
CRIATURA luciernaga [12~40]
~
$D=&nom
$E=&nom
CRIATURA $D [16~36] libre forma=&cuerpo c=$1,$2 vel=[10~16] inercia=80 caos=12 ve=14 junta=40 grupo=12 cria=[3~6] vida=60
CRIATURA $E [2~4] libre forma=&cuerpo c=$3,$6 vel=[14~20] inercia=88 caos=6 ve=26 caza=$D cria=5 hambre=[14~26] tam=1.5)G"},

    // --- piezas sueltas de cuadros y escenas
    {"barra", R"G(min([0.1~0.6]-abs((x-[-0.8~0.8])*0.95+(y-[-0.6~0.6])*0.3),[0.02~0.14]-abs((x-[-0.8~0.8])*-0.3+(y-[-0.6~0.6])*0.95))
min([0.1~0.6]-abs((x-[-0.6~0.6])*0.8+(y-[-0.5~0.5])*0.6),[0.02~0.14]-abs((x-[-0.6~0.6])*-0.6+(y-[-0.5~0.5])*0.8))
min([0.1~0.6]-abs((x-[-0.6~0.6])*0.8-(y-[-0.5~0.5])*0.6),[0.02~0.14]-abs((x-[-0.6~0.6])*0.6+(y-[-0.5~0.5])*0.8))
min([0.1~0.4]-abs(x-[-0.9~0.9]),[0.03~0.3]-abs(y-[-0.7~0.7])))G"},
    {"diana", R"G($G=[8~92]
$H=[8~92]
PINTA &una circulo $G $H [12~22]
PINTA &una circulo $G $H [8~11]
PINTA [tinta|&una] circulo $G $H [4~7]
%60 PINTA &una circulo $G $H [1~3])G"},
    {"islote", R"G($F=[12~88]
$G=[24~82]
$H=[9~20]
PINTA $B formula "min(1-hypot((x-($F-50)/37)/($H/37),(y-($G-50)/50)/[0.24~0.42]),y-($G-50)/50+0.05*ruido(x*8,3))"
PINTA cesped elipse $F $G $H 2 sobre=$B)G"},
    {"piramide", R"G($G=[10~90]
$H=[14~30]
$F=[40~64]
PINTA caliza poligono $G-$H 90 $G $F $G+$H 90
PINTA sombra poligono $G $F $G+$H 90 $G+[2~8] 90 sobre=caliza)G"},
    {"granos", R"G(ELEMENTO g1 polvo d=70 resbala=[20~90] c=$1,$1+
ELEMENTO g2 polvo d=[50~88] resbala=[20~90] c=$2,$2-
ELEMENTO g3 polvo d=[50~88] resbala=[20~90] c=$3,$3+)G"},
    {"pieza", "circulo [10~90] [20~80] [3~7]\nrect [10~40] [30~70] [45~60] [71~74]\nanillo [20~80] [30~80] [6~12] 2\npoligono [10~40] [40~60] [45~60] [30~80] [61~90] [40~80]"},
    {"union", R"G($C=(mod($A+rnd(8,26),84)+8)
$D=[10~90]
PINTA hilo linea $A $B $C $D 0.5
PINTA astro circulo $A $B 1.6
$A=(mod($C+rnd(8,26),84)+8)
PINTA hilo linea $C $D $A $B 0.5
PINTA astro circulo $C $D 1.4)G"},
    {"serie", R"G(DIBUJA 16 25 17 m=t6 t=t5 "&motivo"
DIBUJA 50 25 17 m=t6 t=t1 "&motivo"
DIBUJA 84 25 17 m=t4 t=t2 "&motivo"
DIBUJA 16 75 17 m=t2 t=t6 "&motivo"
DIBUJA 50 75 17 m=t6 t=t3 "&motivo"
DIBUJA 84 75 17 m=t5 t=t6 "&motivo"
~
REPITE 3 HAZ DIBUJA 16+i*34 25 18 m=t6 t=t5 "m...m....|mm.mm....|mmmmm...m|mtmtm...m|mmmmm..mm|.mmmmmmm.|..mmmmmm.|..m.m.mm.|..m.m.mm."
REPITE 3 HAZ DIBUJA 16+i*34 75 18 m=t6 t=t3 "m...m....|mm.mm....|mmmmm...m|mtmtm...m|mmmmm..mm|.mmmmmmm.|..mmmmmm.|..m.m.mm.|..m.m.mm."
~
REPITE 3 HAZ DIBUJA 16+i*34 25 13 m=t6 t=t5 ".mmmmm.|mmmmmmm|mtttttm|mttmttm|mtmmmtm|mttmttm|mtttttm|mmmmmmm|.mmmmm."
REPITE 3 HAZ DIBUJA 16+i*34 75 13 m=t6 t=t2 ".mmmmm.|mmmmmmm|mtttttm|mttmttm|mtmmmtm|mttmttm|mtttttm|mmmmmmm|.mmmmm.")G"},
    {"motivo", ".tt.tt.|ttttttt|ttmmmtt|.tmmmt.|ttmmmtt|ttttttt|.tt.tt.|...m...|..mm..."},
    {"alga", R"G($A=[-1.2~1.2]
$B=[-0.8~0.8]
PINTA [&una|t6|t6] formula "[0.12~0.24]*(0.35+0.65*abs(sin(atan2(y-$B,x-$A)*[2|2.5|3|3.5|4]+[0~3])))-hypot(x-$A,y-$B)")G"},
    {"nenufar", R"G($A=[4~96]
$B=[20~96]
PINTA hoja elipse $A $B [4~10] [2~4]
%50 PINTA petalo elipse $A $B-1 [1.5~3.0] [1.5~2.5])G"},
    {"arbolito", R"G($A=[6~94]
$B=[44~70]
PINTA tinta linea $A $B $A+[-3~3] 90 [1~2]
PINTA &una elipse $A $B [6~13] [6~15])G"},
    {"bambu", R"G($A=[6~94]
PINTA tinta linea $A 102 $A+[-6~6] -2 [1.2~2.4]
PINTA vacio formula "0.012-abs(fract(y*[2~4])-0.5)" $A-10 0 $A+10 100 sobre=tinta
*[5~9] >hojabambu
~
PINTA tinta formula "min(0.05*(1-abs(y)),1)-abs(x-[-0.9~0.9]-0.15*sin(y*3))"
TRAZA tinta raices [20~80] [30~60] 40 n=600 grosor=0.6)G"},
    {"hojabambu", "PINTA tinta poligono $A [8~30] $A+[7~16] [26~40] $A+[2~4] [24~38]\nPINTA tinta poligono $A [20~60] $A-[7~16] [50~68] $A-[2~4] [40~66]\nPINTA tinta poligono $A [50~80] $A+[7~14] [76~92] $A+[2~4] [70~88]"},
    {"poco", R"G(PINTA t1 circulo [15~85] [15~85] [3~34]
~
PINTA t1 rect 0 [40~70] 100 [71~74]
~
PINTA t1 rect [10~60] [10~60] [64~90] [64~90]
PINTA vacio circulo [30~70] [30~70] [6~16] sobre=t1
~
PINTA t1 formula "&barra"
PINTA t2 circulo [10~90] [10~90] 2
~
PINTA t1 poligono [0~50] [0~100] [50~100] [0~100] [0~100] [50~100]
~
TRAZA t1 lisaju 50 50 [20~46] grosor=0.6 n=900
~
PINTA t1 circulo [30~70] [30~70] [20~36]
PINTA t2 circulo [30~70] [30~70] [20~36] sobre=t1
~
TRAZA t1 rayas n=[4~12] grosor=[1.0~3.0])G"},
    {"decorado", R"G($A=[2|3|4]
PINTA dorado formula "sin(hypot(fract(x*$A)-0.5,fract(y*$A)-1)*[34~50])-[0.3~0.6]"
PINTA crema formula "0.03-abs(hypot(fract(x*$A)-0.5,fract(y*$A)-1)-0.5)"
~
PINTA dorado formula "sin(atan2(y-0.9,x)*[24|32|40])-[0.2~0.5]"
PINTA noche circulo 50 95 [18~30]
PINTA dorado formula "sin(hypot(x,y-0.9)*[24~40])-0.5" [30~36] 60 [64~70] 100
PINTA crema circulo 50 95 6
REPITE 5 HAZ PINTA crema rect 0 i*2.4+1 100 i*2.4+2
~
ESPEJO x
PINTA dorado formula "0.05-abs(fract(abs(x)*[3~5]+abs(y)*[2~4])-0.5)"
PINTA noche formula "[0.5~0.7]-max(abs(x),abs(y)*0.8)"
PINTA dorado formula "0.02-abs(max(abs(x),abs(y)*0.8)-[0.44~0.60])"
TRAZA dorado,crema estrella 50 50 26 grosor=0.7 por=radio)G"},
    {"optica", R"G(sin(y*[24~44]+[4~10]*sin(x*[2~5]))-0.05
sin(x*[24~40]*(1+[0.4~0.9]*exp(-r*r*[3~8])))
(mod(floor(x*[5~8]*(1-0.35*exp(-r*r*3)))+floor(y*[5~8]*(1-0.35*exp(-r*r*3))),2)-0.5)
sin(r*[30~60]+a*[1~5])
sin(a*[16~40]+[3~9]*sin(r*[6~14]))
sin(x*[20~40])*sin(y*[20~40]+[2~5]*sin(x*3))
sin(sqrt(abs(x))*[30~50]+abs(y)*[4~20])
sin(max(abs(x),abs(y))*[30~50]+a*[0|4|8]))G"},
    {"baldosa", R"G([0.10~0.16]-abs(hypot(fract(x*2)-0.5,fract(y*2)-0.5)-[0.3~0.5])
0.4-abs(fract(x*2)-0.5)-abs(fract(y*2)-0.5)
[0.30~0.45]*(0.6+0.4*cos(4*atan2(fract(y*2)-0.5,fract(x*2)-0.5)))-hypot(fract(x*2)-0.5,fract(y*2)-0.5))G"},
    {"bestia", R"G("..........m.m|..mmmm...mmmm|mmmmmmmmmmmm.|mmmmmmmmmm...|.mmmmmmmmm...|.m.m...m.m...|.m.m...m.m...|.m.m...m.m..."
"m.m.........|.m.m........|..mm........|.mmm........|mmmmmmmmmmm.|...mmmmmmmmm|...mmmmmmm.m|...m.m..m.m.|...m.m..m.m."
"......mm....|.....mmmm...|m....mm.....|mm.mmmmmmmmm|.mmmmmm.....|mm.mmmmm....|m...mm.mm...|....m...m...|...mm...mm.."
"...m.....|..mmm..m.|..mm..mm.|mmmmmmm..|..mmmm...|..mmm....|.mm.mm...|.m...mm..|mm....mm."
".mmm........|mmmmm.......|m.mmmmmmmmm.|..mmmmmmmmmm|..mmmmmmmm.m|..mm....mm..|..mm....mm.."
"m..m.....|mmmm....m|m.mm...mm|mmmmmmmm.|.mmmmmmm.|..mmmmmm.|..m.m.mm.|..m.m.mm.")G"},
    {"estado", "solido\n2:polvo d=[20~90] resbala=[10~90]\n2:liquido d=[20~90] fluye=[1~8] espesa=[0~80]\ngas d=[4~10] vida=[8~30]"},
    {"reglavida", "3:B3/S23\n2:B36/S23\n2:B3678/S34678\nB2/S\n2:B3/S12345\nB1357/S1357\n2:B35678/S5678\nB368/S245\nB3/S012345678\nB4678/S35678\nB34/S34\nB25/S4\nB2/S0\nB3/S1234\nB3[4|5|6|7|8]/S[1|2]3[4|5|]\nB[2|3][4|5|6]/S[0|1|2][3|4][5|6|7]\nB3[5|6|7][7|8]/S[2|4|5]6[7|8]"},

    // --- lo que se dice
    {"saludo", "Hola\nBuenas\nEy\nAh, hola"},
    {"cosa", "un sitio\nalgo\nun mundo\nuna idea\notra cosa"},
    {"titulo", R"G(2:Sin título
Estudio en [rojo|azul|silencio|tres tiempos|voz baja]
[Mar|Monte|Casa|Noche|Nadie|Tarde|Río|Sal|Polvo] [de|sin|contra] [nadie|agua|memoria|luz|nombre|martes|ruido]
[Lo que|Donde|Cuando] [queda|cae|respira|no vuelve|empieza]
[Tres|Siete|Mil|Dos] [maneras de caer|lunas|silencios|intentos|pájaros]
Composición [2~99]
Retrato de [nadie|ti|un lunes|mi hermana|la lluvia]
[Antes|Después] de [la lluvia|ti|todo|el ruido])G"},
};

// ================================================================ gestos: tocar lo que ya hay
static const Gesto GESTOS[] = {
    {"lluvia", 2, "vacio>25", R"G(EMISOR agua [20~80] 0 ritmo=[120~300] ancho=[40~110] vy=60 dura=[4~9]
~
$A=&nom
ELEMENTO $A liquido d=48 c=$[1~5],$6 fluye=6 luz=[0|0|3] vida=[14~30]
EMISOR $A [20~80] 0 ritmo=[100~220] ancho=[20~110] vy=60 dura=[4~8]
%60 REACCION $A+$P=$A+[vacio|$A|$Q] [0.3~3])G"},
    {"siembra", 1, "vacio>30", R"G(&vegetal)G"},
    {"rebano", 1, "vivos<30", R"G(&fauna
~
NACE [oveja|gato|persona|pajaro|mariposa] [3~8])G"},
    {"ventisca", 1, "vacio>25", R"G($A=&nom
ELEMENTO $A polvo d=16 cae=1 espesa=50 resbala=40 c=$6,$[1~5]+ vida=[8~16]
VIENTO [70|-70|90|-90] [-10~4]
EMISOR $A 50 [0~20] ritmo=[120~260] ancho=120 dura=[5~9]
TRAS [6~10] HAZ VIENTO no)G"},
    {"espejismo", 1, "vacio>40", R"G($A=&nom
ELEMENTO $A gas d=10 c=$6,$5+,$5 vida=[3~6] luz=2
PINTA $A formula "&silueta" sobre=vacio densidad=[30~60])G"},
    {"hiela", 1, "agua>2", R"G(TEMPERATURA -[14~30]
EMISOR nieve 50 0 ritmo=140 ancho=110 vy=30 dura=6
TRAS [14~26] HAZ TEMPERATURA 18)G"},
    {"deshielo", 0, "hielo+nieve>2", "TEMPERATURA [14~34]\nTRAS [8~16] HAZ TEMPERATURA -3"},
    {"calienta", 1, "agua+hielo+nieve+miel>2", R"G(TEMPERATURA [108~140]
TIEMBLA 2 1
TRAS [6~10] HAZ TEMPERATURA 20)G"},
    {"temblor", 1, "", "TIEMBLA [4~8] [1~3]\n*[1~4] EXPLOTA &aqui"},
    {"luciernagas", 1, "vacio>30", "NACE luciernaga [8~24] [10~90] [20~80] [8~30]"},
    {"burbujea", 1, "agua>4", "*[2~4] EMISOR burbuja [5~95] 92 ritmo=[40~120] ancho=[4~20] dura=[3~7]"},
    {"oleaje", 1, "agua>4", R"G(CADA 1.4 HAZ VIENTO [60~95]*signo(sin(t*2.2)) -20
TRAS [8~14] HAZ QUITA reglas ; VIENTO no)G"},
    {"meteoros", 1, "vacio>20", R"G($A=&nom
ELEMENTO $A polvo d=90 c=#fff6c0,$1+,$1 luz=7 vida=4
REACCION $A+$P=$A+vacio [6~20]
*[2~5] EMISOR $A [5~95] 0 ritmo=[200~400] vx=[-40~40] vy=[40~90] dura=0.3
TRAS 1.2 HAZ TIEMBLA 5 0.7 ; EXPLOTA rnd(15,85) rnd(50,85) [5~10])G"},
    {"flota", 1, "vacio>25", R"G(GRAVEDAD [cero|arriba|fuera|centro]
TRAS [3~8] HAZ GRAVEDAD abajo
~
GRAVEDAD abajo fuerza=[0.2~0.4]
TRAS [14~30] HAZ GRAVEDAD abajo)G"},
    {"goteras", 0, "", "*[2~5] EMISOR agua [5~95] [0~14] ritmo=[6~20] ancho=2 dura=[10~24]"},
    {"brota", 2, "vacio>25", R"G(REACCION $S+vacio=$S+$S [6~30] max=1
TRAS [3~9] HAZ REACCION $S+vacio=$S+$S 0
~
$A=&nom
ELEMENTO $A solido c=$[1~5],$6,$[1~5] luz=[0~5] brilla=[0~7]
PINTA $A brotes 1 densidad=[2~8]
REACCION $A+vacio=$A+$A [8~30] max=1
TRAS [3~9] HAZ REACCION $A+vacio=$A+$A 0)G"},
    {"hojarasca", 0, "", R"G(ELEMENTO hojarasca polvo d=14 cae=1 espesa=50 resbala=40 c=$1,$2,$3 vida=[10~24]
EMISOR hojarasca 50 [0~20] ritmo=[60~120] ancho=110 dura=[4~8]
VIENTO [30|-30] 0
TRAS 8 HAZ VIENTO no)G"},
    {"petalos", 1, "vacio>30", R"G(ELEMENTO petalos polvo d=12 cae=1 espesa=60 resbala=30 c=[#ffc8dc,#ffffff,#ff9ac0|$1+,$6,$2+] vida=[10~20]
EMISOR petalos 50 0 ritmo=[40~120] ancho=110 dura=[4~9])G"},
    {"mutante", 3, "vivos<60", R"G($D=&nom
CRIATURA $D [1~5] [libre|vuela|anda] forma=&cuerpo c=$[1~5],$6 vel=[6~18] inercia=[70~92] caos=[6~20] tam=[1.0~2.6] come=$P busca=$P vida=[20~50]
~
$D=&nom
$A=&nom
ELEMENTO $A solido c=$[1~5],$6 luz=[0~3] vida=[10~30]
CRIATURA $D [1~4] [libre|vuela] forma=&cuerpo c=$[1~5],$6 vel=[10~20] inercia=[80~94] caos=[4~14] tam=[1.0~2.0] deja=$A vida=[16~30]
~
$D=&nom
CRIATURA $D [10~40] libre forma=[punto|flecha|&cuerpo] c=$[1~5],$6 vel=[12~22] inercia=[80~92] caos=[4~14] ve=16 junta=[40~90] grupo=[4~20] vida=[20~50])G"},
    {"erupcion", 0, "", R"G(TIEMBLA 6 3
*[2~4] EMISOR lava $H [38~46] ritmo=[100~200] vy=[-90~-60] vx=[-30~30] abre=30 dura=[1~3]
EMISOR humo 50 30 ritmo=60 ancho=20 dura=6)G"},
    {"estacion", 1, "", R"G(!paleta [dia|ocaso|vivo]
%60 CIELO $7 $8 $9
ELEMENTO $S c=$1,$1+
ELEMENTO $S c=$2,$2-
!dice [Otoño.|Primavera.|Ya es otra cosa.|Cambio de estación.])G"},
    {"obreras", 0, "", R"G($D=&nom
CRIATURA $D [10~30] libre forma=hormiga c=$6,$1 vel=11 caos=14 come=$P vida=[14~30])G"},
    {"tiburon", 0, "", "NACE tiburon 1"},
    {"enjambre", 2, "vivos<80", R"G($D=&nom
CRIATURA $D [60~160] libre punto c=$[1~5]+,$6 vel=[16~28] inercia=[78~90] caos=[6~14] ve=12 junta=40 luz=[0~3] vida=[14~26]
TRAS [2~4] HAZ FIGURA $D "&silueta")G"},
    {"sacude", 1, "", "TIEMBLA 5 1\nGRAVEDAD arriba\nTRAS [1.0~2.4] HAZ GRAVEDAD abajo"},
    {"tormenta", 1, "vacio>30", R"G(EMISOR agua 50 0 ritmo=[200~340] ancho=110 vy=80 dura=[6~10]
REPITE 3 HAZ TRAS rnd(1,8) HAZ DESTELLO #dfeaff ; PINTA chispa linea rnd(10,90) 0 rnd(10,90) rnd(40,70) ; TIEMBLA 3 0.4)G"},
    {"fuegos", 2, "vacio>35", R"G($A=&nom
$B=&nom
ELEMENTO $A polvo d=20 cae=1 c=#ffffff,$1+,$1,$1- vida=1.6 luz=7
ELEMENTO $B polvo d=20 cae=1 c=#ffffff,$2+,$2,$2- vida=1.6 luz=7
REPITE [3~5] HAZ TRAS rnd(0.2,6) HAZ EXPLOTA rnd(12,88) rnd(10,40) rnd(6,13) [$A|$B|$A]
REPITE [2~4] HAZ TRAS rnd(0.5,7) HAZ EXPLOTA rnd(12,88) rnd(10,40) rnd(6,13) [$B|$A|$B])G"},
    {"apagon", 1, "", R"G(LUZ [3~9]
%50 NACE luciernaga [6~14]
TRAS [5~14] HAZ LUZ [50~100])G"},
    {"invasion", 1, "vacio>40", R"G(NACE nave [3~7] [0|100] [10~40] 10
ELEMENTO rayo polvo d=30 cae=3 c=#ffffff,$5+ vida=1 luz=7
*[2~5] EMISOR rayo [10~90] [5~20] ritmo=90 vy=80 dura=[0.3~1.2]
REACCION rayo+$P=rayo+vacio [10~40])G"},
    {"rastrillo", 0, "", "TRAZA $Q [lisaju|rosa|espiral] [30~70] [30~70] [20~44] grosor=0.7 sobre=$P"},
    {"globos", 1, "vacio>40", "NACE globo [4~10]"},
    {"esporas", 1, "vacio>40", R"G($A=&nom
ELEMENTO $A gas d=9 c=$5+,$5 vida=[5~9] luz=3
*[3~6] EMISOR $A [8~92] [50~80] ritmo=40 ancho=8 dura=2)G"},
    {"parte", 2, "vacio<85", R"G(TRAZA vacio [raices|raices|cuerdas|estrella] [20~80] [20~80] [40~70] n=[300~1400] grosor=[0.6~1.2]
%50 TIEMBLA 5 0.8)G"},
    {"destellos", 1, "", R"G(ELEMENTO $S brilla=10 luz=[3~6]
%50 DESTELLO $5+
CADA 0.8 HAZ EXCITA rnd(5,95) rnd(5,95) 6
TRAS [5~9] HAZ QUITA reglas)G"},
    {"idea", 0, "", "REPITE 8 HAZ EXCITA rnd(10,90) rnd(10,90) 6\nDESTELLO $1+"},
    {"poda", 1, "vacio<60", R"G(PINTA vacio formula "&campo" sobre=$P densidad=[50~100])G"},
    {"compuerta", 1, "vacio<70", R"G(PINTA vacio rect [0~40] 96 [60~100] 100
BORDE abierto
TRAS [4~9] HAZ BORDE cerrado)G"},
    {"granizo", 1, "vacio>30", R"G($A=&nom
ELEMENTO $A polvo d=80 cae=4 resbala=80 c=$6,$5+ vida=[10~20]
EMISOR $A 50 0 ritmo=[120~240] ancho=110 vy=90 dura=[3~6])G"},
    {"confeti", 1, "vacio>30", "*[2~4] EMISOR confeti [10~90] [10~60] ritmo=200 abre=70 vy=[-60~-30] dura=[0.8~1.6]"},
    {"parpadeo", 1, "", "LUZ 0\nPAUSA 0.25\nLUZ 100\nPAUSA [0.8~2.0]\nLUZ 0\nPAUSA 0.2\nLUZ [60~100]"},
    {"lloro", 0, "", "EMISOR agua 38 52 ritmo=60 dura=[4~8]\nEMISOR agua 62 52 ritmo=60 dura=[4~8]"},
    {"susto", 1, "vivos>10", R"G(DESTELLO #ffffff
FUERZA "x*6" "y*6"
TRAS 1.2 HAZ FUERZA no)G"},
    {"guerra", 2, "vacio<75", R"G(REACCION $P+$Q=$P+$P [2~14]
TRAS [6~14] HAZ REACCION $P+$Q=$Q+$Q [2~14]
~
$A=&nom
ELEMENTO $A solido c=$[1~5]+,$6 luz=[0~3]
PINTA $A circulo &aqui
REACCION $A+$P=$A+$A [1~8]
REACCION $Q+$A=$Q+$Q [1~8])G"},
    {"derrite", 2, "vacio<80", R"G(ELEMENTO $P liquido d=60 fluye=[1~5] espesa=[30~85]
GRAVEDAD abajo
%60 TRAS [3~7] HAZ ELEMENTO $S liquido d=70 fluye=2 espesa=[40~80])G"},
    {"desmorona", 2, "vacio<80", R"G(ELEMENTO $P polvo d=75 resbala=[10~90]
GRAVEDAD [abajo|abajo|abajo|izquierda|derecha]
%60 TRAS [2~6] HAZ ELEMENTO $S polvo d=60 resbala=[20~90])G"},
    {"sevuela", 2, "vacio<80", R"G(ELEMENTO $P polvo d=12 cae=1 espesa=[30~60] resbala=30
GRAVEDAD [arriba|izquierda|derecha|fuera]
%60 VIENTO [-60~60] [-40~-10]
TRAS [6~12] HAZ VIENTO no
~
ELEMENTO $P gas d=[4~9]
TRAS [5~10] HAZ ELEMENTO $P polvo d=30 cae=1 ; GRAVEDAD abajo)G"},
    {"automata", 3, "vacio<96", R"G(AUTOMATA $P &reglavida en=[$Q|vacio] [deja=$Q|deja=vacio|] lado=[1~3] cada=[3~8] dura=[8~26]
~
$A=&nom
ELEMENTO $A solido c=$[1~5]+,$6 luz=[0~4]
PINTA $A puntos [500~1600]
AUTOMATA $A &reglavida en=[$P|vacio] deja=[$P|vacio] lado=[1~2] cada=[3~8] dura=[10~30])G"},
    {"mudacolor", 3, "", R"G(!paleta
ELEMENTO $P c=$1,$1+
ELEMENTO $S c=$2,$2-
ELEMENTO $S c=$3,$3+
%50 ELEMENTO $Q c=$4,$4-)G"},
    {"remolino", 2, "", R"G(FUERZA "-y*[2~5]-x" "x*[2~5]-y"
%60 ELEMENTO $P polvo d=14 cae=1 espesa=40
GRAVEDAD cero
TRAS [6~12] HAZ FUERZA no)G"},
    {"late", 2, "vacio<85", R"G(ELEMENTO $S c=$6,$1+,$1,$1- pulso=[6~14] luz=2
CADA rnd(0.8,2.4) HAZ EXCITA rnd(10,90) rnd(10,90) [4~10] $S
TRAS [14~30] HAZ QUITA reglas)G"},
    {"crece", 2, "vacio<90", R"G(REACCION $S+$P=$S+$S [2~9] max=[1|2]
TRAS [5~14] HAZ REACCION $S+$P=$S+$S 0)G"},
    {"niebla", 1, "vacio>20", "PINTA niebla formula \"ruido(x*2,y*4)-0.5\" sobre=vacio densidad=[20~50]\nVIENTO [20|-20] 0\nTRAS 10 HAZ VIENTO no"},
    {"derrama", 2, "vacio>10", R"G($A=&nom
ELEMENTO $A liquido d=[30~90] fluye=[1~6] espesa=[10~80] c=$[1~5],$6 luz=[0~3]
GRAVEDAD abajo
EMISOR $A [10~90] 0 ritmo=[200~420] ancho=[2~20] dura=[3~7])G"},
    {"amanece", 1, "", "!paleta [dia|ocaso]\nCIELO $7 $8 $9\nLUZ 100"},
    {"anochece", 1, "", "!paleta [noche|abismo]\nCIELO $7 $8 $9 estrellas=[40~110]\nLUZ [20~45]"},
    {"sevan", 2, "vacio<97", R"G($D=&nom
CRIATURA $D [20~50] libre forma=[&cuerpo|punto|mariposa|pajaro] c=$[1~5],$6 vel=[10~20] inercia=80 caos=20 come=$S vida=[12~26])G"},
    {"hoguera", 1, "vacio>20", "EMISOR fuego [20~80] [86~94] ritmo=[120~240] ancho=[6~16] vy=-20 dura=[6~14]\nLUZ [20~40]\nTRAS [10~20] HAZ LUZ 80"},
    {"glitch", 1, "", R"G(REPITE [6~14] HAZ PINTA [$P|vacio|$Q] rect rnd(-20,80) rnd(0,96) rnd(20,120) rnd(2,100) densidad=[4~14]
CADA 0.4 HAZ PINTA [$Q|vacio] rect rnd(-20,80) i*0+rnd(0,96) rnd(20,120) rnd(0,100) densidad=[2~6]
TRAS [2~6] HAZ QUITA reglas)G"},
    {"polillas", 1, "vacio<90", R"G(CRIATURA polilla [12~40] libre forma=mariposa c=$6,$5- vel=11 inercia=72 caos=28 come=$P busca=$P vida=[14~30])G"},
    {"sopla", 1, "", R"G(ELEMENTO $P polvo d=14 cae=1 espesa=30 resbala=40
GRAVEDAD [cero|abajo|derecha]
VIENTO [80|-80|95|-95] [-30~20]
TRAS [4~9] HAZ VIENTO no)G"},
    {"eclipse", 1, "vacio>20", "LUZ 6\nCIELO #020208 #05050e #0a0a18 estrellas=120\nDESTELLO #000000\nTRAS [8~16] HAZ LUZ 90 ; CIELO $7 $8 $9"},
    {"anade", 3, "", R"G($A=&nom
ELEMENTO $A &estado c=$[1~5],$6 luz=[0|0|4]
PINTA $A circulo &aqui
REACCION $A+$P=[$A|$Q|vacio]+[$A|vacio|$Q] [0.5~12]
%60 REACCION $A+$Q=[$A|$P|vacio]+[$A|vacio|$P] [0.5~12])G"},
    {"serpiente", 2, "", R"G($D=&nom
$A=&nom
ELEMENTO $A solido blando c=$6,$[1~5],$[1~5],$7 vida=[4~12] luz=3
CRIATURA $D [1~4] libre bola c=$[1~5],$6 vel=[14~26] inercia=[90~95] caos=[10~20] deja=$A tam=[1.0~2.0] vida=[14~34])G"},
    {"garabato", 3, "", R"G($A=&nom
ELEMENTO $A solido c=$[1~5],$6 luz=[0~4]
TRAZA $A &[figura|figura] [20~80] [20~80] [12~40] sim=[1|1|1|3|5|6] grosor=[0.6~1.4]
~
$A=&nom
ELEMENTO $A solido c=$[1~5]+,$6 luz=[0~4]
TRAZA $A escritura [20~80] [20~80] [14~34] grosor=0.7)G"},
    {"espejo", 1, "", "ESPEJO [x|y|xy]\nTRAS [8~20] HAZ ESPEJO no"},
    {"telarana", 1, "vacio>30", R"G(ELEMENTO hilo solido c=$6,$5+ brilla=5
TRAZA hilo cuerdas [20~80] [20~70] [16~34] n=[14~30] grosor=0.4 variante=10 sobre=vacio
NACE arana [1~3])G"},
    {"arcoiris", 1, "vacio>45", R"G($A=&nom
ELEMENTO $A gas d=10 c=#ff5a4a,#ffd84a,#4ad86a,#5a7aff vida=[8~14]
PINTA $A formula "0.08-abs(hypot(x-[-0.4~0.4],y-0.9)-[1.0~1.3])" sobre=vacio densidad=60)G"},
    {"aurora", 1, "vacio>45", R"G($A=&nom
ELEMENTO $A gas d=10 c=$1+,$1,$2,$7 vida=[6~12] luz=4
LUZ 30
CADA 1.2 HAZ PINTA $A formula "min(0.05-abs(fract(x*1.5+0.3*sin(y*4+t)+t*0.05)-0.5),-y-0.1)" sobre=vacio densidad=50
TRAS [12~20] HAZ QUITA reglas ; LUZ 80)G"},
    {"portal", 2, "", R"G($G=[20~80]
$H=[20~70]
$A=&nom
ELEMENTO $A solido c=#ffffff,$1+,$1 luz=8 vida=[8~16]
PINTA $A anillo $G $H [6~11] 1.5
PINTA vacio circulo $G $H 6
GRAVEDAD centro x=$G y=$H
CADA 0.15 HAZ PINTA vacio circulo $G $H 6
TRAS [5~10] HAZ QUITA reglas ; GRAVEDAD abajo)G"},
    {"vigila", 1, "vacio>40", R"G($A=&nom
$B=&nom
ELEMENTO $A solido c=$6,$6 vida=[14~26]
ELEMENTO $B solido c=$0,$1- vida=[14~26]
*[1~4] DIBUJA [10~90] [10~70] [10~20] m=$A t=$B "...mmmmm...|.mmmtttmmm.|mmmtttttmmm|mmmtttttmmm|.mmmtttmmm.|...mmmmm...")G"},
    {"columnas", 1, "vacio>40", R"G($A=&nom
ELEMENTO $A solido c=$[1~5],$[1~5]-
REPITE [3~8] HAZ PINTA $A rect i*[11~22]+[0~8] rnd(20,70) i*[11~22]+[9~14] 100 sobre=vacio)G"},
    {"cristales", 1, "vacio>30", "PINTA cristal brotes [6~22] densidad=[4~16]"},
    {"ruleta", 1, "vacio<92", R"G(CADA 0.2 HAZ GRAVEDAD t*[60~160]
TRAS [6~12] HAZ QUITA reglas ; GRAVEDAD abajo)G"},
    {"escribe", 0, "", R"G($A=&nom
ELEMENTO $A solido c=$[1~5]+,$6 luz=[1~4]
TRAZA $A escritura [25~75] [25~70] [18~42] n=[90~340] grosor=[0.6~1.1])G"},
    {"firma", 0, "", R"G($A=&nom
ELEMENTO $A solido c=$[6|6|0|1]
PINTA $A texto "$N" [76~86] [90~94] [5~7])G"},
    {"tutrazo", 0, "", R"G($A=&nom
ELEMENTO $A solido c=$[1~5]+,$6 luz=[1~4]
TRAZA $A mano [30~70] [30~70] [20~44] sim=[1|1|3|4|6|8] grosor=[0.7~1.4])G"},
};
constexpr int N_GESTOS = sizeof GESTOS / sizeof GESTOS[0];

// ================================================================ finales: maneras de que deje de estar
static const Final FINALES[] = {
    {"diluvio", "", R"G(GRAVEDAD abajo
$A=&nom
ELEMENTO $A liquido d=80 c=$1,$1- fluye=8
REACCION $A+todo=$A+$A [8~16]
EMISOR $A 50 0 ritmo=2400 ancho=110 vy=90 dura=6)G"},
    {"incendio", "vacio<90", R"G($A=&nom
ELEMENTO $A gas d=3 c=#ffffff,$[1~5]+,$[1~5],$0 vida=0.8 luz=8
REACCION $A+todo=$A+$A [10~22]
*[2~5] PINTA $A circulo &aqui)G"},
    {"helada", "", R"G(TEMPERATURA -60
ELEMENTO escarcha solido c=#dff4ff,#ffffff,#a8dcf4 brilla=7
REACCION escarcha+todo=escarcha+escarcha [8~20]
*[2~5] PINTA escarcha circulo &aqui
TRAS [4~6] HAZ ELEMENTO escarcha polvo d=80 cae=5 resbala=90 ; BORDE abierto ; GRAVEDAD abajo ; TIEMBLA 7 1)G"},
    {"alreves", "", R"G(BORDE abierto
ELEMENTO $P polvo d=80
GRAVEDAD arriba
*6 ELEMENTO $S polvo d=[60~80] cae=[2~5]
TIEMBLA 4 4)G"},
    {"agujero", "", R"G($G=[25~75]
$H=[25~75]
$A=&nom
ELEMENTO $A solido c=#ffffff,$1+ luz=8
GRAVEDAD centro x=$G y=$H fuerza=3
ELEMENTO $P polvo d=80 cae=4
*7 ELEMENTO $S polvo d=[60~80] cae=[2~5]
CADA 0.1 HAZ PINTA vacio circulo $G $H 6
CADA 0.5 HAZ PINTA $A anillo $G $H 7 1)G"},
    {"acido", "", R"G($A=&nom
ELEMENTO $A liquido d=60 c=$1+,$2+ fluye=6 luz=4
REACCION $A+todo=$A+vacio [3~9]
GRAVEDAD abajo
EMISOR $A 50 0 ritmo=1200 ancho=110 vy=60 dura=5)G"},
    {"desierto", "", R"G($A=&nom
ELEMENTO $A polvo d=80 resbala=80 c=$1,$1+
REACCION $A+todo=$A+$A [10~24]
GRAVEDAD abajo
*[3~7] PINTA $A circulo &aqui
TRAS [3~5] HAZ BORDE abierto)G"},
    {"musgo", "", R"G($A=&nom
ELEMENTO $A solido c=$1-,$1,$2 vida=[3~5]
REACCION $A+todo=$A+$A [14~30]
REACCION $A+vacio=$A+$A [2~6] max=1
*[2~6] PINTA $A circulo &aqui)G"},
    {"polillas", "vivos<200", R"G(CRIATURA polilla [120~200] libre forma=mariposa c=$6,$5- vel=[16~24] inercia=70 caos=30 come=$P busca=$P vida=9
$D=&nom
CRIATURA $D 80 libre punto c=$1 vel=22 inercia=70 caos=30 come=$S busca=$S vida=9)G"},
    {"vendaval", "", R"G(BORDE abierto
GRAVEDAD [derecha|izquierda]
ELEMENTO $P polvo d=14 cae=6 resbala=90
*7 ELEMENTO $S polvo d=14 cae=[2~7] resbala=90
VIENTO [95|-95] -20)G"},
    {"derretido", "vacio<90", R"G(BORDE abierto
GRAVEDAD abajo
ELEMENTO $P liquido d=60 fluye=3 espesa=[40~70]
*6 ELEMENTO $S liquido d=[50~80] fluye=[2~6] espesa=[20~70])G"},
    {"goma", "", "TRAZA vacio [espiral|flujo|rayas|girasol] 50 50 85 n=[900~1500] grosor=[7~11] ritmo=[9~16]"},
    {"lunares", "", "TRAZA vacio burbujas n=260 grosor=1 variante=50 ritmo=3\nTRAZA vacio girasol 50 50 90 n=700 grosor=5 ritmo=8"},
    {"ceniza", "", R"G($A=&nom
ELEMENTO $A polvo d=16 cae=1 espesa=30 resbala=50 c=#5a5858,#8c8888,$1- vida=[3~5]
REACCION $A+todo=$A+$A [12~24]
*[3~6] PINTA $A circulo &aqui
GRAVEDAD abajo)G"},
    {"terremoto", "", R"G(TIEMBLA 9 7
BORDE abierto
GRAVEDAD abajo
REPITE 6 HAZ TRAS rnd(0.1,4) HAZ EXPLOTA rnd(5,95) rnd(20,95) rnd(10,20)
*6 TRAS [1~5] HAZ ELEMENTO $S polvo d=80)G"},
    {"sol", "", R"G($A=&nom
ELEMENTO $A solido c=#ffffff,$5+,$1+ luz=10 vida=2
$G=[20~80]
$H=[10~50]
CADA 0.2 HAZ PINTA $A circulo $G $H 4+(t-$T)^2*4
LUZ 100
TRAS 6 HAZ DESTELLO #ffffff)G"},
    {"apaga", "", R"G(LUZ 0
CIELO #000000 #000000 #000000
*6 ELEMENTO $S polvo
BORDE abierto
GRAVEDAD abajo)G"},
    {"estalla", "", R"G($A=&nom
ELEMENTO $A solido c=$5+,#ffffff brilla=9 luz=3
REACCION $A+todo=$A+$A 30
PINTA $A circulo 50 50 4
TRAS [3~5] HAZ DESTELLO #ffffff ; TIEMBLA 9 1 ; ELEMENTO $A polvo d=30 cae=2 vida=2 ; REPITE 7 HAZ EXPLOTA rnd(5,95) rnd(5,95) 22 $A)G"},
    {"tinta", "", R"G($A=&nom
ELEMENTO $A liquido d=70 c=$0,$0- fluye=7
REACCION $A+todo=$A+$A [6~14]
GRAVEDAD abajo
*[2~4] EMISOR $A [5~95] [0~20] ritmo=700 ancho=[2~10] dura=5
TRAS 6 HAZ BORDE abierto)G"},
    {"devora", "", R"G($A=&nom
ELEMENTO $A solido c=$1+,$2,$0 vida=[1~3] luz=3
PINTA $A puntos 120
REACCION $A+todo=$A+$A [20~40])G"},
    {"bombardeo", "", R"G(BORDE abierto
$A=&nom
ELEMENTO $A polvo d=90 c=#fff6c0,$1+,$1 luz=7 vida=2
CADA 0.25 HAZ EXPLOTA rnd(0,100) rnd(10,100) rnd(9,17) $A
TIEMBLA 5 6)G"},
    {"fiesta", "", R"G(REACCION confeti+todo=confeti+confeti [14~26]
*[3~6] PINTA confeti circulo &aqui
BORDE abierto
GRAVEDAD [arriba|abajo|fuera])G"},
    {"desenchufa", "", R"G(REPITE 12 HAZ PINTA vacio rect rnd(-20,70) i*8 rnd(30,110) i*8+rnd(1,5)
PAUSA 0.5
LUZ 20
REPITE 12 HAZ PINTA vacio rect rnd(-20,70) i*8+4 rnd(30,110) i*8+rnd(5,9)
PAUSA 0.4
DESTELLO #ffffff
REPITE 12 HAZ PINTA vacio rect rnd(-20,50) i*8 rnd(50,110) i*8+7
PAUSA 0.3
PINTA vacio rect 0 0 100 48
PINTA vacio rect 0 52 100 100
PAUSA 0.3
PINTA vacio rect 0 0 46 100
PINTA vacio rect 54 0 100 100)G"},
    {"persiana", "", R"G(CADA 0.2 HAZ PINTA vacio formula "(t-$T)*0.2-fract([x|y|x+y]*[2~6])")G"},
    {"nevada", "", R"G(TEMPERATURA -20
ELEMENTO blanca polvo d=30 cae=2 resbala=30 c=#e8f0fa,#ffffff
REACCION blanca+todo=blanca+blanca [3~8]
EMISOR blanca 50 0 ritmo=1600 ancho=110 vy=40 dura=6
GRAVEDAD abajo
TRAS 6 HAZ BORDE abierto)G"},
    {"olvido", "", "CADA 0.12 HAZ PINTA vacio puntos 1800"},
    {"cremallera", "", R"G($G=[4~14]
CADA 0.2 HAZ PINTA vacio formula "(t-$T)*0.25-abs(x+0.1*sin(y*$G))")G"},
    {"tragaluz", "", R"G($G=[-0.6~0.6]
CADA 0.2 HAZ PINTA vacio formula "hypot(x-$G,y)-2.1+(t-$T)*0.35")G"},
};
constexpr int N_FINALES = sizeof FINALES / sizeof FINALES[0];

}  // namespace demiurgo
