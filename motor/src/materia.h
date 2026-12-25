// Demiurgo · materia.h — biblioteca de materias, seres y formas.
//
// Está escrita en el propio lenguaje Génesis. Cuando la IA nombra "agua" sin
// definirla, el agua ya sabe fluir, congelarse, evaporarse y apagar el fuego: con
// una línea corta nace una escena entera, que es lo que permite ir en tiempo real.
// Lo que una materia puede llegar a ser (agua -> vapor) no ocupa sitio hasta que
// ocurre de verdad.
#pragma once

namespace demiurgo {

struct Naturaleza {
  const char* nombre;
  const char* leyes;
};

static const Naturaleza MATERIAS[] = {
    // --- agua en todas sus formas
    {"agua", "liquido d=50 c=#1450a6,#2474cc fluye=6 brilla=3 frio=0>hielo calor=100>vapor"},
    {"hielo", "solido c=#9fd4f0,#e4f7ff brilla=2 calor=2>agua"},
    {"nieve", "polvo d=22 cae=1 espesa=35 resbala=22 c=#cfe0f2,#ffffff calor=4>agua"},
    {"vapor", "gas d=4 c=#e8f0f6,#a9bac9 vida=7>agua"},
    {"nube", "gas d=9 c=#c3cedb,#ffffff"},
    {"niebla", "gas d=10 c=#8fa0b0,#b9c6d2 vida=20"},
    {"burbuja", "gas d=2 c=#bfe9ff,#6db7e8 vida=9"},
    // --- suelo
    {"arena", "polvo d=80 c=#b58f55,#ecd08f resbala=80"},
    {"tierra", "polvo d=85 c=#38261a,#6d4a2d resbala=8"},
    {"barro", "liquido d=75 c=#33231a,#5a3e29 fluye=1 espesa=93 calor=70>tierra"},
    {"grava", "polvo d=88 c=#54545c,#8d8d96 resbala=30"},
    {"piedra", "solido c=#3f404b,#75757f calor=1120>lava"},
    {"roca", "solido c=#2f2b33,#5d5560 calor=1250>lava"},
    {"obsidiana", "solido c=#120d1c,#3a2d52 brilla=2"},
    {"metal", "solido c=#6f7a88,#b4c0cc brilla=1"},
    {"oro", "polvo d=95 c=#b87a10,#ffe27a brilla=5 resbala=70"},
    {"cristal", "solido c=#4fc4d9,#d9fbff brilla=6"},
    {"ladrillo", "solido c=#7a3324,#b05338"},
    {"marmol", "solido c=#cfcbc2,#fbf9f4"},
    {"sal", "polvo d=70 c=#dcdce4,#ffffff resbala=75"},
    {"ceniza", "polvo d=18 cae=1 espesa=25 resbala=45 c=#4a4748,#8b8686"},
    // --- fuego
    {"fuego", "gas d=2 c=#fff6c8,#ffb52a,#f0500a,#5c0d02 vida=0.75>humo luz=8 temp=820"},
    {"humo", "gas d=5 c=#6a6a70,#2c2c31 vida=4.5"},
    {"brasa", "solido c=#ffc25a,#f25a12,#8c1c06,#2b1510 vida=6>ceniza luz=4 temp=480"},
    {"lava", "liquido d=90 c=#ff3a00,#ffce3a fluye=2 espesa=60 luz=7 brilla=3 temp=1200 frio=620>piedra"},
    {"chispa", "polvo d=30 cae=2 c=#ffffff,#ffd76a,#ff7a1a,#4a1200 vida=0.9 luz=7"},
    {"plasma", "gas d=8 c=#ffffff,#c77dff,#5a1ad6,#12063a vida=1.4 luz=9"},
    {"polvora", "polvo d=60 c=#2a2a2e,#4d4d55 resbala=70"},
    // --- lo vivo
    {"madera", "solido c=#4d2e17,#86582f"},
    {"planta", "solido blando c=#1c5a22,#5cb338"},
    {"hojas", "solido blando c=#14501f,#3f9a35"},
    {"hierba", "solido blando c=#2a7a24,#8fd14a"},
    {"flor", "solido blando c=#ff4f8b,#ffd1e3,#ffe24a,#c65bff"},
    {"semilla", "polvo d=45 c=#8a6a35,#c9a45c resbala=60"},
    {"musgo", "solido c=#33551f,#6b8f2e"},
    {"alga", "solido blando c=#0f5a45,#36b06a"},
    {"coral", "solido c=#ff5d6c,#ffb08a,#c84fd8"},
    // --- otros
    {"aceite", "liquido d=38 c=#3b2f12,#8a6c1e fluye=4 espesa=15 brilla=2"},
    {"miel", "liquido d=62 c=#c26a00,#ffc53d fluye=1 espesa=80 brilla=1"},
    {"acido", "liquido d=52 c=#5bd61a,#d6ff5c fluye=5 brilla=3 luz=2"},
    {"mercurio", "liquido d=98 c=#8f98a5,#eef3f8 fluye=7 brilla=3"},
    {"neurona", "solido c=#ffffff,#59e0ff,#2458d6,#141a3c pulso=8 luz=6"},
    {"confeti", "polvo d=12 cae=1 espesa=45 resbala=30 c=#ff3d6e,#ffd23f,#37d3ff,#8cf25c"},
};
constexpr int N_MATERIAS = sizeof(MATERIAS) / sizeof(MATERIAS[0]);

// Lo que ocurre cuando se tocan, si la IA no dice otra cosa.
static const char* const NATURALES[] = {
    "agua+lava=vapor+piedra 45",      "agua+fuego=agua+vapor 60",       "agua+brasa=vapor+ceniza 25",
    "agua+chispa=agua+vapor 40",      "agua+sal=agua+vacio 3",          "agua+plasma=vapor+vacio 30",
    "fuego+madera=fuego+brasa 7",     "fuego+planta=fuego+fuego 16",    "fuego+hojas=fuego+fuego 22",
    "fuego+hierba=fuego+fuego 25",    "fuego+flor=fuego+fuego 20",      "fuego+musgo=fuego+fuego 8",
    "fuego+semilla=fuego+ceniza 10",  "fuego+aceite=fuego+fuego 30",    "fuego+polvora=fuego+fuego 100",
    "fuego+nieve=vacio+agua 25",      "fuego+hielo=vacio+agua 8",       "fuego+confeti=fuego+fuego 12",
    "lava+madera=lava+fuego 14",      "lava+planta=lava+fuego 30",      "lava+hojas=lava+fuego 35",
    "lava+hierba=lava+fuego 35",      "lava+aceite=lava+fuego 40",      "lava+polvora=lava+fuego 100",
    "lava+nieve=lava+vapor 45",       "lava+hielo=lava+vapor 18",       "lava+arena=lava+cristal 0.1",
    "brasa+vacio=brasa+fuego 3.5",    "brasa+madera=brasa+brasa 0.7",   "brasa+hojas=brasa+fuego 12",
    "brasa+planta=brasa+fuego 7",     "chispa+polvora=chispa+fuego 100","chispa+aceite=chispa+fuego 40",
    "chispa+hojas=chispa+fuego 10",   "planta+agua=planta+planta 0.5 max=1",
    "semilla+tierra=planta+tierra 1.5", "semilla+barro=planta+barro 4",
    "alga+agua=alga+alga 0.7 max=1 dir=arriba", "coral+agua=coral+coral 0.15 max=1",
    "musgo+piedra=musgo+musgo 0.04",  "musgo+roca=musgo+musgo 0.04",    "vapor+hielo=agua+hielo 10",
    "burbuja+vacio=vacio+vacio 60",   "acido+piedra=vacio+vacio 1.5",   "acido+roca=vacio+vacio 1.5",
    "acido+metal=vacio+vacio 3",      "acido+madera=vacio+humo 6",      "acido+tierra=vacio+vacio 4",
    "acido+arena=vacio+vacio 4",      "acido+planta=vacio+humo 10",     "acido+hojas=vacio+humo 10",
    "acido+hielo=acido+agua 5",       "acido+ladrillo=vacio+vacio 2",
};

// Seres con las costumbres que su nombre promete.
static const Naturaleza SERES[] = {
    {"pez", "nada forma=pez c=#ff7a1a,#fff0d4 vel=13 inercia=86 caos=9 ve=17 junta=30 grupo=9"},
    {"tiburon", "nada forma=tiburon c=#5c6b7a,#c9d4de vel=16 inercia=93 caos=3 ve=30 caza=pez"},
    {"medusa", "nada forma=medusa c=#e79bff,#8a5cff vel=5 inercia=90 caos=8 luz=3"},
    {"pajaro", "vuela forma=pajaro c=#1d222e,#59627a vel=26 inercia=90 caos=9 ve=20 junta=45 grupo=9"},
    {"murcielago", "vuela forma=pajaro c=#2b1f33,#6a4c7a vel=24 inercia=80 caos=25 ve=12"},
    {"mariposa", "vuela forma=mariposa c=#ff9a3c,#2a1a10 vel=11 inercia=72 caos=28 busca=flor"},
    {"abeja", "vuela forma=abeja c=#ffcf33,#ffffff vel=17 inercia=74 caos=30 busca=flor"},
    {"luciernaga", "vuela forma=punto c=#eaff7a vel=5 inercia=86 caos=16 luz=7"},
    {"hormiga", "anda forma=hormiga c=#241815,#4d3025 vel=9 caos=4"},
    {"persona", "anda forma=persona c=#2f55a4,#f0c9a4 vel=8 caos=3 evita=agua"},
    {"oveja", "anda forma=oveja c=#f3f1ea,#3a3332 vel=5 caos=6 grupo=12 evita=agua"},
    {"gato", "anda forma=gato c=#e08a3c,#fff0dc vel=13 caos=10 evita=agua"},
    {"cangrejo", "anda forma=cangrejo c=#ff5a36,#ffb08a vel=7 caos=8 en=agua"},
    {"arana", "anda forma=arana c=#1a1418,#8c2030 vel=10 caos=8"},
    {"gusano", "anda forma=gusano c=#e88c8c,#b05a62 vel=5 caos=3 come=tierra"},
    {"nave", "vuela forma=nave c=#d5deec,#ff7a2a vel=24 inercia=95 caos=4 luz=2"},
    {"celula", "libre forma=celula c=#5fe0a8,#1f7a68 vel=5 inercia=85 caos=8 grupo=-10"},
    {"fantasma", "libre forma=fantasma c=#e6ecff,#8fa0ff vel=6 inercia=90 caos=6 luz=3"},
    {"globo", "libre forma=globo c=#ff4060,#ffffff vel=6 inercia=90 caos=4"},
    {"corazon", "libre forma=corazon c=#ff3355,#ffb3c0 vel=6 caos=6"},
    {"estrella", "libre forma=estrella c=#ffe14d,#ffffff vel=5 caos=4 luz=6"},
};

// Cuerpos vistos hacia la derecha. # color 1, + color 2, * blanco, @ oscuro.
static const Naturaleza FORMAS[] = {
    {"punto", "#"},
    {"bola", ".#.|###|.#."},
    {"rombo", "..#..|.###.|##+##|.###.|..#.."},
    {"pez", "...##...|#.#####.|##++##@#|#.#####.|...##..."},
    {"tiburon", ".....##....|#...######.|.########@#|#....++++.."},
    {"medusa", "#.#.##..|.#.#####|#.+.++##|.#.#####|#.#.##.."},
    {"pajaro", "..#....|..##...|.####++|..##...|..#...."},
    {"mariposa", "##..##.|.#####.|..++++.|.#####.|##..##."},
    {"abeja", ".**..|#@#@#|.#@#."},
    {"hormiga", "##.#.##|.#####.|#.#.#.#"},
    {"persona", ".++.|.++.|####|.##.|.##.|#..#"},
    {"oveja", ".####..|######+|#####++|.####..|.+..+.."},
    {"gato", "#....#.#|#....###|#####+#+|.#####..|.#...#.."},
    {"cangrejo", "#.....#|#.###.#|.#@#@#.|.#####.|#.#.#.#"},
    {"arana", "#.#.#.#|.#####.|#.#+#.#|#.#.#.#"},
    {"gusano", "########+"},
    {"nave", "##.....|.###...|+######|.###...|##....."},
    {"celula", ".###.|#+++#|#+@+#|#+++#|.###."},
    {"fantasma", ".####.|#@#@##|######|######|#.##.#"},
    {"globo", ".###.|#*###|#####|.###.|..#..|..+.."},
    {"corazon", ".##.##.|#######|.#####.|..###..|...#..."},
    {"estrella", "...#...|...#...|.#####.|..###..|.##.##."},
    {"flecha", "#....|###..|#####|###..|#...."},
};

static const Naturaleza COLORES[] = {
    {"negro", "000000"},   {"blanco", "ffffff"},   {"rojo", "f03030"},    {"verde", "35c24a"},  {"azul", "2f6fe8"},
    {"amarillo", "ffdc3a"}, {"naranja", "ff8a24"},  {"morado", "8a3fe0"},  {"violeta", "b06cff"}, {"rosa", "ff7ab8"},
    {"gris", "80868f"},     {"celeste", "7ccbff"},  {"turquesa", "2ed6c4"}, {"marron", "7a4a26"}, {"dorado", "f5b82e"},
};

}  // namespace demiurgo
