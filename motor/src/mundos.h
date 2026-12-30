// Demiurgo · mundos.h — de qué clase puede salir un mundo. Las normas se explican en gramatica.cpp.
#pragma once
#include "repertorio.h"

namespace demiurgo {

static const Mundo MUNDOS[] = {
    // ================================================================ CASA: con suelo, para vivir y levantar cosas
    {"prado", CASA, "siembra,rebano", R"G(CIELO #4a90dc #9cc8ee #eaf2ea
PINTA tierra terreno [78~88] [4~20]
PINTA hierba terreno [77~87] [5~20] sobre=vacio densidad=[18~40]
%60 PINTA flor brotes [2~4] densidad=[8~25] sobre=tierra
%50 PINTA madera arbol [8~92] [18~34]
!suelo tierra
!dia)G"},
    {"dunas", CASA, "ventisca,espejismo", R"G(CIELO #e08a58 #f4ba78 #ffe6b0
TEMPERATURA 33
PINTA arena terreno [78~86] [10~30]
%60 PINTA roca manchas [2~5] [3~7] 0 84 100 100
%50 REPITE [2~6] HAZ PINTA planta linea 8+i*17 70 8+i*17 90 1 sobre=vacio
!suelo arena roca
!dia)G"},
    {"nevado", CASA, "ventisca,hiela", R"G(CIELO #6f90c0 #b4cce6 #ecf4fc
TEMPERATURA -5
PINTA roca terreno [86~92] [5~16]
PINTA nieve terreno [82~88] [5~16] sobre=vacio
*[0~4] PINTA madera arbol [6~94] [18~36] tipo=pino
!suelo nieve roca
!dia)G"},
    {"mesetas", CASA, "lluvia,temblor", R"G(CIELO #5a4694 #c06a9a #ffb890
PINTA roca terreno [80~88] [10~34]
PINTA roca rect [0~60] [66~76] [70~100] 100 sobre=vacio
%60 PINTA musgo brotes 1 densidad=[30~80] sobre=roca
!suelo roca
!dia)G"},
    {"pantano", CASA, "luciernagas,burbujea", R"G(CIELO #1c6a70 #5aa898 #d2e6c0
TEMPERATURA 22
PINTA tierra terreno [82~88] [10~22]
PINTA agua rect 0 [84~88] 100 100 sobre=vacio
PINTA niebla manchas [4~9] 7 0 50 100 80
PINTA alga brotes [4~10] densidad=20
%60 *[1~3] PINTA madera arbol [8~92] [22~40]
!suelo tierra
!mar
!dia)G"},
    {"isla", CASA, "oleaje,lluvia", R"G(CIELO #1e66c4 #70c4ec #eef8ee
TEMPERATURA 25
PINTA roca terreno 96 4
PINTA arena formula "y-[0.50~0.62]-[0.5~1.1]*(x-[-0.4~0.4])^2+0.08*ruido(x*4,3)"
PINTA agua rect 0 [82~86] 100 100 sobre=vacio
*[1~4] PINTA madera arbol [30~70] [16~30] tipo=palmera
%60 CRIATURA pez [4~10]
!suelo arena
!mar
!dia)G"},
    {"luna", CASA, "meteoros,flota", R"G(CIELO #020308 #05070f #0a0d1a estrellas=[70~120]
GRAVEDAD abajo fuerza=[0.3~0.6]
LUZ [70~95]
ELEMENTO regolito solido c=#7d7f88,#9a9ca6,#686a74
PINTA regolito terreno [78~86] [6~18]
*[3~7] PINTA vacio elipse [5~95] [74~82] [4~12] [2~5] sobre=regolito
ELEMENTO tierrita solido c=#2a6fd0,#59b06a,#e8f0f8
PINTA tierrita circulo [12~88] [14~30] [4~10]
!suelo regolito)G"},
    {"gruta", CASA, "goteras,brota", R"G(CIELO $9 $8 $7
LUZ [12~30]
PINTA roca terreno [82~88] [6~18]
PINTA roca techo [8~18] [8~22]
$A=&nom
ELEMENTO $A solido c=$1,$1+,$6 luz=[3~6] brilla=4
PINTA $A brotes [4~14] densidad=[3~10] sobre=roca
%60 CRIATURA murcielago [4~12]
%50 CRIATURA luciernaga [8~20]
!suelo roca)G"},
    {"otono", CASA, "hojarasca,ventisca", R"G(CIELO #7d8fae #c8b8a8 #f2dcb8
ELEMENTO hojas solido blando c=#d8622a,#f0a030,#a83a24
PINTA tierra terreno [80~88] [5~16]
*[3~7] PINTA madera arbol [5~95] [22~42]
ELEMENTO hojarasca polvo d=14 cae=1 espesa=50 resbala=40 c=#e07a30,#f2b13c,#b04628 vida=[30~60]
CADA [3~8] HAZ EMISOR hojarasca rnd(5,95) rnd(30,55) ritmo=20 ancho=16 dura=1.5
!suelo tierra
!dia)G"},
    {"otromundo", CASA, "siembra,mutante,brota", R"G(!paleta [dia|ocaso|noche]
$A=&nom
$B=&nom
&cielo
&terreno
%70 &vegetal
%50 &fauna
!suelo $A tierra arena roca nieve grava
%60 !dia)G"},
    {"otromundo", CASA, "mutante,brota,lluvia", R"G(!paleta [dia|ocaso]
CIELO $7 $8 $9
$A=&nom
$B=&nom
$C=&nom
ELEMENTO $A solido c=$3-,$3,$4-
ELEMENTO $B solido blando c=$1,$1+
ELEMENTO $C liquido c=$5,$5+ luz=[0|0|2]
PINTA $A formula "y-[0.45~0.65]+[0.05~0.35]*sin(x*[2~7]+[0~6])*ruido(x*3,[1~9])"
PINTA $C rect 0 [84~92] 100 100 sobre=vacio
PINTA $B brotes [2~12] densidad=[15~60] sobre=$A
%60 &vegetal
%60 &fauna
!suelo $A
!dia)G"},
    {"volcan", CASA, "erupcion,temblor,meteoros", R"G(CIELO #3a2030 #a04a3a #f0a060
PINTA roca terreno [84~90] [6~16]
$H=[18~82]
PINTA roca formula "min(y+[0.05~0.35]-abs(x-($H-50)/37)*[1.0~1.8],1)"
PINTA lava formula "0.05+0.05*sin(y*[5~9])-abs(x-($H-50)/37-0.04*sin(y*7))" 0 [50~60] 100 92 sobre=roca
PINTA lava elipse $H 88 [10~18] [6~10] sobre=roca
CADA [9~20] HAZ EMISOR lava $H 40 ritmo=60 vy=-60 abre=40 dura=1.2
!suelo roca piedra)G"},

    // ================================================================ ESCENAS: mundos pequeños y cerrados
    {"planeta", ESCENA, "meteoros,lluvia,rebano,estacion", R"G(CIELO $7 $8 $9 estrellas=[50~120]
GRAVEDAD centro
LUZ [70~100]
$A=0.[34~52]
$B=&nom
ELEMENTO $B solido c=$3-,$4-,$3
ELEMENTO nucleo solido c=#ff9a3a,#d8501a luz=4
ELEMENTO brote solido blando c=$1,$2
$C=[1~9]
PINTA tierra formula "$A+[0.05~0.16]*ruido(a*[2~4]+5,$C)-r"
PINTA roca formula "$A-0.1-r" sobre=tierra
PINTA nucleo circulo 50 50 [4~8] sobre=roca
%70 PINTA agua formula "$A+[0.05~0.10]-r"
PINTA brote formula "$A+[0.15~0.20]+[0.02~0.10]*ruido(a*[14~30],4)-r-0.12" sobre=vacio densidad=[20~60]
%60 PINTA nube anillo 50 50 [38~46] 3 densidad=[10~30]
ELEMENTO luna solido c=$6,$5+
%70 PINTA luna circulo [8~22] [12~30] [2~6]
CRIATURA persona [2~6]
%50 CRIATURA pajaro [4~9])G"},
    {"hormiguero", ESCENA, "lluvia,obreras", R"G(CIELO #8ec5e8 #bfe0f0 #f0e6c8
ELEMENTO suelo solido c=[#7a5232,#8a6040,#6a4528|$3-,$3,$4-]
ELEMENTO tunel solido blando c=#1a0f08,#24150b,#3a2413,#5a3a22 vida=[7~14]>suelo
PINTA suelo terreno [18~34] 7
PINTA tunel elipse [30~70] [50~75] [6~14] [4~8] sobre=suelo
%50 PINTA tunel elipse [15~85] [45~85] [4~9] [3~6] sobre=suelo
PINTA hierba brotes 4 densidad=50 sobre=suelo
CRIATURA obrera [40~80] nada forma=hormiga c=#ffcf80,#ffe8b0 en=tunel come=suelo busca=tunel vel=13 caos=12)G"},
    {"arrecife", ESCENA, "burbujea,tiburon,enjambre", R"G(CIELO #06305a #0a4a7a #0f6a94
TEMPERATURA 22
LUZ [55~90]
PINTA arena terreno [84~92] [6~16]
%60 PINTA roca manchas [3~6] [4~9] 0 70 100 100
PINTA agua rect 0 [0~12] 100 100 sobre=vacio
ELEMENTO coral c=$1,$2,$5
PINTA coral brotes [5~14] densidad=[10~40]
PINTA alga brotes [6~22] densidad=[6~20]
CRIATURA pez [10~26] c=$[1~5],$6
$A=&nom
%70 CRIATURA $A [8~30] nada forma=&cuerpo c=$1,$3 vel=[7~16] inercia=86 caos=9 ve=16 junta=60 grupo=14
%50 CRIATURA medusa [2~6]
EMISOR burbuja [10~90] 90 ritmo=8 ancho=6)G"},
    {"globo", ESCENA, "sacude,luciernagas", R"G(CIELO $7 $8 $9
TEMPERATURA -2
ELEMENTO vidrio solido c=#bfe0f4,#e8f8ff brilla=2
ELEMENTO peana solido c=$1-,$1
PINTA vidrio formula "0.04-abs(hypot(x,y+0.08)-0.82)"
PINTA roca formula "min(0.80-hypot(x,y+0.08),y-[0.38~0.50]-0.05*sin(x*[3~9]))"
PINTA peana poligono 28 86 72 86 78 100 22 100
$A=[1~4]
*[1~4] PINTA madera arbol [32~68] [16~34] tipo=[pino|pino|roble]
%60 DIBUJA [40~60] 62 [12~18] m=ladrillo t=marmol v=oro "...t...|..ttt..|.ttttt.|mmmmmmm|mvmmmvm|mmmmmmm|mmm.mmm"
PINTA nieve formula "0.78-hypot(x,y+0.08)" sobre=vacio densidad=[5~9]
CRIATURA persona [0~2]
CADA [12~20] HAZ TIEMBLA 5 1 ; GRAVEDAD arriba ; TRAS 1.6 HAZ GRAVEDAD abajo)G"},
    {"botella", ESCENA, "oleaje,sacude", R"G(CIELO $7 $8 $9
ELEMENTO vidrio solido c=#9fd0c8,#d4f4ee brilla=2
ELEMENTO corcho solido c=#9a6a3a,#b8854a
ELEMENTO vela solido c=$6,$1+
PINTA vidrio formula "0.035-abs(max(hypot(x+0.15,y*1.35)-0.78,-9))"
PINTA vidrio rect 76 40 96 44
PINTA vidrio rect 76 56 96 60
PINTA vacio rect 74 44 80 56 sobre=vidrio
PINTA corcho rect 92 44 99 56
PINTA agua formula "min(0.74-hypot(x+0.15,y*1.35),y-0.12)" sobre=vacio
DIBUJA 44 48 [22~30] m=madera v=vela "....v......|...vvv.....|..vvvv.v...|.vvvvv.vv..|....m...m..|....m...m..|m...m...m.m|.mmmmmmmmm.|..mmmmmmm..")G"},
    {"ciudad", ESCENA, "tormenta,fuegos,apagon,invasion", R"G(CIELO $7 $8 $9 estrellas=[0~60]
LUZ [25~50]
ELEMENTO torre solido c=$0,$0+
ELEMENTO torreb solido c=$8,$9
ELEMENTO luzv solido c=[#ffd77a,#fff0b0|$5+,$6] luz=3
REPITE [7~11] HAZ PINTA torreb rect i*10-2 rnd([25~45],62) i*10+rnd(5,10) 100
REPITE [6~10] HAZ PINTA torre rect i*12+rnd(-3,3) rnd([38~55],80) i*12+rnd(6,11) 100
PINTA luzv formula "min(fract(x*[11~17])-0.5,fract(y*[9~15])-0.55)" sobre=torre densidad=[25~60]
PINTA luzv formula "min(fract(x*[15~22])-0.6,fract(y*[14~20])-0.6)" sobre=torreb densidad=[15~40]
%60 PINTA luzv circulo [10~90] [10~24] [4~8]
PINTA torre rect 0 96 100 100
CRIATURA coche [3~7] anda forma="..##..|#######|.@...@." c=$1,$2 vel=[14~26] inercia=95 luz=4
%50 EMISOR agua 50 0 ritmo=[60~160] ancho=110 vy=80 vx=[-20~20]
BORDE [abierto|envuelve])G"},
    {"archipielago", ESCENA, "lluvia,siembra,flota", R"G(CIELO $7 $8 $9
!paleta dia
CIELO $7 $8 $9
BORDE abierto
$B=&nom
ELEMENTO $B solido c=$3-,$3,$4-
ELEMENTO cesped solido blando c=$1,$1+
*[3~6] &islote
PINTA cesped brotes [2~4] densidad=70 sobre=$B
*[2~5] PINTA madera arbol [10~90] [12~22]
*[1~3] EMISOR agua [15~85] [28~60] ritmo=[40~90] ancho=2
CRIATURA pajaro [5~14]
%50 CRIATURA nube 1)G"},
    {"lampara", ESCENA, "sacude,calienta", R"G(CIELO $7 $8 $9
!paleta neon
GRAVEDAD abajo
LUZ 30
ELEMENTO vidrio solido c=$0,$0+
ELEMENTO fluido liquido d=50 c=$2-,$2- luz=1
ELEMENTO cera liquido d=42 espesa=[40~70] fluye=2 c=$1,$1+ luz=5 frio=[40~50]>fria
ELEMENTO fria liquido d=60 espesa=[40~70] fluye=2 c=$1,$1- luz=4 calor=[62~75]>cera
ELEMENTO placa solido c=$5,$6 temp=[130~200] luz=4
ELEMENTO tapa solido c=$0,$0+ temp=5
PINTA vidrio formula "0.06-abs(abs(x)-[0.40~0.50]-0.12*cos(y*[2~3]))"
PINTA fluido formula "0.40+0.12*cos(y*2)-abs(x)" sobre=vacio
PINTA placa rect 20 95 80 100
PINTA tapa rect 20 0 80 5
PINTA fria formula "0.36-hypot(x,(y-0.62)*1.2)" sobre=fluido)G"},
    {"zen", ESCENA, "rastrillo,petalos,lluvia", R"G(GRAVEDAD cero
CIELO #d8c8a4 #d8c8a4 #d0be98
ELEMENTO gravilla solido c=#cbb98f,#dccca6
ELEMENTO surco solido c=#a8946a,#b6a378
PINTA gravilla todo
$A=[-0.7~0.7]
$B=[-0.5~0.5]
$C=[-0.9~0.9]
$D=[-0.6~0.6]
PINTA surco formula "sin(min(hypot(x-$A,y-$B),hypot(x-$C,y-$D)*[0.8~1.2])*[36~52])-0.2"
%60 PINTA surco formula "min(sin(y*[36~50])-0.2,min(hypot(x-$A,y-$B)-0.55,hypot(x-$C,y-$D)-0.5))"
PINTA piedra formula "0.16+0.06*ruido(x*5,y*5)-hypot(x-$A,(y-$B)*1.2)"
PINTA roca formula "0.12+0.08*ruido(x*6,y*6)-hypot((x-$C)*1.2,y-$D)"
PINTA musgo formula "0.21-hypot(x-$A,(y-$B)*1.2)" sobre=surco densidad=60
CRIATURA monje 1 libre forma="..#..|.###.|..#.." c=#4a3a5a,#e8c8a0 vel=5 caos=5 deja=surco)G"},
    {"microscopio", ESCENA, "mutante,lluvia,susto", R"G(!paleta [vivo|pastel]
CIELO $6 $6 $5+
GRAVEDAD cero
ELEMENTO lente solido c=#08080c
PINTA lente formula "r-0.96"
$A=&nom
$B=&nom
$C=&nom
ELEMENTO jugo gas d=10 c=$4+,$6 vida=[20~40]
PINTA jugo formula "min(0.95-r,&campo)" densidad=30
CRIATURA $A [30~60] libre forma=[bola|celula|&cuerpo] c=$1,$2 vel=[4~9] inercia=85 caos=14 come=jugo cria=[8~20] vida=[30~60]
CRIATURA $B [4~9] libre forma=&cuerpo c=$3,$0 vel=[8~14] inercia=88 caos=10 ve=20 caza=$A cria=[4~7] hambre=[14~24] tam=1.5
%60 CRIATURA $C [1~3] libre forma=&cuerpo c=$5-,$2 vel=[4~7] inercia=92 caos=8 ve=26 caza=$B hambre=40 tam=2.6
CADA [2~4] HAZ PINTA jugo circulo rnd(20,80) rnd(20,80) 5 densidad=40 sobre=vacio)G"},
    {"ecosistema", ESCENA, "mutante,siembra,lluvia,meteoros", R"G(!paleta [dia|ocaso]
CIELO $7 $8 $9
$A=&nom
$B=&nom
&terreno
$F=&nom
ELEMENTO $F solido blando c=$1,$1+,$5
PINTA $F brotes [6~14] densidad=[20~50]
REACCION $F+vacio=$F+$F [0.4~1.4] max=1 dir=[arriba|vertical]
$D=&nom
$E=&nom
CRIATURA $D [8~16] [anda|vuela] forma=&cuerpo c=$2,$6 vel=[6~12] inercia=80 caos=14 ve=16 come=$F busca=$F cria=[14~30] hambre=[16~30]
CRIATURA $E [2~4] [anda|vuela] forma=&cuerpo c=$3,$0 vel=[11~17] inercia=86 caos=8 ve=26 caza=$D cria=[3~5] hambre=[20~34] tam=1.5
CUANDO $D<2 HAZ TRAS 6 HAZ NACE $D 6
CUANDO $E<1 HAZ TRAS 14 HAZ NACE $E 2)G"},
    {"galerna", ESCENA, "tormenta,oleaje,fuegos", R"G(CIELO #10141e #242c3a #3e4a58
LUZ [35~55]
PINTA roca terreno 97 4
PINTA agua rect 0 [58~68] 100 100 sobre=vacio
ELEMENTO vela solido c=$1,$6
DIBUJA [30~70] [48~54] [24~34] m=madera v=vela "....v......|...vvv.....|..vvvv.v...|.vvvvv.vv..|....m...m..|m...m...m.m|.mmmmmmmmm.|..mmmmmmm.."
PINTA nube techo [8~14] 10
EMISOR agua 50 0 ritmo=[120~220] ancho=120 vy=80 vx=[-50~50]
CADA [4~9] HAZ DESTELLO #dfeaff ; PINTA chispa linea rnd(10,90) 0 rnd(10,90) 60 ; TIEMBLA 3 0.4
CADA 3 HAZ VIENTO 90*sin(t) -14*abs(sin(t)))G"},
    {"faro", ESCENA, "tormenta,oleaje,fuegos", R"G(CIELO #060a1c #101a3a #2a3460 estrellas=[40~100]
LUZ [18~34]
$A=[14~86]
PINTA roca formula "y-0.42-(x-($A-50)/37)^2*[2~5]+0.1*ruido(x*6,y*6)"
PINTA agua rect 0 [80~86] 100 100 sobre=vacio
ELEMENTO blanco solido c=#e8e4dc,#ffffff
ELEMENTO rojo solido c=$1,$1-
ELEMENTO foco solido c=#fff6c8,#ffe27a luz=10
REPITE 6 HAZ PINTA blanco rect $A-4+i*0.3 60-i*6 $A+4-i*0.3 66-i*6 ; SI mod(i,2)>0 HAZ PINTA rojo rect $A-4+i*0.3 60-i*6 $A+4-i*0.3 66-i*6
PINTA foco rect $A-2 24 $A+2 29
PINTA rojo poligono $A-3 24 $A+3 24 $A 18
CRIATURA haz [30~60] libre punto c=#fff2b0,#ffe27a vel=60 inercia=96 vida=1.2 luz=5
EMISOR haz $A 26 ritmo=40 vx=90*cos(t*0.9) vy=0 abre=5
CRIATURA barco 2 nada forma="...*..|..**..|######|.####." c=#7a4a2a,#ffffff vel=5 inercia=96)G"},
    {"verbena", ESCENA, "fuegos,globos,apagon", R"G(!paleta [noche|ocaso]
CIELO $7 $8 $9 estrellas=[20~60]
LUZ [35~60]
PINTA tierra rect 0 92 100 100
$A=[26~74]
ELEMENTO hierro solido c=$5,$5+ luz=2
PINTA hierro formula "0.02-abs(hypot(x-($A-50)/37,y+0.05)-0.62)"
PINTA hierro formula "min(0.6-hypot(x-($A-50)/37,y+0.05),0.02-abs(sin(4*atan2(y+0.05,x-($A-50)/37)))*0.4)"
PINTA hierro poligono $A-1 48 $A+1 48 $A+14 92 $A+11 92 $A 52 $A-11 92 $A-14 92
CRIATURA cabina 90 libre bola c=$1,$2 vel=9 inercia=90 luz=5 tam=0.8
FIGURA cabina "min(0.62-hypot(x-($A-50)/37,y+0.05),1)"
ELEMENTO lona solido c=$1,$1
ELEMENTO lonab solido c=$6,$6
$B=[8~92]
PINTA lona poligono $B-13 92 $B-13 78 $B 66 $B+13 78 $B+13 92
PINTA lonab formula "sin(x*[24~40])" sobre=lona
CRIATURA persona [6~14] c=$3,#f0c9a4
%60 CRIATURA globo [3~8] c=$2,$6)G"},
    {"setas", ESCENA, "esporas,luciernagas,lluvia", R"G(!paleta [noche|abismo|ocaso]
CIELO $7 $8 $9
LUZ [18~50]
PINTA tierra terreno [84~92] [6~14]
ELEMENTO tallo solido c=$6,$5+
ELEMENTO sombrero solido c=$1,$1+,$2 luz=[2~5]
*[5~11] &hongo
PINTA musgo brotes 2 densidad=70 sobre=tierra
ELEMENTO espora gas d=9 c=$5+,$5 vida=[5~9] luz=3
CADA [3~6] HAZ EMISOR espora rnd(8,92) rnd(55,70) ritmo=30 ancho=8 dura=1.5
$D=&nom
%70 CRIATURA $D [6~20] [anda|vuela] forma=&cuerpo c=$3,$4 vel=6 inercia=80 caos=14 luz=2)G"},
    {"geoda", ESCENA, "brota,parte,destellos", R"G(!paleta [neon|vivo]
CIELO $7 $7 $8
GRAVEDAD cero
LUZ [40~80]
PINTA roca todo
$A=0.[45~68]
$B=[1~9]
$C=&nom
$D=&nom
ELEMENTO $C solido c=$1,$1+,$6 brilla=7 luz=2
ELEMENTO $D solido c=$2,$2+,$6 brilla=7 luz=2
ELEMENTO agata solido c=$3,$4,$5
PINTA agata formula "$A+0.25+0.2*ruido(a*2+9,$B)-r" sobre=roca
PINTA vacio formula "$A+0.2*ruido(a*2+9,$B)-r" sobre=agata
PINTA $C formula "$A-0.02+0.2*ruido(a*2+9,$B)-r" sobre=vacio densidad=1
PINTA $C formula "min(r-$A+0.05-0.2*ruido(a*2+9,$B),0.03)" sobre=vacio densidad=16
REACCION $C+vacio=$C+$C [3~9] max=1
REACCION $D+vacio=$D+$D [3~9] max=1
PINTA $D puntos [3~14] 25 25 75 75
TRAS [14~40] HAZ REACCION $C+vacio=$C+$C 0 ; REACCION $D+vacio=$D+$D 0)G"},
    {"cascada", ESCENA, "lluvia,hiela,rebano", R"G(!paleta dia
CIELO $7 $8 $9
TEMPERATURA 18
BORDE abierto
$A=[4|5|6]
REPITE $A HAZ PINTA roca rect i*(100/$A)-2 24+i*(60/$A)+rnd(-3,3) i*(100/$A)+100/$A 100
PINTA roca manchas 6 4 0 30 100 95
PINTA musgo brotes 1 densidad=60 sobre=roca
PINTA vacio rect 70 88 92 97
EMISOR agua [3~8] [6~18] ritmo=[180~320] ancho=5
PINTA madera arbol [10~40] [14~24]
CRIATURA pez [2~5]
CRIATURA mariposa [2~6]
EMISOR niebla [30~80] [50~80] ritmo=5 ancho=20)G"},
    {"esfinge", ESCENA, "ventisca,espejismo,meteoros", R"G(CIELO [#3a1c50 #c05a50 #ffc070|#4a90d0 #a8d0e8 #ffe8c0|#04061a #101436 #3a2c5a estrellas=90]
TEMPERATURA 30
PINTA arena terreno [80~86] [8~18]
ELEMENTO caliza solido c=#d8b070,#c49a5a,#e6c488
ELEMENTO sombra solido c=#8a6638,#9a7444
*[1~3] &piramide
CRIATURA camello [2~6] anda forma=".....##|.#.#.#@|######.|#####..|#.#.#..|#.#.#.." c=#a8733a,#6a4420 vel=4 inercia=94
CADA [14~30] HAZ VIENTO [60|-60] -8 ; TRAS 5 HAZ VIENTO no)G"},
    {"polar", ESCENA, "ventisca,deshielo,aurora", R"G(CIELO [#0a1430 #1c3a5a #6aa0b8 estrellas=70|#8ab8e0 #c4e0f2 #f2f8fc]
TEMPERATURA -1
PINTA hielo formula "min(y-[0.0~0.3]+[0.3~0.9]*abs(x-[-0.5~0.5])*-1+[0.3~0.6]*ruido(x*[2~4],[1~9]),1)"
PINTA agua rect 0 [70~78] 100 100 sobre=vacio
PINTA nieve brotes 3 densidad=90 sobre=hielo
CRIATURA pinguino [5~14] anda forma=".@@.|@@@+|@**.|@**.|@**.|.++." c=#1a1c28,#ffb030 vel=4 caos=6 grupo=14
CRIATURA pez [4~9]
%40 CRIATURA oso 1 anda forma="....##.|######@|######.|######.|#.##.#." c=#f0f0ea,#2a2a30 vel=4 tam=1.6 caza=pinguino)G"},
    {"munecas", ESCENA, "apagon,mudacolor,goteras", R"G(!paleta [papel|ocaso]
CIELO $7 $8 $9
GRAVEDAD abajo
ELEMENTO muro solido c=$0,$0+
ELEMENTO r1 solido blando c=$1,$1
ELEMENTO r2 solido blando c=$2,$2
ELEMENTO r3 solido blando c=$3,$3
ELEMENTO r4 solido blando c=$4,$4
ELEMENTO mueble solido blando c=$5-,$5
ELEMENTO lampara solido blando c=#fff0b0,#ffd870 luz=6
$A=[2|3|4]
$B=[3|4]
REPITE 4 HAZ PINTA r1 rect 10+rnd(0,$A)*0 20 90 96
PINTA r2 formula "mod(floor((x+1.07)*$A/2.14)+floor((y+0.6)*$B/1.52),[2|3])-0.5" 10 20 90 96 sobre=r1
PINTA r3 formula "mod(floor((x+1.07)*$A/2.14)*2+floor((y+0.6)*$B/1.52),[3|4])-1.5" 10 20 90 96 sobre=r1
PINTA muro formula "max(0.03-abs(fract((x+1.07)*$A/2.14+0.5)-0.5),0.04-abs(fract((y+0.6)*$B/1.52+0.5)-0.5))" 10 20 90 97
PINTA vacio formula "min(0.4-abs(fract((y+0.6)*$B/1.52)-0.75)*1.6-0.3,0.2-abs(fract((x+1.07)*$A/2.14+0.5)-0.5))" 14 22 86 95 sobre=muro
PINTA muro poligono 6 20 94 20 [40~60] [2~8]
PINTA mueble brotes [4~8] densidad=[12~26] sobre=muro
PINTA lampara puntos [6~14] 12 24 88 90
CRIATURA persona [5~12] c=$[1~5],#f0c9a4)G"},
    {"panal", ESCENA, "enjambre,goteras,calienta", R"G(CIELO #2a1604 #3a2006 #4a2a08
ELEMENTO cera solido c=#d8942a,#f0b84a
ELEMENTO celda solido blando c=#5a340c,#6a4010
PINTA cera todo
$A=[4|5|6]
PINTA celda formula "0.42-min(hypot(fract(x*$A)-0.5,(fract(y*$A*0.577)-0.5)*1.73),hypot(fract(x*$A+0.5)-0.5,(fract(y*$A*0.577+0.5)-0.5)*1.73))"
PINTA vacio formula "[0.15~0.30]*&campo" sobre=celda
PINTA miel formula "ruido(x*2,y*2)-0.45" sobre=celda
CRIATURA abeja [14~40] libre caos=20
CRIATURA reina 1 libre forma="..##....|.@#@#@#.|..##...." c=#ffb020,#ffffff tam=2 vel=5)G"},
    {"mente", ESCENA, "idea,poda,destellos", R"G(!paleta neon
CIELO $7 $7 $8
GRAVEDAD cero
LUZ [30~50]
$A=&nom
ELEMENTO $A solido c=$1-,$2-
ELEMENTO neurona c=#ffffff,$1,$2,$7 pulso=[6~15]
PINTA $A formula "&silueta"
PINTA neurona formula "min(&silueta,0.14-abs(sin(x*[5~11]+[2~5]*ruido(x*3,y*3))*cos(y*[5~11]+3*ruido(y*3,x*3))))" sobre=$A
PINTA neurona formula "&campo" sobre=$A
CADA rnd(0.6,[2~5]) HAZ EXCITA rnd(15,85) rnd(15,85) [3~8])G"},
    {"pachinko", ESCENA, "compuerta,meteoros,temblor", R"G(!paleta [papel|noche|dia]
CIELO $7 $8 $9
ELEMENTO clavo solido c=$0,$0+ brilla=2
&granos
REPITE [7~10] HAZ PINTA clavo formula "0.13-hypot(fract(x*[4|5|6]+0.5*mod(i,2))-0.5,(y+0.55-i*0.13)*[4|5|6])"
$A=[8|9|10|12]
REPITE 13 HAZ PINTA clavo rect i*$A 72 i*$A+1 100
EMISOR g1 50 0 ritmo=[40~90] ancho=[4~40]
EMISOR g2 [20~80] 0 ritmo=[20~60] ancho=4
%60 EMISOR g3 20+60*abs(sin(t*0.3)) 0 ritmo=30
CADA [30~55] HAZ PINTA vacio rect 0 97 100 100 ; BORDE abierto ; TRAS 5 HAZ BORDE cerrado)G"},
    {"tolvas", ESCENA, "compuerta,temblor,granizo", R"G(!paleta [papel|noche|ocaso]
CIELO $7 $8 $9
BORDE abierto
ELEMENTO rampa solido c=$0,$0+
&granos
$A=[3|4|5]
REPITE $A HAZ PINTA rampa linea 4+42*mod(i,2)+rnd(-3,3) 18+i*(74/$A) 54+42*mod(i,2)+rnd(-3,3) 26+i*(74/$A)+rnd(-6,6) 2
*[2~4] PINTA rampa &[pieza|pieza]
EMISOR g1 [10~45] 0 ritmo=[50~110] ancho=3
EMISOR g2 [55~90] 0 ritmo=[50~110] ancho=3
%50 EMISOR [agua|miel|mercurio|g3] [20~80] 0 ritmo=[40~90]
CADA [16~30] HAZ PINTA vacio formula "0.1-abs(x-[-0.8~0.8])" sobre=rampa ; TRAS 3 HAZ PINTA rampa linea [5~40] [30~80] [55~95] [30~90] 2)G"},
    {"invasion", ESCENA, "invasion,meteoros,fuegos", R"G(CIELO #020208 #05061a #0a0c2a estrellas=[40~100]
LUZ 70
ELEMENTO b1 solido c=$1,$1+ luz=2
ELEMENTO b2 solido c=$2,$2+ luz=2
ELEMENTO muro solido c=$3,$3-
REPITE [5~7] HAZ DIBUJA 8+i*14 14 10 m=b1 "..m..m..|...mm...|.mmmmmm.|mm.mm.mm|mmmmmmmm|m.mmmm.m|..m..m.."
REPITE [5~7] HAZ DIBUJA 8+i*14 32 10 m=b2 "...mm...|.mmmmmm.|mmmmmmmm|m..mm..m|mmmmmmmm|..m..m..|.m.mm.m."
REPITE 4 HAZ PINTA muro rect 10+i*24 78 20+i*24 86
CRIATURA nave [2~4] c=#e8f0ff,$1
ELEMENTO rayo polvo d=30 cae=3 c=#ffffff,$5+ vida=1 luz=7
CADA rnd(0.5,1.6) HAZ EXPLOTA rnd(6,94) rnd(10,38) [3~6] chispa
CADA rnd(1,3) HAZ EMISOR rayo rnd(10,90) 40 ritmo=90 vy=70 dura=0.2
REACCION rayo+muro=vacio+vacio 60
CUANDO b1+b2<1.5 HAZ TRAS 3 HAZ REPITE 6 HAZ DIBUJA 8+i*14 rnd(12,34) 11 m=b1 "..m..m..|...mm...|.mmmmmm.|mm.mm.mm|mmmmmmmm|m.mmmm.m|..m..m..")G"},
    {"reloj", ESCENA, "compuerta,temblor,confeti", R"G(!paleta [noche|papel]
CIELO $7 $8 $9
$A=&nom
$B=&nom
ELEMENTO $A solido c=$1,$1+ luz=[0~4]
ELEMENTO $B polvo d=60 c=$1,$1-,$2 vida=[20~50]
PINTA $A texto "{reloj}" 50 40 [24~34]
CADA [50~70] HAZ ELEMENTO $A polvo ; TRAS 3 HAZ ELEMENTO $A solido ; TRAS 5 HAZ PINTA $B formula "1" sobre=$A ; TRAS 6 HAZ PINTA $A texto "{reloj}" 50 40 [24~34]
%50 CRIATURA luciernaga [6~16])G"},
    {"mirada", ESCENA, "parpadeo,lloro,destellos", R"G(!paleta [noche|abismo]
CIELO $7 $8 $7
GRAVEDAD cero
ELEMENTO fibra solido c=$6,$1,$2,$7 vida=[2~4] luz=2
CRIATURA iris [140~220] libre punto c=$1+ vel=22 inercia=80 deja=fibra
CRIATURA parpado [80~120] libre punto c=$6 vel=34 inercia=85 deja=fibra
FIGURA iris "[0.22~0.34]-hypot(x-(tx-50)/80,y-(ty-50)/120)"
FIGURA parpado "[0.45~0.62]*(1-(x/[0.9~1.1])^2)-abs(y)")G"},
    {"bandada", ESCENA, "tiburon,ventisca,susto", R"G(!paleta [ocaso|dia]
CIELO $7 $8 $9
$A=&nom
CRIATURA $A [140~260] libre [punto|flecha] c=$0,$1- vel=[18~28] inercia=[80~90] caos=[4~12] ve=[14~20] junta=[50~90] grupo=[2~12]
%60 CRIATURA halcon [1~2] libre forma=pajaro c=$1,$0 vel=26 inercia=93 caza=$A tam=1.8 ve=30
%50 PINTA tierra terreno [90~95] [3~8]
CADA [18~30] HAZ FIGURA $A "&silueta" ; TRAS [6~12] HAZ FIGURA $A no)G"},
    {"luciernagas", ESCENA, "luciernagas,lluvia,apagon", R"G(CIELO #040818 #0a1230 #18244a estrellas=[40~100]
LUZ [12~24]
ELEMENTO noche solido c=#04060c,#0a0e18
PINTA noche terreno [82~92] [8~20]
ELEMENTO hojas solido blando c=#060a10,#0c1420
ELEMENTO madera solido c=#05070c,#0a0d14
*[3~7] PINTA madera arbol [4~96] [26~60] tipo=[roble|pino|pino]
CRIATURA luciernaga [30~70] c=[#eaff7a|$1+|$2+]
ELEMENTO luna solido c=#f4eed8,#fffaf0 luz=5
PINTA luna circulo [14~86] [14~26] [4~9]
%50 PINTA vacio circulo [14~86] [12~24] [4~8] sobre=luna)G"},
    {"abismo", ESCENA, "burbujea,tiburon,destellos", R"G(CIELO #01040a #020610 #030818
LUZ [6~14]
TEMPERATURA 6
PINTA roca terreno [80~92] [8~26]
PINTA agua rect 0 0 100 100 sobre=vacio
ELEMENTO coral c=$1,$2,$5 luz=4
PINTA coral brotes [4~10] densidad=[6~16]
CRIATURA medusa [4~10] c=$1+,$2 luz=6
$A=&nom
CRIATURA $A [2~4] nada forma="..##..*|.####..|####@##|.#####*|..###.." c=#1a2030,$5+ vel=6 inercia=93 luz=5 tam=1.6
$B=&nom
CRIATURA $B [20~50] nada punto c=$5+ vel=9 inercia=80 junta=70 grupo=16 luz=5
EMISOR burbuja [10~90] 86 ritmo=14 ancho=4)G"},
    {"camposanto", ESCENA, "tormenta,apagon,luciernagas,parpadeo", R"G(CIELO #0c0818 #241840 #4a2c50 estrellas=40
LUZ [22~36]
PINTA tierra terreno [82~88] [6~14]
ELEMENTO luna solido c=#fff0c0,#ffe090 luz=6
PINTA luna circulo [14~86] [16~28] [7~13]
ELEMENTO lapida solido c=#5a5c68,#7a7c88
*[3~7] DIBUJA [8~92] [76~82] [7~11] m=lapida ".mmm.|mm.mm|m...m|mm.mm|mm.mm|mmmmm"
ELEMENTO rama solido c=#0a060c,#160e1a
TRAZA rama raices [10~90] 86 30 n=700 grosor=1.6 sobre=vacio
ELEMENTO calabaza solido c=#e8741a,#ffa030 luz=5
*[1~4] DIBUJA [8~92] 84 7 m=calabaza p=planta "...p...|.mmmmm.|m.mmm.m|mmmmmmm|m.m.m.m|.mmmmm."
CRIATURA fantasma [3~8]
CRIATURA murcielago [4~10]
PINTA niebla rect 0 70 100 86 densidad=16 sobre=vacio)G"},
    {"dedalo/laberinto", ESCENA, "compuerta,obreras,destellos", R"G(!paleta [papel|noche|dia]
CIELO $7 $7 $8
GRAVEDAD cero
ELEMENTO pasillo solido blando c=$6,$5+
ELEMENTO rastro solido blando c=$1,$1+,$2,$6 vida=[6~14]>pasillo
ELEMENTO piedra solido c=$3,$3-
PINTA piedra todo
TRAZA pasillo laberinto grosor=[1.2~2.0]
CRIATURA raton [3~9] nada forma=bola c=$4,$6 en=pasillo vel=16 caos=22 inercia=70 deja=rastro
REACCION rastro+pasillo=rastro+pasillo 1
%50 CRIATURA gata 1 nada forma=bola c=$0,$1 en=pasillo vel=13 caos=18 caza=raton tam=1.6)G"},
    {"enredadera", ESCENA, "lluvia,estacion,petalos", R"G(!paleta [dia|papel]
CIELO $7 $8 $9
PINTA tierra rect 0 93 100 100
ELEMENTO reja solido blando c=$6,$4+
PINTA reja formula "0.05-min(abs(fract((x+y)*[2|3])-0.5),abs(fract((x-y)*[2|3])-0.5))" [8~20] [6~20] [80~92] 94
ELEMENTO tallo solido blando c=$1,$1+,$1-
ELEMENTO yema solido blando c=$5+
ELEMENTO petalo solido blando c=$2,$2+
PINTA tallo brotes 2 densidad=[6~14] sobre=tierra
REACCION tallo+reja=tallo+tallo [4~14] max=1
REACCION tallo+vacio=tallo+tallo [0.6~3] max=1 dir=arriba
REACCION tallo+reja=tallo+yema [0.4~1] max=1 tambien
REACCION yema+vacio=yema+petalo [4~12]
REACCION yema+reja=yema+petalo 6
CRIATURA abeja [3~8] busca=yema)G"},
    {"meandro", ESCENA, "lluvia,estacion,rebano", R"G(GRAVEDAD cero
CIELO #3a6a34 #3a6a34 #30602c
ELEMENTO prado solido c=$1-,$1
ELEMENTO bosque solido c=$2-,$2
ELEMENTO orilla solido c=#d8c490,#e8d8a8
ELEMENTO rio solido blando c=#2a78c0,#4a9ada,#7ac0ee pulso=[9~15]
PINTA prado todo
PINTA bosque formula "&campo"
$A=[2~5]
$B=0.[15~35]
PINTA orilla formula "0.17-abs(y-$B*sin(x*$A+1)-0.12*sin(x*7))"
PINTA rio formula "0.12-abs(y-$B*sin(x*$A+1)-0.12*sin(x*7))"
CADA 0.7 HAZ EXCITA 1 50 14 rio
CRIATURA balsa [2~5] nada forma=".##.|####|.##." c=#8a5a30,#e8c890 en=rio vel=8 inercia=95
CRIATURA oveja [4~12] libre vel=3 caos=8
*[2~5] DIBUJA [8~92] [12~88] 6 m=ladrillo t=marmol "..t..|.ttt.|ttttt|.mmm.|.m.m.")G"},
    {"eclipse", ESCENA, "eclipse,destellos,meteoros", R"G(CIELO $7 $8 $9 estrellas=[60~120]
!paleta [ocaso|noche]
LUZ [14~30]
ELEMENTO sol solido c=$5+,$6 luz=10
ELEMENTO sombra solido c=#020204
$G=[30~70]
$H=[16~26]
PINTA sol circulo $G 36 $H
CADA 0.4 HAZ PINTA sol circulo $G 36 $H sobre=sombra ; PINTA sombra circulo $G+50*cos(t*0.1+[0~6]) 36+4*sin(t*0.1) $H sobre=sol
&terreno
%60 CRIATURA pajaro [6~14])G"},
    {"raices", ESCENA, "lluvia,obreras,brota", R"G(!paleta [dia|ocaso]
CIELO $7 $8 $9
PINTA tierra rect 0 [34~46] 100 100
PINTA piedra manchas [3~8] [2~5] 0 50 100 100
ELEMENTO raiz solido c=$6,$5+
PINTA madera arbol [30~70] [26~34]
TRAZA raiz raices [40~60] 44 [40~60] n=1800 grosor=[0.7~1.3] sobre=tierra
CRIATURA gusano [5~12]
ELEMENTO savia solido c=#ffffff,$1+,$1,$6 pulso=10 luz=3
REACCION savia+raiz=savia+savia 1
%50 PINTA agua elipse [20~80] [80~92] [10~26] [3~7] sobre=tierra
CADA 6 HAZ EXCITA 50 45 8 savia)G"},
    {"trazado", ESCENA, "destellos,parte,apagon", R"G(!paleta [neon|abismo]
CIELO $7 $7 $8
GRAVEDAD cero
LUZ 40
$A=&nom
ELEMENTO $A solido c=#ffffff,$1,$2-,$7+ pulso=[8~15] luz=5
ELEMENTO placa solido c=$7,$8
PINTA placa todo
TRAZA $A circuito n=[900~1900] grosor=[0.5~0.8]
ELEMENTO chip solido c=$0,$3-
*[2~6] PINTA chip rect [10~50] [10~50] [54~90] [54~60] densidad=0
*[2~5] DIBUJA [15~85] [15~85] [9~16] m=chip p=$A ".p.p.p.|mmmmmmm|pmmmmmp|mmmmmmm|pmmmmmp|mmmmmmm|.p.p.p."
CADA rnd(0.4,[1~3]) HAZ EXCITA rnd(5,95) rnd(5,95) 4)G"},
    {"tapete", ESCENA, "guerra,meteoros,flota", R"G(!paleta [vivo|pastel]
CIELO $7 $8 $9
GRAVEDAD cero
BORDE envuelve
$A=&nom
$B=&nom
$C=&nom
CRIATURA $A [50~90] libre [punto|bola] c=$1 tam=[1~2] vel=[12~18] inercia=80 ve=16 luz=2 grupo=[-40~50]
CRIATURA $B [50~90] libre [punto|bola] c=$2 tam=[1~2] vel=[12~18] inercia=80 ve=16 luz=2 grupo=[-40~50]
CRIATURA $C [40~70] libre [punto|bola] c=$3 tam=[1~2] vel=[12~18] inercia=80 ve=16 luz=2 grupo=[-40~50]
ATRAE $A $B [-80~80]
ATRAE $B $A [-80~80]
ATRAE $B $C [-80~80]
ATRAE $C $B [-80~80]
ATRAE $A $C [-80~80]
ATRAE $C $A [-80~80])G"},

    // ================================================================ ARTE: maneras de mirar de otros, a su manera
    {"mondrian/neoplasticismo", ARTE, "derrite,automata,mudacolor", R"G(GRAVEDAD cero
CIELO #f3f0e6 #f3f0e6 #efece0
ELEMENTO tinta solido c=#141418
ELEMENTO blanco solido c=#f1eee2,#f6f3ea
ELEMENTO rojo solido c=[#d42a1e|#d42a1e|$1]
ELEMENTO azul solido c=[#1c4aa8|#1c4aa8|$2]
ELEMENTO amarillo solido c=[#f4c81e|#f4c81e|$3]
TRAZA tinta,blanco,rojo,azul,amarillo cuadros n=128 grosor=[0.8~2.0]
!obra Composición [2~99])G"},
    {"puntillismo", ARTE, "sevuela,mudacolor,desmorona", R"G(&lienzo
TRAZA t1,t2,t3,t4,t5 girasol [20~80] [20~80] 110 n=[4200~5200] grosor=[0.9~1.2] por=[alto|ruido|radio]
TRAZA t5,t3,t1 girasol [20~80] [30~70] [25~45] n=[600~1200] grosor=1 por=[ruido|radio|angulo]
%60 TRAZA t2,t4 girasol [20~80] [30~70] [10~24] n=[200~400] grosor=1
!obra &titulo)G"},
    {"noche/vangogh", ARTE, "remolino,luciernagas,derrite", R"G(GRAVEDAD cero
CIELO #0c1a44 #16306e #24508e
ELEMENTO a1 solido c=#1a3a84,#2a56a8
ELEMENTO a2 solido c=#3f7ac4,#6aa4dc
ELEMENTO a3 solido c=#0e1c4c,#16306a
ELEMENTO luz1 solido c=[#ffe27a|$5+],#fff4c0 luz=3
ELEMENTO luz2 solido c=[#f0b030|$1],#ffd060
TRAZA a1,a2,a3 pinceladas n=7000 grosor=[0.8~1.2] por=trazo
*[5~9] TRAZA luz1,luz2 espiral [6~94] [6~50] [4~9] n=260 grosor=1.1 por=radio
TRAZA luz1,luz2 espiral [70~88] [14~26] [9~14] n=420 grosor=1.4
ELEMENTO monte solido c=#1c3a5a,#2a5272
ELEMENTO cipres solido c=#0c1a14,#1c3222
PINTA monte terreno [70~78] [10~20]
PINTA cipres formula "[0.10~0.18]*(1-((y-0.25)/1.1)^2)+0.05*sin(y*[9~16])-abs(x+[0.4~1.0]-0.05*sin(y*5))"
REPITE [6~11] HAZ PINTA cipres rect 30+i*6 rnd(80,88) 34+i*6 96 ; PINTA luz1 rect 31+i*6 90 32+i*6 92
!obra Noche en [ninguna parte|casa|voz baja|azul])G"},
    {"ola/hokusai", ARTE, "oleaje,derrite,ventisca", R"G(GRAVEDAD cero
CIELO #e8d8b8 #ead9b6 #d8c8a8
ELEMENTO mar solido c=#1c3f7a,#244c8c
ELEMENTO raya solido c=#6fa0cc,#8cb8dc
ELEMENTO espuma solido c=#f4f0e4,#ffffff
ELEMENTO monte solido c=#4a6484,#5a7494
$A=[-0.5~0.3]
$B=0.[45~65]
PINTA monte formula "y-0.1-abs(x-$A-0.45)*0.7"
PINTA espuma formula "min(y-0.1-abs(x-$A-0.45)*0.7,0.24-y)" sobre=monte
PINTA mar formula "y-0.35-0.12*sin(x*[3~5]+[0~6])"
PINTA mar formula "min($B-hypot(x-$A+0.6,y-0.15),hypot(x-$A+0.25,y+0.1)-$B*0.62)"
PINTA mar poligono 0 [30~45] [10~20] 40 30 100 0 100
PINTA raya formula "sin(hypot(x-$A+0.2,y+0.15)*[30~44])-0.35" sobre=mar
PINTA espuma brotes [2~4] densidad=[45~80] sobre=mar
PINTA espuma formula "min(min(0.06-abs(hypot(x-$A+0.6,y-0.15)-$B),ruido(x*14,y*14)-0.3),[0.0~0.2]-y)"
%60 DIBUJA [55~85] [70~82] 18 m=madera "m.........m|mm.......mm|.mmmmmmmmm.|..mmmmmmm.."
ELEMENTO sello solido c=#c02a20
PINTA sello rect 91 6 95 16
!obra Ola número [2~40])G"},
    {"cubismo", ARTE, "parte,mudacolor,desmorona", R"G(!paleta [tierra|apagado|tierra]
GRAVEDAD cero
CIELO $6 $6 $5+
&pinceles
&tinta
*[14~24] PINTA &una poligono [0~100] [0~100] [0~100] [0~100] [0~100] [0~100] densidad=100
*[3~6] PINTA &una formula "min([0.1~0.5]-abs(x*[0.7~0.9]+y*[0.4~0.7]-[-0.6~0.6]),[0.1~0.5]-abs(x*[-0.7~-0.4]+y*[0.7~0.9]-[-0.5~0.5]))"
TRAZA tinta cara [35~65] 50 [34~44] grosor=[0.7~1.2]
TRAZA tinta cara [35~65] 50 [30~44] grosor=[0.6~1.0]
*[2~5] PINTA tinta linea [0~100] [0~100] [0~100] [0~100] 0.8
!obra Retrato de [nadie|alguien|dos|un lunes])G"},
    {"suprematismo", ARTE, "flota,desmorona,sevuela", R"G(GRAVEDAD cero
CIELO #f0ece0 #f2eee4 #eae6da
ELEMENTO tinta solido c=#18181c
ELEMENTO t1 solido c=[#c8281c|$1]
ELEMENTO t2 solido c=[#e8b020|$2]
ELEMENTO t3 solido c=[#24488c|$3]
ELEMENTO t4 solido c=[#2a6a4a|$4]
$A=[0.80|0.90|0.95]
$B=[0.30|0.44|0.60]
*[7~14] PINTA [tinta|t1|t2|t3|t4|tinta] formula "&barra"
%70 PINTA [tinta|t1] circulo [20~80] [20~80] [6~16]
!obra [Cuadro|Vuelo|Peso] [negro|blanco|sin nombre|número] [2~50])G"},
    {"kandinsky", ARTE, "flota,mudacolor,late", R"G(&lienzo
&tinta
*[5~9] &diana
*[3~7] PINTA tinta linea [0~100] [0~100] [0~100] [0~100] [0.6~1.6]
*[2~5] PINTA &una poligono [10~90] [10~90] [10~90] [10~90] [10~90] [10~90]
%60 PINTA tinta formula "min(mod(floor(x*9)+floor(y*9),2)-0.5,0.2-hypot(x-[-0.7~0.7],y-[-0.5~0.5]))"
%70 TRAZA tinta lisaju [20~80] [20~80] [12~22] grosor=0.7
%50 TRAZA t1,t2 espiral [20~80] [20~80] [8~16] grosor=1
!obra Improvisación [2~60])G"},
    {"circulos", ARTE, "late,mudacolor,derrite", R"G(&lienzo
$A=[3|4|5]
PINTA t1 todo
PINTA t2 formula "mod(floor((x+1.34)*$A/2*1.33)*3+floor((y+1)*$A/2)*5,[3|4|5])-[0.5|1.5]"
PINTA t3 formula "0.45-hypot(fract((x+1.34)*$A/2)-0.5,fract((y+1)*$A/2)-0.5)"
PINTA t4 formula "[0.30~0.36]-hypot(fract((x+1.34)*$A/2)-0.5,fract((y+1)*$A/2)-0.5)"
PINTA t5 formula "[0.18~0.24]-hypot(fract((x+1.34)*$A/2)-0.5,fract((y+1)*$A/2)-0.5)"
PINTA t1 formula "0.1-hypot(fract((x+1.34)*$A/2)-0.5,fract((y+1)*$A/2)-0.5)"
*[2~4] PINTA &una formula "&campo" sobre=&una
!obra &titulo)G"},
    {"rothko", ARTE, "late,niebla,derrite", R"G(!paleta [mono|apagado|vivo]
GRAVEDAD cero
CIELO $7 $7 $8
ELEMENTO t0 solido c=$1-,$1-
ELEMENTO t1 solido c=$1,$1+
ELEMENTO t2 solido c=$2,$2-
ELEMENTO t3 solido c=$3,$3+
PINTA t0 todo
$A=[-0.2~0.2]
PINTA t1 formula "min(1.12-abs(x),$A+0.08-y-0.05)+0.07*(ruido(x*24,y*24)-0.7)" 0 6 100 94
PINTA t2 formula "min(1.12-abs(x),y-$A-0.08)+0.07*(ruido(x*24,y*24)-0.7)" 0 6 100 94
%50 PINTA t3 formula "min(1.10-abs(x),[0.10~0.20]-abs(y-[-0.6~0.6]))+0.07*(ruido(x*24,y*24)-0.7)"
PINTA t1 formula "ruido(x*30,y*4)-0.72" sobre=t2 densidad=30
!obra Sin título [([rojo|negro|naranja|sobre gris])|])G"},
    {"goteo/pollock", ARTE, "derrite,derrama,sevuela", R"G(&lienzo
&tinta
%50 PINTA t5 formula "&campo" densidad=30
TRAZA tinta goteo n=[1800~3000] grosor=[0.6~1.0]
TRAZA t1,t2 goteo n=[1800~3200] grosor=[0.5~1.0] por=trazo
TRAZA t3,t4,t5 goteo n=[1800~3200] grosor=[0.4~0.9] por=trazo
%50 TRAZA tinta goteo n=1400 grosor=0.5
!obra Número [2~60])G"},
    {"opart/riley", ARTE, "remolino,late,automata", R"G(GRAVEDAD cero
CIELO #f6f6f2 #f6f6f2 #f6f6f2
ELEMENTO tinta solido c=[#0a0a0e|#0a0a0e|$0|$1]
%30 ELEMENTO otra solido c=$1
PINTA tinta formula "&optica"
!obra [Corriente|Caída|Blaze|Pulso|Vértigo] [1~9])G"},
    {"bizantino", ARTE, "desmorona,destellos,mudacolor", R"G(!paleta [vivo|tierra]
GRAVEDAD cero
CIELO #1a1408 #1a1408 #1a1408
ELEMENTO teselas solido c=#c8962a,#f4cc5a,#e0b040 brilla=5
&pinceles
&tinta
TRAZA teselas mosaico
PINTA tinta formula "&silueta"
TRAZA t1,t2,t3,t4,t5 mosaico sobre=tinta por=[angulo|radio|ruido|alto]
%60 TRAZA t1,t3 mosaico 50 50 45 por=ruido sobre=tinta
%50 TRAZA t2,t5 rosa 50 50 [16~40] sim=[1~4] grosor=1.4
!obra [Santa|San] [&nom|Nadie|Píxel])G"},
    {"vidriera", ARTE, "parte,destellos,amanece", R"G(!paleta vivo
GRAVEDAD cero
LUZ 55
CIELO #08080c #08080c #08080c
ELEMENTO t1 solido c=$1,$1+ luz=3
ELEMENTO t2 solido c=$2,$2+ luz=3
ELEMENTO t3 solido c=$3,$3+ luz=3
ELEMENTO t4 solido c=$4,$4+ luz=3
ELEMENTO plomo solido c=#0a0a0e,#18181e
$A=[6|8|10|12]
$B=[3~6]
PINTA t1 todo
PINTA t2 formula "mod(floor((a+3.15)*$A/6.283)+floor(r*$B),2)-0.5"
PINTA t3 formula "mod(floor((a+3.15)*$A/6.283)+floor(r*$B)*2,[3|4])-[1.5|2.5]"
PINTA t4 formula "mod(floor((a+3.15)*$A/3.1416)+floor(r*$B),[4|5])-2.5"
PINTA plomo formula "max(0.05-abs(fract(r*$B+0.5)-0.5),[0.02~0.03]-abs(sin(a*$A/2))*r)"
%60 PINTA plomo formula "max(r-1.0,0)*[0|1]"
!obra Rosetón de &nom)G"},
    {"sumi", ARTE, "lluvia,niebla,petalos", R"G(GRAVEDAD cero
CIELO #efe8d8 #f2ecde #e6dcc6
ELEMENTO aguada solido c=#b8b4a8,#c8c4b8
ELEMENTO media solido c=#7c7a76,#8c8a84
ELEMENTO tinta solido c=#1c1c20,#2c2c30
PINTA aguada terreno [40~58] [20~50] densidad=[70~95]
PINTA media terreno [58~72] [14~40] densidad=[75~98]
PINTA vacio formula "ruido(x*2,y*7)-0.55" sobre=aguada
PINTA vacio formula "ruido(x*2+5,y*8)-0.6" sobre=media
%60 PINTA tinta terreno [82~92] [8~20]
%60 &bambu
%50 TRAZA tinta escritura [86~92] [30~50] [8~14] grosor=0.6
%60 CRIATURA grulla [3~7] vuela forma=pajaro c=#26262c,#4a4a50 vel=9 inercia=94 junta=50
ELEMENTO sello solido c=#c42a20
DIBUJA [8~14] [84~90] 6 m=sello "mmmmm|m.m.m|mm.mm|m.m.m|mmmmm"
!obra [Bruma|Silencio|Montaña] y [nadie|agua|caña])G"},
    {"rupestre", ARTE, "sevan,hoguera,desmorona", R"G(GRAVEDAD cero
CIELO #1a0e08 #1a0e08 #1a0e08
LUZ [45~80]
ELEMENTO pared solido c=#b07a4a,#c08a58,#a06c40
ELEMENTO veta solido c=#94623a,#a87246
ELEMENTO almagre solido c=#7a2414,#8c2e1a
ELEMENTO carbon solido c=#241812,#30201a
PINTA pared todo
PINTA veta formula "&campo" densidad=70
*[3~7] DIBUJA [12~88] [16~84] [18~34] m=[almagre|carbon|almagre] &bestia
*[2~5] PINTA [almagre|carbon] puntos [8~26] [5~50] [5~50] [51~95] [51~95]
*[1~4] DIBUJA [10~90] [15~85] [9~13] m=almagre ".m.m.m..|.m.m.m.m|.m.m.m.m|.mmmmm.m|mmmmmmmm|.mmmmmm.|..mmmm.."
TRAZA carbon mano [20~80] [20~80] 20
!obra Lo que vimos ayer)G"},
    {"klimt", ARTE, "destellos,late,desmorona", R"G(GRAVEDAD cero
CIELO #3a2808 #3a2808 #3a2808
ELEMENTO dorado solido c=#d0982a,#f0c850,#e0b03c brilla=6
ELEMENTO cobre solido c=#a86420,#c07a2c brilla=3
&pinceles
&tinta
PINTA dorado todo
PINTA cobre formula "&campo"
*[6~12] TRAZA [tinta|cobre|t1] espiral [5~95] [5~95] [6~15] n=300 grosor=0.8
PINTA t1 formula "&silueta" [20~40] [10~30] [60~80] 100
TRAZA t1,t2,t3,tinta,dorado mosaico sobre=t1 por=[azar|turno]
*[4~9] PINTA &una circulo [10~90] [10~90] [2~5]
!obra [El beso|El abrazo|La siesta] de [nadie|&nom])G"},
    {"miro", ARTE, "flota,parpadeo,sevan", R"G(GRAVEDAD cero
CIELO [#e8dcc0 #e8dcc0 #d8c8a0|#2a5aa8 #2a5aa8 #1e4a94|#f2eee0 #f2eee0 #eae4d0]
ELEMENTO tinta solido c=#101014
ELEMENTO t1 solido c=#d8281e
ELEMENTO t2 solido c=#f4c820
ELEMENTO t3 solido c=#2060b8
ELEMENTO t4 solido c=#2a8a4a
ELEMENTO t5 solido c=#ffffff
*[4~7] PINTA [tinta|tinta|&una] formula "[0.08~0.20]+[0.05~0.20]*ruido(3*atan2(y-[-0.7~0.7],x-[-0.9~0.9]),[1~9])-hypot(x-[-0.9~0.9],y-[-0.7~0.7])"
*[4~8] TRAZA tinta lisaju [10~90] [10~90] [8~20] grosor=[0.5~0.9] n=700
*[3~7] TRAZA tinta estrella [8~92] [8~92] [3~6] grosor=0.6
*[4~8] PINTA &una circulo [8~92] [8~92] [2~6]
*[1~3] PINTA t5 circulo [20~80] [20~80] 5
!obra [Mujer|Pájaro|Perro] [ante|ladrando a] [la luna|la pantalla|ti])G"},
    {"matisse", ARTE, "sevuela,crece,mudacolor", R"G(!paleta [vivo|vivo|pastel]
GRAVEDAD cero
CIELO $6 $6 $6
&pinceles
ELEMENTO t6 solido c=$6,$6
$C=[25~45]
$D=[55~75]
$E=[35~65]
PINTA t1 rect 0 0 $C $E
PINTA t2 rect $C 0 $D $E
PINTA t3 rect $D 0 100 $E
PINTA t4 rect 0 $E $C 100
PINTA t5 rect $C $E $D 100
PINTA t1 rect $D $E 100 100
*[7~13] &alga
!obra [La tristeza|El caracol|La siesta] de [los lunes|&nom|agosto])G"},
    {"lunares/kusama", ARTE, "late,sevuela,crece", R"G(GRAVEDAD cero
CIELO [#d02018|#f4c020|$1|#101014] [#d02018|#f4c020|$1|#101014] $1
ELEMENTO fondo solido c=[#d42a1e|#f4c020|$1]
ELEMENTO lunar solido c=[#ffffff|#ffffff|$6]
ELEMENTO otro solido c=[#101014|#ffffff|$2]
PINTA fondo todo
%60 PINTA otro formula "[0.35~0.55]*(0.8+0.2*abs(cos(a*[3~6])))-hypot(x,y*1.25-0.1)"
TRAZA lunar burbujas n=[300~700] por=trazo variante=50
TRAZA lunar,otro burbujas n=[100~400] por=trazo
!obra [Calabaza|Infinito|Yo] [y|con|sin] lunares)G"},
    {"azulejo", ARTE, "automata,parte,mudacolor", R"G(GRAVEDAD cero
CIELO #f0f2f4 #f0f2f4 #e6eaee
ELEMENTO t1 solido c=[#1c4a9c|#1c4a9c|$1]
ELEMENTO t2 solido c=[#4a86c8|$2]
ELEMENTO t3 solido c=[#f0b428|$3]
ELEMENTO blanco solido c=#f4f4ee,#fafaf6
PINTA blanco todo
%50 ESPEJO [xy|x|xy]
%50 PINTA t2 formula "&baldosa"
TRAZA [t1|t1,t2|t1,t2,t3] losetas grosor=[1.0~2.6] por=[trazo|radio|ruido]
%60 PINTA t3 formula "[0.12~0.22]-hypot(fract(x*[2|3])-0.5,fract(y*[2|3])-0.5)"
!obra Patio [de &nom|sin nadie|al sol])G"},
    {"bauhaus", ARTE, "flota,mudacolor,parte", R"G(&lienzo
&tinta
$A=[1.5|2|2.5|3]
PINTA t1 todo
PINTA t2 formula "mod(floor(x*$A+9)+floor(y*$A+9),[2|3])-0.5"
PINTA t3 formula "0.95-hypot(fract(x*$A)-mod(floor(x*$A+9),2),fract(y*$A)-mod(floor(y*$A+9),2))"
PINTA tinta formula "[0.4~0.7]-hypot(fract(x*$A)-mod(floor(x*$A+9),2),fract(y*$A)-mod(floor(y*$A+9),2))"
PINTA t4 formula "min(0.5-hypot(fract(x*$A)-0.5,fract(y*$A)-0.5),mod(floor(x*$A+9)*[2|3]+floor(y*$A+9),[3|4|5])-2.4)"
PINTA t5 formula "min(fract(x*$A)-fract(y*$A),mod(floor(x*$A+9)+floor(y*$A+9)*[2|3],[4|5])-2.4)"
!obra Escuela, [mañana|tarde|recreo])G"},
    {"pop/warhol", ARTE, "derrite,mudacolor,confeti", R"G(!paleta neon
GRAVEDAD cero
CIELO $6 $6 $6
&pinceles
ELEMENTO t6 solido c=$0
$A=&nom
PINTA t1 rect 0 0 33 50
PINTA t2 rect 33 0 67 50
PINTA t3 rect 67 0 100 50
PINTA t4 rect 0 50 33 100
PINTA t5 rect 33 50 67 100
PINTA t1 rect 67 50 100 100
$B=[1~6]
&serie
%60 PINTA t6 formula "[0.15~0.28]-hypot(fract(x*[14~20])-0.5,fract(y*[14~20])-0.5)" sobre=[t1|t2|t3|t4]
!obra [Seis|Media docena de] [latas|gatos|flores|nadies])G"},
    {"vaporwave", ARTE, "apagon,glitch,oleaje", R"G(GRAVEDAD cero
CIELO [#1a0a3a #8a2a8a #ff7ab8|#0a0a2a #4a1a7a #ff5a9a|$7 $8 $9] estrellas=60
ELEMENTO solar solido c=[#ffd23a|$5+],[#ff8a3a|$1] luz=3
ELEMENTO rejilla solido c=[#ff4fd8|#4ff0ff|$2] luz=4
ELEMENTO suelo solido c=#120828,#160a30
ELEMENTO monte solido c=#2a1050,#3a1668
$A=[30~70]
PINTA solar circulo $A 40 [22~32]
PINTA vacio formula "min(sin(y*[36~50])-0.3+y*0.6,y+0.35)" sobre=solar
%70 PINTA monte terreno 56 [10~26]
PINTA suelo rect 0 58 100 100
PINTA rejilla formula "max(0.03-abs(fract(x/(y-0.06)*[0.5~0.9])-0.5)*(y-0.1),0.035-abs(fract(1/(y-0.06)*[0.5~0.9])-0.5)*(y+0.3)*0.4)" 0 58 100 100
%60 DIBUJA [10~25] 44 20 m=suelo "..m...m..|mmmm.mmmm|m..mmm..m|...mmm...|..m.m.m..|....m....|....mm...|.....m...|.....m...|....mm...|....mm...|....mm..."
!obra [Centro comercial|Playa|Domingo] 19[84~99])G"},
    {"deco", ARTE, "destellos,parte,amanece", R"G(GRAVEDAD cero
CIELO #0a1424 #0a1424 #0a1424
ELEMENTO noche solido c=[#0c1a30|#10241e|#2a0c1c|$0],#0a1424
ELEMENTO dorado solido c=#c8962c,#f0cc64 brilla=5
ELEMENTO crema solido c=#f0e4c8,#faf2de
PINTA noche todo
&decorado
!obra Cine &nom)G"},
    {"alfombra", ARTE, "automata,polillas,mudacolor", R"G(!paleta [vivo|tierra]
GRAVEDAD cero
CIELO $1 $1 $1
&pinceles
&tinta
ESPEJO xy
PINTA t1 todo
$A=[9~16]
*[3~6] PINTA &una formula "mod(floor(abs(x)*$A)*[1~3]+floor(abs(y)*$A)*[1~3],[4~9])-[2.5~5.5]"
*[1~3] PINTA &una formula "0.12-abs(floor(abs(x)*$A)/$A+floor(abs(y)*$A)/$A-[0.3~1.0])"
PINTA tinta formula "0.04-abs(max(abs(x)-0.34,abs(y))-[0.80~0.90])"
PINTA t5 formula "min(max(abs(x)-0.34,abs(y))-0.93,sin(x*60)*2)"
!obra Alfombra de &nom)G"},
    {"glitch", ARTE, "glitch,apagon,automata", R"G(!paleta neon
GRAVEDAD cero
CIELO #050508 #050508 #08080c
&pinceles
PINTA t1 formula "&silueta"
PINTA t2 formula "&campo" sobre=t1
*[12~26] PINTA [&una|vacio|t4] rect [0~70] [0~96] [30~100] [2~99] densidad=0
REPITE [12~26] HAZ PINTA [t3|t4|t5] rect rnd(-20,80) rnd(0,98) rnd(10,120) rnd(0,3)+i*4 densidad=[20~60] sobre=t2
REPITE [10~20] HAZ PINTA vacio rect rnd(-20,70) i*[5~8]+1 rnd(20,110) i*[5~8]+[2~3]
CADA [2~4] HAZ REPITE 3 HAZ PINTA [t1|t3|t5] rect rnd(-10,70) rnd(0,95) rnd(30,110) rnd(3,98) densidad=8
CADA 0.7 HAZ PINTA vacio rect rnd(-10,80) rnd(0,99) rnd(20,110) rnd(0,99) densidad=3
!obra ERROR [100~599])G"},
    {"facetas/lowpoly", ARTE, "desmorona,mudacolor,parte", R"G(&lienzo
TRAZA t1,t2,t3,t4,t5 losetas variante=[82~99] por=[ruido|alto|radio]
%50 PINTA t5 circulo [15~85] [10~35] [6~12]
!obra Paisaje con [aristas|prisa|frío])G"},
    {"curvas/mapa", ARTE, "lluvia,oleaje,crece", R"G(&lienzo
&tinta
$A=[1~2].[1~9]
$B=[4~9]
PINTA t1 formula "ruido(x*$A+3,y*$A+3)-0.42"
PINTA t2 formula "ruido(x*$A+3,y*$A+3)-0.54"
PINTA t3 formula "ruido(x*$A+3,y*$A+3)-0.64"
PINTA t4 formula "ruido(x*$A+3,y*$A+3)-0.74"
PINTA tinta formula "[0.07~0.12]-fract(ruido(x*$A+3,y*$A+3)*[12~22])"
%60 PINTA t5 formula "min(0.03-abs(x*0.7+y*0.7*sin(x*2)-0.1),sin(x*40))"
!obra Mapa de [donde no fui|&nom|tu casa])G"},
    {"retrato", ARTE, "parpadeo,derrite,sevuela", R"G(&lienzo
&tinta
PINTA &una formula "&campo"
PINTA t5 formula "0.72-hypot((x+[-0.1~0.1])*1.35,y-0.05)"
PINTA &[una|una] formula "min(0.74-hypot(x*1.3,y+0.02),-y-[0.25~0.45]+[0.05~0.25]*sin(x*[4~12]))"
PINTA t3 formula "min(0.9-hypot(x,y-1.35),1)"
%50 PINTA t1 formula "min(0.72-hypot(x*1.35,y-0.05),x*[1|-1])" sobre=t5
TRAZA tinta cara 50 50 [40~46] grosor=[0.8~1.6]
%50 TRAZA t2,t4 pinceladas n=[900~2200] por=trazo sobre=t5
!obra Retrato de [nadie|alguien que miraba|ti, creo|&nom])G"},
    {"nenufares/monet", ARTE, "lluvia,oleaje,petalos", R"G(GRAVEDAD cero
CIELO #5a86a8 #6a94a8 #4a7a8c
ELEMENTO a1 solido c=#4a7aa4,#5a8cb4
ELEMENTO a2 solido c=#6a9a94,#82b0a4
ELEMENTO a3 solido c=#8a7ab0,#a08cc0
ELEMENTO a4 solido c=#3a6a70,#2f5a64
ELEMENTO hoja solido c=#5a8a4a,#74a45a,#486f40
ELEMENTO petalo solido c=[#f4c8d8|$1+],#ffffff
PINTA a1 todo
*[3~5] PINTA [a2|a3|a4] formula "ruido(x*[2~4],y*[9~16]+[0~40])-[0.50~0.60]"
*[8~15] &nenufar
!obra Estanque, [mañana|tarde|sin gafas])G"},
    {"grito", ARTE, "remolino,derrite,glitch", R"G(GRAVEDAD cero
CIELO #c8421e #e88a2a #f0b040
ELEMENTO c1 solido c=#d8501e,#e8702a
ELEMENTO c2 solido c=#f0a030,#f8c050
ELEMENTO c3 solido c=#1c2c54,#2a4070
ELEMENTO c4 solido c=#6a3a24,#8a4e30
ELEMENTO piel solido c=#d8c08a,#e8d4a0
ELEMENTO tinta solido c=#14101a
PINTA c1 todo
PINTA c2 formula "sin(y*[12~18]+[2~4]*sin(x*[2~4])+[3~6]*ruido(x*2,y*2))-0.1"
PINTA c3 formula "y-0.05-0.25*sin(x*2+[0~6])-0.2*ruido(x*3,y*5)"
PINTA c1 formula "sin(y*20+5*ruido(x*3,y*3))-0.7" sobre=c3
PINTA c4 poligono 0 [62~72] 100 [96~100] 0 100
PINTA tinta linea 0 [58~62] [84~100] 98 1
PINTA tinta linea 0 [66~70] [64~80] 98 1
$A=[-0.1~0.3]
PINTA tinta formula "min(0.24+0.05*sin(y*6)-abs(x-$A),y-0.3)"
PINTA piel formula "0.19-hypot((x-$A)*1.3,y-0.12)"
PINTA tinta formula "0.035-min(hypot(x-$A-0.06,y-0.07),hypot(x-$A+0.06,y-0.07))"
PINTA tinta formula "0.045-hypot((x-$A)*1.3,(y-0.2)*0.7)"
!obra [Ay|Lunes|¡El café!])G"},
    {"minimal", ARTE, "desmorona,crece,sevan", R"G(!paleta [papel|noche|papel]
GRAVEDAD cero
CIELO $7 $7 $7
ELEMENTO t1 solido c=$1,$1
ELEMENTO t2 solido c=$2,$2
&poco
!obra [Casi nada|Uno|Aquí|.|Punto y aparte])G"},
    {"enso", ARTE, "lluvia,petalos,sevan", R"G(GRAVEDAD cero
CIELO #f0eadc #f0eadc #e6deca
ELEMENTO tinta solido c=#16161a,#26262a
ELEMENTO sello solido c=#c42a20
PINTA tinta formula "min([0.03~0.06]+[0.05~0.12]*ruido(a*[1~3]+7,3)-abs(r-0.[50~66]),ruido(a*[2~4]+9,r*[24~40])-[0.20~0.38])"
PINTA vacio formula "0.[18~40]-abs(a-[-2.6~2.6])" sobre=tinta densidad=[60~100]
%60 TRAZA tinta escritura [84~92] [30~60] 12 grosor=0.6
PINTA sello rect 84 82 89 89
!obra Círculo a la [primera|tercera|enésima])G"},
    {"celosia", ARTE, "automata,destellos,mudacolor", R"G(!paleta [vivo|noche|tierra]
GRAVEDAD cero
CIELO $7 $7 $7
&pinceles
&tinta
$A=[1.5|2|2.5|3]
PINTA t1 todo
PINTA t2 formula "[0.38~0.46]-min(max(abs(fract(x*$A)-0.5),abs(fract(y*$A)-0.5)),(abs(fract(x*$A)-0.5)+abs(fract(y*$A)-0.5))*0.707)"
PINTA t3 formula "[0.24~0.32]-min(max(abs(fract(x*$A)-0.5),abs(fract(y*$A)-0.5)),(abs(fract(x*$A)-0.5)+abs(fract(y*$A)-0.5))*0.707)"
PINTA t4 formula "[0.10~0.20]-hypot(fract(x*$A)-0.5,fract(y*$A)-0.5)"
PINTA tinta formula "[0.02~0.04]-abs(min(max(abs(fract(x*$A)-0.5),abs(fract(y*$A)-0.5)),(abs(fract(x*$A)-0.5)+abs(fract(y*$A)-0.5))*0.707)-0.35)"
%60 PINTA t5 formula "0.14-hypot(fract(x*$A+0.5)-0.5,fract(y*$A+0.5)-0.5)"
!obra Patio de los [leones|gatos|&nom])G"},
    {"placeres/pulsar", ARTE, "late,temblor,sevuela", R"G(GRAVEDAD cero
CIELO #000000 #000000 #000000
ELEMENTO blanco solido c=[#f0f0f0|#f0f0f0|$1+|$2+] luz=[0~2]
ELEMENTO negro solido c=#040406
TRAZA blanco,negro ondas n=[18~34] grosor=[0.4~0.7]
!obra Una estrella que se apagó)G"},
    {"cuna/constructivismo", ARTE, "parte,flota,temblor", R"G(GRAVEDAD cero
CIELO #ece4d4 #ece4d4 #e4dac6
ELEMENTO tinta solido c=#16161a
ELEMENTO rojo solido c=[#cc2418|#cc2418|$1]
ELEMENTO gris solido c=#a8a298,#b8b2a8
PINTA tinta poligono 0 0 [40~70] 0 [10~40] 100 0 100
PINTA gris circulo [55~75] [35~65] [22~32]
PINTA vacio circulo [55~75] [35~65] [14~20] sobre=gris
PINTA rojo poligono [0~10] [5~25] [0~10] [70~95] [60~75] [45~55]
*[3~7] PINTA [tinta|rojo|gris] formula "&barra"
*[1~3] PINTA [rojo|tinta] texto "[YA|EH|OJO|NO|SÍ|QUÉ|HOY]" [20~80] [15~85] [12~22]
!obra [Golpea|Mira|Despierta] con [la cuña roja|todo])G"},
    {"fauve", ARTE, "derrite,mudacolor,estacion", R"G(!paleta [vivo|neon]
GRAVEDAD cero
CIELO $7 $8 $9
!paleta vivo
&pinceles
&tinta
PINTA t1 terreno [38~48] [20~50]
PINTA t2 terreno [50~60] [16~40]
PINTA t3 terreno [62~72] [12~36]
PINTA t4 terreno [76~86] [10~26]
TRAZA t1,t2,t3,t4,t5 pinceladas n=[2400~4200] grosor=[1.0~1.8] por=trazo sobre=[t1|t2|t3|t4]
PINTA t5 circulo [12~88] [10~24] [5~11]
*[2~5] &arbolito
!obra [Colina|Colliure|Costa] [roja|a las tres|sin permiso])G"},
    {"mandala", ARTE, "sopla,late,desmorona", R"G(&lienzo
*[3~6] TRAZA &[tintas|unas] &[figura|figura] 50 50 [16~48] sim=[4~12] grosor=[0.6~1.3] por=[radio|angulo|paso]
PINTA &una circulo 50 50 [2~6]
TRAZA &[tintas|unas] [rosa|estrella|espiro] 50 50 46 grosor=[0.8~1.5] por=radio
%50 TRAZA &[tintas|unas] [rosa|lisaju] 50 50 [10~24] sim=[3~8] doble por=radio
!obra Aliento [2~99])G"},
    {"calavera", ARTE, "petalos,luciernagas,parpadeo", R"G(GRAVEDAD cero
CIELO [#1a0a24 #2a1034 #3a1640|$7 $7 $8]
ELEMENTO hueso solido c=#f4ecd8,#fff8e8
&pinceles
&tinta
PINTA hueso formula "0.62-hypot(x*0.95,y+0.18)"
PINTA hueso formula "min(0.32-abs(x),min(y+0.1,0.72-y))"
PINTA tinta formula "0.15-hypot(abs(x)-0.26,(y+0.08)*0.9)"
PINTA t1 formula "0.10+0.03*sin(atan2(y+0.08,abs(x)-0.26)*[5~8])-hypot(abs(x)-0.26,y+0.08)"
PINTA tinta formula "min(0.08-abs(x)*1.2,min(y-0.14,0.30-y))"
PINTA tinta formula "min(0.02-abs(fract(x*9)-0.5)*0.12,min(y-0.44,min(0.66-y,0.28-abs(x))))"
PINTA tinta formula "min(0.012-abs(y-0.55),0.28-abs(x))"
TRAZA t2,t3 rosa 50 [18~26] [7~12] sim=[2~5] grosor=0.7
*[3~6] TRAZA &unas rosa [6~94] [70~92] [5~9] grosor=1 n=300
*[4~9] TRAZA &unas estrella [4~96] [4~60] [2~4] grosor=0.6
!obra Ofrenda a &nom)G"},
    {"lewitt", ARTE, "sevuela,automata,mudacolor", R"G(&lienzo
*[2~4] TRAZA &[una|una] rayas 50 50 50 n=[24~60] grosor=[0.4~1.0]
%60 TRAZA &unas rayas 50 50 50 n=[20~40] grosor=0.6 por=radio
!obra Dibujo de pared [100~999])G"},
    {"garabato/basquiat", ARTE, "parpadeo,derrama,glitch", R"G(&lienzo
&tinta
*[4~8] PINTA &una formula "min([0.2~0.6]-abs(x-[-1.0~1.0]),[0.15~0.5]-abs(y-[-0.8~0.8]))+0.08*(ruido(x*20,y*20)-0.6)"
PINTA t1 formula "0.5-hypot((x-[-0.4~0.4])*1.2,y-0.05)" densidad=90
TRAZA tinta cara [35~65] 50 [34~44] grosor=1.8
%70 DIBUJA [30~70] [8~16] [16~24] m=[tinta|t5] "m...m...m|m..m.m..m|m.m...m.m|mm.....mm|m.......m"
TRAZA tinta escritura [15~85] [70~88] [16~30] grosor=0.7
%60 TRAZA t5 escritura [15~85] [12~30] [14~26] grosor=0.7
TRAZA &unas goteo n=900 grosor=0.6
!obra [Rey|Reina|Santo] de [la acera|los píxeles|nada])G"},
    {"moire", ARTE, "remolino,late,automata", R"G(!paleta [papel|noche]
GRAVEDAD cero
CIELO $7 $7 $7
ELEMENTO t1 solido c=[$0|$1],[$0|$1]
ELEMENTO t2 solido c=$2,$2+
$A=[0.05~0.40]
$B=[26~48]
PINTA t1 formula "sin(hypot(x-$A,y)*$B)"
PINTA t2 formula "sin(hypot(x+$A,y-[-0.3~0.3])*$B)" sobre=[t1|vacio]
!obra Interferencia)G"},
    {"nazca", ARTE, "sevan,ventisca,automata", R"G(GRAVEDAD cero
CIELO #a8703c #a8703c #98622e
ELEMENTO llano solido c=#a8703c,#b47c48,#9c6634
ELEMENTO linea solido c=#ecd8b0,#f8ead0
PINTA llano todo
*[2~4] TRAZA linea [espiral|lisaju|dragon|estrella|rosa] [15~85] [20~80] [14~36] grosor=0.7
%70 DIBUJA [20~80] [20~80] [26~40] m=linea &bestia
TRAZA linea mano [25~75] [30~70] [20~36] grosor=0.8
*[2~5] PINTA linea linea [0~100] 0 [0~100] 100 0.7
!obra Para que lo vean desde arriba)G"},
    {"nudo", ARTE, "destellos,late,derrite", R"G(!paleta [noche|abismo|papel]
GRAVEDAD cero
CIELO $7 $7 $8
$A=[1~9999]
$B=[lisaju|espiro|rosa|lisaju]
ELEMENTO borde solido c=$0,$0
ELEMENTO cinta solido c=$1,$1+ brilla=3
ELEMENTO alma solido c=$5+,$6 luz=3
TRAZA borde $B 50 50 44 semilla=$A n=2200 grosor=[4.0~5.5] ritmo=30
TRAZA cinta $B 50 50 44 semilla=$A n=2200 grosor=[2.4~3.4] ritmo=30
TRAZA alma $B 50 50 44 semilla=$A n=2200 grosor=0.6 ritmo=20
!obra Nudo que no se deshace)G"},
    {"constelacion", ARTE, "meteoros,sevan,luciernagas", R"G(CIELO #04061a #0a1030 #141c44 estrellas=120
GRAVEDAD cero
ELEMENTO hilo solido c=#4a5a94,#5a6ca8
ELEMENTO astro solido c=#ffffff,$5+ luz=6 brilla=8
$A=[8~50]
$B=[10~50]
*[4~8] &union
%50 DIBUJA [30~70] [30~70] [40~70] m=hilo &bestia
!obra Constelación [del|de la|sin] [&nom|gato|silla|nadie])G"},
    {"carta", ARTE, "oleaje,sevan,lluvia", R"G(GRAVEDAD cero
CIELO #d8c090 #d8c090 #ccb280
ELEMENTO papel solido c=#dcc698,#e6d2a8
ELEMENTO costa solido c=#6a4420,#7a5028
ELEMENTO tierras solido c=#b8a060,#a89454
ELEMENTO rojo solido c=#a82a1c
$A=[1~2].[2~9]
PINTA papel todo
PINTA tierras formula "ruido(x*$A+7,y*$A+7)-0.56"
PINTA costa formula "0.018-abs(ruido(x*$A+7,y*$A+7)-0.56)"
PINTA costa formula "0.006-abs(ruido(x*$A+7,y*$A+7)-0.52)"
PINTA rojo formula "min(0.02-abs(y-0.4*sin(x*[1~3])),sin(x*30))" sobre=papel
TRAZA costa estrella [82~90] [76~86] 8 grosor=0.6 n=300
PINTA rojo texto "x" [20~80] [25~75] 9
TRAZA costa escritura [15~40] [10~16] [12~20] grosor=0.5
CRIATURA carabela [1~3] libre forma="...*..|..**..|.***..|######|.####." c=#5a3818,#ffffff vel=3 inercia=96 caos=4
!obra Aquí hay [monstruos|gatos|siesta])G"},
    {"abedules", ARTE, "hojarasca,ventisca,estacion", R"G(!paleta [ocaso|pastel|tierra]
GRAVEDAD cero
CIELO $7 $8 $9
&pinceles
ELEMENTO corteza solido c=#e8e4da,#f6f2ea
ELEMENTO mancha solido c=#2a2a30,#3a3a40
TRAZA t1,t2,t3,t4 girasol 50 90 120 n=[2600~3800] grosor=1.2 por=[ruido|azar]
REPITE [6~12] HAZ PINTA corteza linea i*9+rnd(0,6) -2 i*9+rnd(-1,7) 102 rnd(2,5)
PINTA mancha formula "min(ruido(x*9,y*[26~40])-0.68,1)" sobre=corteza
!obra Bosque de [oro|nadie|jueves])G"},
    {"ventana/hopper", ARTE, "amanece,apagon,sevan", R"G(GRAVEDAD cero
CIELO [#7ab0d8 #a8cce4 #e8e4c8|#0a1430 #1a2850 #3a4470]
ELEMENTO pared solido c=$1,$1
ELEMENTO sombra solido c=$1-,$1-
ELEMENTO luzp solido c=$1+,$5+
ELEMENTO marco solido c=$6,$6
ELEMENTO tinta solido c=$0,$0
PINTA pared todo
PINTA sombra poligono 0 [76~84] 100 [76~84] 100 100 0 100
$A=[8~34]
PINTA marco rect $A 12 $A+34 62
PINTA vacio rect $A+2 15 $A+16 59
PINTA vacio rect $A+18 15 $A+32 59
PINTA luzp poligono $A+40 [26~34] $A+60 [18~28] $A+60 [66~76] $A+40 [72~84] sobre=pared
%70 DIBUJA $A+[44~58] 78 [9~12] m=tinta "..mm..|..mm..|...m..|.mmm..|.mmm..|.mmmm.|..mmmm|..mm.m|.mm..m|.mm..m"
!obra [Habitación|Mañana|Alguien] en [una pantalla|otra parte])G"},

    // ================================================================ ALQUIMIA: leyes nuevas, a ver qué pasa
    {"tijera", ALQUIMIA, "mutante,guerra,anade", R"G(!paleta [vivo|neon|pastel]
GRAVEDAD cero
CIELO $7 $8 $9
&pinceles
PINTA t1 todo
*[4~9] PINTA &una circulo [0~100] [0~100] [6~20]
$A=[8~45]
REACCION t1+t2=t1+t1 $A
REACCION t2+t3=t2+t2 $A
REACCION t3+t4=t3+t3 $A
REACCION t4+t5=t4+t4 $A
REACCION t5+t1=t5+t5 $A
%50 REACCION t1+t4=t1+t1 [2~20]
PINTA t2 circulo 25 25 12
PINTA t3 circulo 75 30 12
PINTA t4 circulo 70 75 12
PINTA t5 circulo 28 72 12)G"},
    {"oleada", ALQUIMIA, "destellos,poda,mutante", R"G(!paleta [neon|vivo]
GRAVEDAD cero
LUZ [40~100]
CIELO $7 $7 $8
$A=&nom
ELEMENTO $A solido c=[$6|#ffffff],$1,$2,$[7|0|3-] pulso=[3~15] luz=[0~5]
PINTA $A [todo|formula "&campo"|formula "&silueta"|formula "&campo"]
%50 PINTA vacio formula "&campo" sobre=$A densidad=[10~60]
CADA rnd([0.3~1.5],[2~6]) HAZ EXCITA rnd(5,95) rnd(5,95) [2~9]
TRAS 0.5 HAZ REPITE 6 HAZ EXCITA rnd(5,95) rnd(5,95) 4)G"},
    {"celulas", ALQUIMIA, "automata,mutante,destellos", R"G(!paleta [neon|vivo|papel]
GRAVEDAD cero
CIELO $7 $7 $8
$A=&nom
$B=&nom
ELEMENTO $A solido c=$1,$1+ luz=[0~3]
ELEMENTO $B solido c=$2,$3,$4-,$7 vida=[1~6]
PINTA $A [puntos [900~3000]|formula "&campo"|formula "&silueta"] densidad=[30~90]
AUTOMATA $A &reglavida [deja=$B|deja=$B|] lado=[1~3] cada=[3~8]
CADA [6~14] HAZ PINTA $A manchas 3 5 densidad=40 sobre=vacio)G"},
    {"telar", ALQUIMIA, "automata,mudacolor,desmorona", R"G(!paleta [vivo|papel|noche|tierra]
GRAVEDAD cero
CIELO $7 $7 $8
$A=&nom
$B=&nom
ELEMENTO $A solido c=$1,$1+
ELEMENTO $B solido c=$[2|7|6],$[2|7|6]
PINTA $A [linea 50 0 50 1 1|puntos [2~30] 0 0 100 2]
AUTOMATA $A [30|90|110|45|73|105|150|169|225|22|126|182|60|54|62|94] deja=$B lado=[1~2] cada=[1~4]
CADA [12~26] HAZ AUTOMATA $A rnd(18,254) deja=$B lado=[1~2] cada=[1~4] ; PINTA $A puntos 20 0 0 100 2)G"},
    {"dendrita", ALQUIMIA, "brota,parte,calienta", R"G(!paleta [noche|neon|abismo]
GRAVEDAD cero
CIELO $7 $8 $7
$A=&nom
$B=&nom
$C=&nom
ELEMENTO $A solido c=$1,$1+,$6 luz=[0~4] brilla=4
ELEMENTO $B solido c=$2,$2+,$5 luz=[0~4]
REACCION $A+vacio=$A+$A [20~70] max=1
REACCION $B+vacio=$B+$B [20~70] max=1
%60 REACCION $A+vacio=$A+$B [1~4] max=1 tambien
PINTA $A puntos [2~9]
PINTA $B puntos [1~8]
%50 ESPEJO [x|xy]
ELEMENTO $C gas d=9 c=$3,$4 vida=[3~8]
$G=[9~16]
TRAS $G HAZ REACCION $A+vacio=$A+$A 0 ; REACCION $B+vacio=$B+$B 0
CADA $G+[10~16] HAZ REACCION $A+vacio=$C+vacio 6 ; TRAS 6 HAZ REACCION $A+vacio=$A+$A 30 max=1 ; PINTA $A puntos 5 ; TRAS $G HAZ REACCION $A+vacio=$A+$A 0)G"},
    {"incendio", ALQUIMIA, "lluvia,siembra,ventisca", R"G(!paleta [vivo|neon|pastel]
GRAVEDAD cero
CIELO $7 $7 $8
$A=&nom
$B=&nom
$C=&nom
ELEMENTO $A solido c=$1,$1-,$2-
ELEMENTO $B solido c=$6,$5,$3,$4- vida=[1~4]>$C luz=[3~8]
ELEMENTO $C solido c=$7,$8
PINTA $A [todo|formula "&campo"|formula "&campo"]
REACCION $B+$A=$B+$B [5~22]
REACCION $C+$A=$A+$A [0.3~2]
REACCION $C+vacio=$C+vacio 0
CADA [3~8] HAZ PINTA $B circulo rnd(5,95) rnd(5,95) 2 sobre=$A
PINTA $B puntos [2~6])G"},
    {"mejunje", ALQUIMIA, "calienta,sacude,mutante", R"G(!paleta [vivo|pastel|neon]
CIELO $7 $8 $9
$A=&nom
$B=&nom
$C=&nom
ELEMENTO $A liquido d=[20~35] fluye=[2~9] espesa=[0~60] c=$1,$1+
ELEMENTO $B liquido d=[45~60] fluye=[2~9] espesa=[0~60] c=$2,$2+
ELEMENTO $C liquido d=[75~95] fluye=[1~5] espesa=[20~80] c=$3,$3- luz=[0~4]
ELEMENTO vaso solido c=$6,$5+
PINTA vaso formula "min([0.05~0.08]-abs(max(abs(x)-[0.55~1.1],y-0.82)),y+0.85)"
EMISOR $A [30~45] 0 ritmo=[120~260] ancho=6 dura=[10~22]
EMISOR $B [55~70] 0 ritmo=[120~260] ancho=6 dura=[10~22]
EMISOR $C 50 0 ritmo=[90~200] ancho=8 dura=[8~18]
ELEMENTO vaho gas d=6 c=$4,$4+ vida=[2~5]
REACCION $A+$C=[vaho+$C|$A+$B|$B+$B|$C+vaho] [0.5~6]
%60 REACCION $B+$C=[$A+$C|vaho+$B|$C+$C] [0.2~3]
CADA [14~26] HAZ EMISOR [$A|$B|$C] rnd(35,65) 0 ritmo=200 dura=3)G"},
    {"moho", ALQUIMIA, "siembra,mutante,destellos", R"G(!paleta [abismo|noche]
GRAVEDAD cero
CIELO $7 $7 $7
$A=&nom
$B=&nom
ELEMENTO $B solido blando c=$6,$1,$2,$7 vida=[2~6] luz=[1~4]
CRIATURA $A [180~300] libre punto c=$5+ vel=[14~26] inercia=[50~80] caos=[10~30] ve=[4~9] busca=$B deja=$B
%60 PINTA $B circulo 50 50 [6~30]
CADA [14~24] HAZ PINTA vacio circulo rnd(20,80) rnd(20,80) 14 sobre=$B)G"},
    {"plaga", ALQUIMIA, "siembra,anade,mutante", R"G(!paleta [vivo|pastel|tierra]
GRAVEDAD cero
CIELO $7 $8 $9
$A=&nom
$B=&nom
$C=&nom
$D=&nom
ELEMENTO $A solido c=$1,$1+
ELEMENTO $B solido c=$2,$3 vida=[3~9]>$C
ELEMENTO $C solido c=$4-,$4 vida=[4~12]
PINTA $A formula "&campo"
PINTA $A formula "&campo"
REACCION $A+vacio=$A+$A [1~5] max=[0|1|2]
REACCION $B+$A=$B+$B [2~10]
PINTA $B puntos [3~12]
CUANDO $B<0.1 HAZ PINTA $B puntos 4 sobre=$A
CUANDO $A<4 HAZ PINTA $A manchas 6 6
%60 CRIATURA $D [6~20] libre forma=&cuerpo c=$5,$6 vel=9 caos=16 come=$B busca=$B)G"},
    {"pendulo", ALQUIMIA, "sacude,anade,granizo", R"G(!paleta [papel|noche|vivo]
CIELO $7 $8 $9
&granos
$A=&nom
ELEMENTO $A solido c=$0,$0+
PINTA $A formula "&silueta" [25~40] [25~40] [60~75] [60~75]
PINTA g1 rect 0 [70~85] 100 100
PINTA g2 rect 0 [50~66] 100 [70~80] sobre=vacio
CADA [0.10~0.20] HAZ GRAVEDAD 90+[60~180]*sin(t*[0.3~0.9])
%60 PINTA [g3|agua|mercurio] circulo 50 20 [8~16])G"},
    {"estratos", ALQUIMIA, "temblor,compuerta,lluvia", R"G(!paleta [tierra|vivo|pastel]
CIELO $7 $8 $9
&granos
EMISOR g1 50+45*sin(t*[0.2~0.9]) 0 ritmo=[200~380] ancho=5
EMISOR g2 50+45*sin(t*[0.2~0.9]+2) 0 ritmo=[200~380] ancho=5
EMISOR g3 50+45*cos(t*[0.2~0.9]) 0 ritmo=[120~240] ancho=5
CUANDO vacio<35 HAZ TIEMBLA 6 2 ; PINTA vacio rect 0 90 100 100 ; BORDE abierto ; TRAS 8 HAZ BORDE cerrado)G"},
    {"ferrofluido", ALQUIMIA, "destellos,sacude,anade", R"G(!paleta [noche|papel]
CIELO $7 $8 $9
GRAVEDAD centro fuerza=[0.6~2.0] x=[35~65] y=[35~65]
$A=&nom
$B=&nom
ELEMENTO $A liquido d=90 fluye=[1~5] espesa=[20~70] c=$0,$0+ brilla=6
ELEMENTO $B liquido d=40 fluye=6 c=$1,$1+
PINTA $A circulo 50 50 [16~26]
PINTA $B anillo 50 50 [28~40] [6~14]
CADA [3~7] HAZ GRAVEDAD centro x=rnd(25,75) y=rnd(25,75)
%60 CADA [9~16] HAZ GRAVEDAD fuera ; TRAS 0.8 HAZ GRAVEDAD centro)G"},
    {"sopa", ALQUIMIA, "mutante,anade,guerra,calienta", R"G(!paleta [vivo|neon|pastel|noche]
GRAVEDAD [abajo|cero|abajo|centro|arriba]
CIELO $7 $8 $9
$A=&nom
$B=&nom
$C=&nom
$D=&nom
ELEMENTO $A &estado c=$1,$1+
ELEMENTO $B &estado c=$2,$2-
ELEMENTO $C &estado c=$3,$3+ luz=[0|0|4]
ELEMENTO $D &estado c=$4,$4- [vida=[3~12]>$A|]
PINTA $A formula "&campo" densidad=[40~100]
PINTA $B formula "&campo" sobre=vacio densidad=[40~100]
PINTA $C formula "&campo" sobre=[$A|$B] densidad=[20~80]
REACCION $A+$B=[$A|$C|$D]+[$B|$D|$A] [0.5~20] max=[0|0|1|2]
REACCION $C+$A=[$C|$B]+[$C|$D|vacio] [0.5~20] max=[0|1|0]
REACCION $B+$C=[$B|$A|vacio]+[$D|$B] [0.5~12]
REACCION $D+$B=[$C|$D]+[$A|vacio|$D] [0.5~12]
%50 REACCION $A+vacio=$A+[$A|$D|$B] [0.3~4] max=1
CADA [8~20] HAZ PINTA [$A|$B|$C|$D] circulo rnd(10,90) rnd(10,90) [3~9])G"},

    // ================================================================ SUEÑOS: lo que pasa cuando duerme
    {"caleidoscopio", SUENO, "mudacolor,remolino", R"G(!paleta [neon|vivo|pastel]
ESPEJO xy
GRAVEDAD [cero|centro|fuera]
CIELO $7 $8 $9
$A=&nom
$B=&nom
ELEMENTO $A gas d=10 c=$6,$1,$2,$7 vida=[2~6] luz=[2~6]
ELEMENTO $B gas d=10 c=$6,$3,$4,$7 vida=[2~6] luz=[2~6]
EMISOR $A 50+40*sin(t*[0.2~1.1]) 50+40*cos(t*[0.2~1.1]) ritmo=[120~240] ancho=[2~10] abre=[0~60]
EMISOR $B 50+35*cos(t*[0.3~1.3]) 50+35*sin(t*[0.3~1.3]) ritmo=[120~240] ancho=[2~10] abre=[0~60])G"},
    {"laton", SUENO, "remolino,mudacolor", R"G(!paleta [neon|noche|pastel]
GRAVEDAD cero
CIELO $7 $8 $7
$A=&nom
ELEMENTO $A gas d=10 c=$6,$1,$2,$7 vida=[1~3] luz=3
$C=[1~4]
$D=[3~8]
CADA 0.12 HAZ REPITE 12 HAZ PINTA $A circulo 50+[24~36]*sin(t*$C*0.4+i*0.52) 50+[24~40]*sin(t*$D*0.2+i*0.52*$C) [1~3] sobre=vacio)G"},
    {"pecescielo", SUENO, "globos,flota", R"G(!paleta [pastel|ocaso]
CIELO $7 $8 $9
GRAVEDAD abajo fuerza=0.3
CRIATURA pez [10~24] libre c=$1,$6 tam=[1~2]
CRIATURA ballena [1~2] libre forma="..###..|#.####.|######@|#.####.|..###.." c=$2,$6 vel=4 inercia=96 tam=[2~4]
%60 CRIATURA medusa [3~8] libre
PINTA nube manchas [4~9] 6 0 50 100 100
%50 *[2~4] PINTA madera arbol [10~90] [20~40])G"},
    {"letras", SUENO, "derrite,remolino", R"G(!paleta [papel|noche]
CIELO $7 $8 $9
&granos
CADA [0.6~1.4] HAZ PINTA [g1|g2|g3] texto "[A|M|S|O|N|T|R|E|?|J|Q]" rnd(8,92) rnd(6,30) rnd(8,20)
CADA [0.9~1.6] HAZ PINTA [g1|g2|g3] texto "[I|L|U|V|A|X|Ñ|G]" rnd(8,92) rnd(6,30) rnd(8,20)
CUANDO vacio<62 HAZ GRAVEDAD arriba ; TRAS 2 HAZ GRAVEDAD abajo ; BORDE abierto ; TRAS 6 HAZ BORDE cerrado)G"},
    {"gigante", SUENO, "parpadeo,flota", R"G(!paleta [noche|ocaso|pastel]
CIELO $7 $8 $9 estrellas=60
LUZ [40~80]
$A=&nom
$B=&nom
CRIATURA $A 1 libre forma=&cuerpo c=$1,$6 tam=[6~8] vel=3 inercia=96 luz=3
CRIATURA $B [20~50] libre forma=&cuerpo c=$2,$5 tam=0.6 vel=10 inercia=84 caos=14 junta=30 grupo=10
PINTA tierra terreno 92 5
REPITE [5~9] HAZ PINTA tierra rect i*13 rnd(82,90) i*13+rnd(4,8) 100)G"},
    {"invertido", SUENO, "lluvia,flota", R"G(!paleta [ocaso|noche]
CIELO $7 $8 $9
$C=&nom
ELEMENTO tiza solido c=$1,$1+
ELEMENTO tizb solido c=$2,$2+
REPITE [6~9] HAZ PINTA tiza rect i*13 0 i*13+rnd(5,10) rnd(12,44)
REPITE [6~9] HAZ PINTA tizb rect i*13+4 rnd(58,88) i*13+rnd(9,14) 100
CRIATURA persona [4~8]
CRIATURA globo [4~9] c=$3,$6
CADA [8~14] HAZ GRAVEDAD arriba ; TRAS [4~7] HAZ GRAVEDAD abajo
ELEMENTO $C polvo d=30 cae=1 espesa=40 c=$5,$5+ vida=4
EMISOR $C 50 50 ritmo=40 ancho=100 abre=60)G"},
    {"figuras", SUENO, "remolino,destellos", R"G(!paleta [noche|abismo|neon]
CIELO $7 $8 $7
GRAVEDAD cero
$A=&nom
ELEMENTO estela solido blando c=$6,$1,$2,$7 vida=[1~4] luz=2
CRIATURA $A [160~280] libre punto c=$5+,$6 vel=[18~30] inercia=[78~88] deja=estela
FIGURA $A "&silueta"
CADA [7~12] HAZ FIGURA $A "&silueta"
TRAS 4 HAZ CADA [9~14] HAZ FIGURA $A "&silueta"
TRAS 6 HAZ CADA [17~23] HAZ FIGURA $A texto "[$N|AQUÍ|YO|TÚ|...|ZZZ]" 50 50 24)G"},
    {"marea", SUENO, "oleaje,luciernagas", R"G(!paleta [abismo|noche|ocaso]
CIELO $7 $8 $9 estrellas=[60~120]
LUZ [16~40]
$A=&nom
$B=&nom
ELEMENTO $A liquido d=50 fluye=5 c=$1-,$1 brilla=4
PINTA $A rect 0 [70~82] 100 100
ELEMENTO luna solido c=$5+,$6 luz=6
PINTA luna circulo [20~80] [18~30] [6~12]
EMISOR $A [10~90] 0 ritmo=[10~40] ancho=60
CRIATURA $B [2~5] nada forma=&cuerpo c=$2,$6 vel=5 inercia=94 luz=4 tam=1.6 en=$A
CADA [9~14] HAZ VIENTO [60|-60] -20 ; TRAS 2 HAZ VIENTO no)G"},
    {"escaleras", SUENO, "compuerta,remolino", R"G(!paleta [papel|pastel|ocaso]
CIELO $7 $7 $8
$A=[5~9]
&pinceles
PINTA t1 formula "mod(floor(x*$A+floor(y*$A)*[1|2]),[3~5])-1.5"
PINTA t2 formula "mod(floor(x*$A-floor(y*$A)),[3~5])-1.5"
PINTA vacio formula "mod(floor(y*$A),2)-0.5" sobre=[t1|t2]
CRIATURA persona [8~18] c=$3,$6
CADA [6~12] HAZ GRAVEDAD [arriba|izquierda|derecha] ; TRAS [3~5] HAZ GRAVEDAD abajo)G"},
};
constexpr int N_MUNDOS = sizeof MUNDOS / sizeof MUNDOS[0];

}  // namespace demiurgo
