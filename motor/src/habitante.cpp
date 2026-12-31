// Demiurgo · habitante.cpp — alguien que vive en la pantalla.
//
// Nadie le dice qué hacer. Tiene estados que suben y bajan solos (aburrimiento, soledad, cansancio,
// rabia, miedo), y cada vez que se queda sin nada entre manos escoge lo que más le tira en ese
// momento. Puede imaginarse un mundo entero (gramatica.cpp) y ponerse a hacerlo: un sitio donde vivir,
// un minimundo, un cuadro a la manera de alguien, un experimento, un sueño. Puede cambiarle las leyes,
// dibujar encima, escribir en su propio alfabeto, levantar casas donde hay suelo, y acabar con todo de
// veintitantas maneras. Puede esconderse, cambiar de cuerpo, o irse, y entonces el mundo sigue sin él.
//
// Nada de lo que hace está dibujado en ningún sitio, y nada lo hace dos veces igual:
//   - su gusto nace al azar, es distinto en cada placa y se cansa de lo que repite,
//   - aprende qué le sale bien (si el mundo se mueve y se mezcla) y lo que cree que te gusta a ti: de lo
//     que cuidas y de lo que rompes. Te hace más caso cuanto más confía en ti,
//   - se acuerda de los últimos mundos para no volver a ellos, y pasa por épocas, como los pintores.
//
// El dedo no le da órdenes. En el aire suelta oro, que recoge y usa, y si dibujas algo se lo guarda para
// hacer algo con ello. Sobre la materia, la desmorona. Y a él se le puede acariciar, asustar o buscar.
#include "motor.h"

namespace demiurgo {

constexpr float DT = 1.0f / TPS;
constexpr float DIA = 300;  // segundos
// Lo que hace un mundo cuando no hay nadie, y lo que él llama cambiarle las leyes o dibujar
static const char SOLO[] = "lluvia,brota,crece,niebla,rebano,siembra,goteras,esporas,petalos,ventisca,luciernagas,hojarasca,enjambre,granizo,derrama,sevan,"
                           "tormenta,eclipse,aurora,meteoros,oleaje,temblor,amanece,anochece,deshielo,hiela,erupcion,arcoiris,apagon,mutante,estacion";
static const char LEYES[] = "mutante,guerra,automata,derrite,desmorona,sevuela,anade,late,crece,remolino,calienta,hiela,flota,mudacolor,ruleta,espejo,estacion";
static const char TRAZOS[] = "garabato,parte,serpiente,columnas,cristales,telarana,rastrillo,portal,vigila,arcoiris,poda";
static const char CALMA[] = "aurora,petalos,esporas,luciernagas,espejo,globos,niebla,mudacolor,late";

static const char* const MAT[] = {"piedra", "ladrillo", "madera", "marmol", "metal", "musgo", "", "dorado"};  // la 6 es la suya
enum : u8 { MIA = 6, DORADO = 7, N_MAT = 8, N_CUERPO = 6, N_TECHO = 6 };
enum : u8 { RECTO, ESCALON, AFILADO, GEMELAS, ARCO, REDONDO };
enum : u8 { PLANO, PICO, ALMENAS, CUPULA, AGUJA, FARO };
enum : u8 { MACIZO, PUERTA, VENTANAS, REJA };
// Rasgos: 0 alto, 1 ancho, 2 ventanas, 3..8 cuerpo, 9..14 tejado, 15..22 materia
static_assert(N_RASGO == 3 + N_CUERPO + N_TECHO + N_MAT, "los rasgos no cuadran");

static float suaviza(float v) { return v * v * (3 - 2 * v); }
static u8 a255(float v) { return (u8)entre(v * 255 + 0.5f, 0.0f, 255.0f); }
static i8 a127(float v) { return (i8)entre(v * 42, -127.0f, 127.0f); }

// ---------------------------------------------------------------- lo que dice
enum Motivo : u8 {
  D_SOY, D_VUELVO, D_ALTO, D_ANCHO, D_LUZ, D_MIA, D_BIEN, D_MAL, D_FUERA, D_RABIA, D_AY, D_MIEDO, D_CARICIA, D_REGALO, D_SOLO, D_TU, D_SUENO,
  D_BUENAS, D_LLUVIA, D_PLANTA, D_VIDA, D_JUEGO, D_MUNDO, D_NUEVO, D_ARREGLO, D_ORO, D_GUSTA, D_FUEGO, D_HUECO,
  D_GESTO, D_LEY, D_DIBUJO, D_LETRAS, D_TUYO, D_TRAZO, D_INTERESA, D_SOSO, D_ME_VOY, D_REGRESO, D_LLAMADO, D_DESTROZO,
  D_ESCONDE, D_FRIO, D_TEMPLADO, D_CALIENTE, D_PILLADO, D_GANO, D_MUDA, D_MUDADO, D_SONANDO, D_SONE, D_APAGAS, D_ENCIENDES, D_PESA, D_DIA, D_TARDE, D_PIENSA,
  D_E_COLOR, D_E_NOCHE, D_E_CLASE, D_E_ESPEJO, D_E_MANIA, D_E_LETRAS, D_E_FIN, D_VISITA, N_MOTIVO
};
// Una por línea, con huecos: es la misma gramática con la que inventa los mundos.
static const char* const FRASES[N_MOTIVO] = {
    "Hola. Soy $N.\nMe llamo $N.\nSoy $N. Creo.",
    "Sigo aquí. Soy $N.\nMe acuerdo de ti.\nYa estoy.\n&saludo. Soy $N, el de siempre.",
    "Quiero algo alto.\nMás arriba.\nHasta el cielo.",
    "Que quepa todo.\nAlgo grande.\nCon sitio.",
    "Con luz dentro.\nQue se vea de noche.",
    "Ya está.\nEsta es mía.\nMirad.",
    "Me gusta.\nEsta sí.\nNo está mal.",
    "Qué fea.\nNo era esto.\nNo me convence.",
    "Fuera.\nYa no la quiero.\nOtra cosa.",
    "¡Todo fuera!\n¡Basta!\n¡Pues la rompo yo!",
    "¡Eh!\n¡Eso era mío!\n¡Para!\n¿Por qué?",
    "¡Ah!\n¡No!\n¿Qué ha sido?",
    "Mmm.\nOtra vez.\nAsí.\nAhí, ahí.",
    "¿Es para mí?\n¡Oro!\n¿Y esto?",
    "¿Hay alguien?\nTe oigo respirar.\nSé que estás.\nHola, gigante.\n¿Sigues ahí?\nToc, toc.\n¿Me ves?",
    "Ahí estás.\nHola otra vez.\nTe veo.",
    "Qué sueño.\nUn rato.\nZzz.",
    "Buenas.\n¿Cuánto he dormido?\nA ver...",
    "Que llueva.\nAgua.\nHace falta agua.",
    "Aquí, un árbol.\nVerde.\nQue crezca.",
    "Compañía.\nVivid aquí.\nVenid.",
    "¡Yuju!\nPorque sí.\nMira esto.",
    "Me aburre todo esto.\nBasta de [esto|$P].\nEsto ya está [visto|dicho|vivido].\nHay que [acabar|borrar|soltar].\nAdiós, [mundo|sitio|$P].\n"
    "[Bonito|Raro|Largo] mientras duró.\nTengo otra cosa en la cabeza.",
    "Aquí sí.\nUn sitio nuevo.\nA ver qué sale.\n[Nadie|Yo no] había estado aquí.",
    "La arreglo.\nComo estaba.",
    "Con tu oro.\nEsto me lo diste tú.",
    "Esta te gustará.\nPara ti.\nComo las que te gustan.",
    "¡Fuego!\n¡Se quema!",
    "No cabe nada más.\nHay que hacer sitio.",
    // gesto, ley, dibujo, letras, tuyo, trazo
    "¿Y si...?\nLe falta [algo|ruido|peligro|un poco de todo].\nA ver qué pasa.\n[Muévete|Despierta], $P.\nVoy a tocar esto.\nEsto está muy quieto.\n"
    "Un poco más de [ruido|vida|orden|nada].\nNo sé estarme quieto.\n[Perdona|Lo siento|Con permiso], $P.\nA que no te esperas esto.\nTengo [una idea|media idea|dos ideas].\n"
    "Esto pide [algo|guerra|calma|agua].\nQue pase algo.\nAhora verás.\n¿Qué hace esto?\nTú mira.",
    "¿Y si $P [cayera|volara|comiera|hirviera|despertara]?\nCambio las reglas.\nQue $P no se fíe de $Q.\nEn mi mundo, [arriba|lento|todo] es otra cosa.\nUn experimento.\nLa ley de hoy: [ninguna|al revés|más]."
    "\nNo sé qué hará esto.\nQuito una ley. A ver cuál era.\n[Hoy|Desde ahora] $P [manda|obedece|está vivo|es otra cosa].\n"
    "A $P le vendría bien [moverse|caerse|un susto|crecer].\nEsto no está permitido.\nSi sale mal, lo borro.\nLas cosas no tienen por qué [caer|durar|parecerse].",
    "Aquí falta un trazo.\nMano alzada.\nEsto lo tapo.\nSigo la línea y ya veré.\nMe sale solo.\nNo mires todavía.\nUna línea, y ya.\nCon la izquierda.",
    "Lo dejo escrito.\nToma nota.\nEn mi idioma.",
    "Esto lo has dibujado tú.\nTu trazo, a mi manera.\nTe he copiado.\nMira en qué ha acabado lo tuyo.",
    "Eso me lo guardo.\n¿Qué has dibujado?\nBonita línea.\nMe la quedo.",
    // interesa, soso
    "¡Oh!\nEso no lo esperaba.\nVaya, vaya.\n[Más|Otra vez].\nLo apunto.\nMira, mira.\nEsto me lo quedo.\n¡Funciona!\nQué [raro|bonito|bruto].",
    "Bah.\nNada.\nEsperaba más.\n$P no quiere.\nEn mi cabeza era mejor.\nCreo que no ha pasado nada.\nLo decía de broma.",
    // se va, vuelve, llamado, destrozo
    "Me voy un rato.\nAhora vuelvo.\nNo toques nada.\nTengo [sitio|cosas|gente] que ver.\nNecesito aire.\nSeguid sin mí.\nHoy no [estoy|soy|puedo].\nHasta [luego|otra|nunca. Es broma].",
    "He vuelto.\n¿Me echabas de menos?\nVengo de [lejos|al lado|un sitio sin ruido|donde nada cae].\n¿Qué ha pasado aquí?\nHe visto [un mar sin fondo|cosas|otra pantalla|a nadie].\nEsto ha crecido.\nYa.",
    "¿Llamabas?\nVale, vale. Ya voy.\n¿Qué pasa?\nTe he oído.",
    "¿Quién ha sido?\nTe dejo solo un rato y...\n¿Has sido tú?",
    // escondite: esconde, frío, templado, caliente, pillado, gano
    "¿A que no me encuentras?\nCuenta hasta diez.\nMe escondo.",
    "Frío, frío.\nAhí no.\nNi cerca.",
    "Templado.\nPor ahí, por ahí.\nMmm...",
    "¡Caliente!\n¡Uy!\nCasi, casi.",
    "¡Me has pillado!\n¡Tramposo!\n¡Otra, otra!",
    "¡Estaba aquí!\nHe ganado.\nTe has rendido.",
    // cambia de cuerpo
    "Me aprieta este cuerpo.\nMe canso de ser [redondo|así|yo].\nHoy quiero ser otro.\nMira.",
    "Mejor.\n¿Qué tal?\nTodavía soy $N.\nAhora sí.",
    // sueños
    "Mmm... [peces|escaleras|agua|no, eso no|la puerta]...\nZzz... [suelta|corre|mira|vuela]...\n...[siete|azul|más|otra vez]...",
    "He soñado [algo|contigo|que volaba|que no había suelo|con $P].\nEra un sueño.\nQué cosa más rara.\n¿Eso lo has visto tú también?",
    // la luz de la habitación
    "¿Quién ha apagado?\nQué oscuro.\nAh, de noche.",
    "¡Luz!\nAy, mis ojos.\nBuenos días, supongo.",
    // demasiadas cosas a la vez
    "Me pesa todo.\nVoy como en sueños.\n[Demasiado|Demasiadas cosas] a la vez.\nAligero.\nEsto no hay quien lo mueva.",
    // y la hora
    "Buenos días.\nHas madrugado.\n¿Ya es de día ahí fuera?",
    "¿Qué haces despierto?\nEs tardísimo.\nYo tampoco duermo.",
    // en voz alta
    "¿Hasta dónde llega esto?\n¿Tú duermes?\nHay $P por todas partes.\nMe caben [tres|mil|muy pocas] cosas.\n¿Quién enciende las estrellas?\nHoy todo me suena a [agua|azul|martes|hierro].\n"
    "A veces no sé si estoy.\n¿Eso de ahí fuera es grande?\nTodo cae. Me gusta.\nUn día haré [algo enorme|un mar|silencio|a alguien].\nEl [borde|cristal|negro] no se acaba.\nMe lo sé de memoria, pero cambia.",
    // épocas
    "Solo quiero este color.\nEmpieza mi época de un solo color.\nTodo del mismo color. Ya verás.",
    "Me ha dado por la noche.\nSin luz se ve mejor.",
    "He encontrado lo mío.\nVoy a hacer muchos de estos.",
    "Todo dos veces.\nAhora lo veo en espejo.",
    "No puedo parar de hacer esto.\nTengo una manía nueva.",
    "Tengo cosas que decir.\nVoy a escribirlo todo.",
    "Se me ha pasado.\nYa no me hace falta.\nEso era antes.",
    // de visita en un mundo que no es suyo
    "¿Se puede?\n¿Dónde estoy?\nVengo de visita.\nAquí [no había estado|hay algo distinto].\nHuy, qué sitio.\nPaso a mirar.\n¿Y esto?\nHay $P por todas partes.",
};

void Motor::habla(int motivo, float dura) {
  Habitante& a = hab;
  const bool grita = motivo == D_AY || motivo == D_MIEDO || motivo == D_RABIA || motivo == D_PILLADO;
  if (a.fuera || a.vozT > (grita && a.grito <= 0 ? 99.0f : 0.8f)) return;
  if (grita) a.grito = 2.5f;
  di(FRASES[motivo], dura);
}

// ---------------------------------------------------------------- nacer y recordar
void Motor::naceHabitante() {
  Recuerdos& r = hab.r;
  pon(&r, 0, sizeof r);
  r.version = VERSION_RECUERDOS;
  static const char SILABAS[] = "umolinakiruteposavemidalorezuneba";
  int n = 0;
  for (int k = 2 + azar.hasta(2); k--;) {
    const int s = azar.hasta((sizeof SILABAS - 1) / 2) * 2;
    r.nombre[n++] = SILABAS[s], r.nombre[n++] = SILABAS[s + 1];
  }
  r.nombre[0] = (char)(r.nombre[0] - 32);
  for (u8& q : r.caracter) q = (u8)(50 + azar.hasta(180));
  r.tono = (u8)azar.hasta(256);
  r.confianza = 70;
  for (i8& q : r.propio) q = (i8)(azar.hasta(85) - 42);
  creceHabitante();
}
// Lo que tiene desde la versión 2
void Motor::creceHabitante() {
  Recuerdos& r = hab.r;
  r.version = VERSION_RECUERDOS;
  for (i8& q : r.clase) q = (i8)(azar.hasta(61) - 30);
  for (i8& q : r.gustoNuevo) q = (i8)(azar.hasta(31) - 15);
  cambiaCuerpo();
}
// Su cuerpo cabe en seis números. A veces cambia un poco y a veces del todo.
void Motor::cambiaCuerpo() {
  u8* f = hab.r.forma;
  const bool otro = !f[O_OJOS] || azar.hasta(3) == 0;
  for (int k = 0; k < N_FORMA; k++) {
    if (!otro && azar.hasta(3)) continue;
    const int v = azar.hasta(256);
    switch (k) {
      case O_LOBULOS: f[k] = (u8)(v < 70 ? 0 : 2 + v % 7); break;
      case O_OJOS: f[k] = (u8)(v < 40 ? 1 : v < 215 ? 2 : v < 245 ? 3 : 4); break;
      case O_ADORNO: f[k] = (u8)(v < 90 ? 0 : 1 + v % 5); break;
      default: f[k] = (u8)v;
    }
  }
}

void Motor::habita(bool invitado) {
  Habitante& a = hab;
  const Recuerdos r = a.r;
  const float zumo = a.oro;
  a.vivo = false;
  pon(&a, 0, sizeof a);
  a.r = r;
  a.oro = zumo;
  const bool nuevo = a.r.version != VERSION_RECUERDOS;
  if (nuevo) naceHabitante();
  a.x = a.tx = w * 0.5f, a.y = -20, a.ty = h * 0.35f;
  a.mx = w * 0.5f, a.my = h * 0.5f;
  a.zoom = a.zoomMeta = 1;
  a.invitado = invitado;
  a.confianza = a.r.confianza / 255.0f;
  for (int k = 0; k < N_RASGO; k++) a.propio[k] = a.r.propio[k] / 42.0f, a.tuyo[k] = a.r.tuyo[k] / 42.0f;
  for (int k = 0; k < N_PROYECTO; k++) a.gusto[k] = (k < N_VIEJOS ? a.r.gusto[k] : a.r.gustoNuevo[k - N_VIEJOS]) / 42.0f;
  a.aburre = 0.5f, a.animo = 0.6f, a.solo = 0.2f;
  a.proyecto = P_NADA;
  a.ultimo = P_NADA;
  a.espera = 2.5f;
  a.dia = 0.18f;
  a.lado = mayor(3, w / 80);
  a.toco = -1;
  a.regaloX = -1;
  for (int k = 0; k < 3; k++)
    for (int c = 0; c < 3; c++) a.cielo[k][c] = (u8)entre(cieloMeta[k][c], 0.0f, 255.0f);
  a.estrellas = (u8)entre(nEstrellas, 0, 120);
  a.claro = ambienteMeta;
  a.antojo = a.antojoGesto = a.gesto = -1;
  a.salaAntes = sala;
  a.dura = 400;
  a.vuelve = azar.rango(50, 300);
  a.visible = a.visibleMeta = 1;
  // Si ya hay algo hecho, esta es su casa. Si no hay nada, empezará por imaginarse dónde está.
  int lleno = 0;
  for (int k = 0; k < 400; k++) lleno += g[idx(azar.hasta(w), azar.hasta(h))] > 15;
  a.clase = (u8)(lleno > 12 && !invitado ? CASA : N_CLASES);
  a.conDia = lleno > 12 && !invitado;
  if (!invitado) dedoModo = D_NADA;
  a.saluda = nuevo ? 1 : 2;
  a.vivo = true;  // lo último: el otro núcleo está pintando
}

const Recuerdos& Motor::recuerdos() {
  Habitante& a = hab;
  if (a.vivo) {
    a.r.confianza = a255(a.confianza);
    for (int k = 0; k < N_RASGO; k++) a.r.propio[k] = a127(a.propio[k]), a.r.tuyo[k] = a127(a.tuyo[k]);
    for (int k = 0; k < N_PROYECTO; k++) (k < N_VIEJOS ? a.r.gusto[k] : a.r.gustoNuevo[k - N_VIEJOS]) = a127(a.gusto[k]);
  }
  return a.r;
}
bool Motor::recuerda(const void* r, int n) {
  const u8 v = n > 0 ? *(const u8*)r : 0;
  if (n != (v == 1 ? RECUERDOS_1 : v == VERSION_RECUERDOS ? (int)sizeof(Recuerdos) : -1)) return false;
  Recuerdos& z = hab.r;
  pon(&z, 0, sizeof z);
  copia(&z, r, n);
  if (v == 1) creceHabitante();  // el mismo de antes, que ahora sabe hacer más cosas
  for (int k = 0; k < (int)sizeof z.nombre; k++)
    if (k == (int)sizeof z.nombre - 1 || !esLetra(z.nombre[k])) z.nombre[k] = 0;
  z.nFavorita = (u8)menor((int)z.nFavorita, MAX_FAVORITA);
  for (Idea& q : z.favorita) {
    q.cuerpo %= N_CUERPO, q.techo %= N_TECHO, q.huecos %= 4, q.m1 %= N_MAT, q.m2 %= N_MAT, q.m3 %= N_MAT;
    q.ancho = entre(q.ancho, (u8)5, (u8)30), q.alto = entre(q.alto, (u8)5, (u8)40);
  }
  z.forma[O_LOBULOS] %= 9, z.forma[O_ADORNO] %= 6, z.forma[O_OJOS] = entre(z.forma[O_OJOS], (u8)1, (u8)4);
  z.etapa %= N_ETAPA, z.iVisto %= MAX_VISTO;
  if (z.nTrazo > MAX_TRAZO) z.nTrazo = 0;
  return true;
}

// Una línea para quien lo mira de lejos: cómo está, qué hace y qué gustos tiene y te supone.
static const char* const COSAS[] = {"alto", "ancho", "luz", "torre", "piramide", "montana", "castillo", "arco", "cupula", "terraza", "tejado", "almenas",
                                    "boveda", "aguja", "faro", "piedra", "ladrillo", "madera", "marmol", "metal", "musgo", "suya", "oro"};
static const char* const HACE[] = {"levanta", "planta", "llueve", "vida", "derriba", "juega", "duerme", "llama", "mira", "repara", "mundo", "recoge",
                                   "gesto", "ley", "dibuja", "se va", "se esconde", "cambia de cuerpo", "", "nada",
                                   "curiosea", "coge algo", "sigue a alguien", "se sienta", "baila", "lo que le dicen"};
static const char* const CLASE[] = {"casa", "escena", "arte", "alquimia", "sueno", "nada"}, *const ETAPA[] = {"", "color", "noche", "clase", "espejo", "mania", "letras"};
int Motor::cuentaHabitante(char* b, int tam) const {
  const Habitante& a = hab;
  int n = 0;
  auto pega = [&](const char* s) {
    while (*s && n < tam - 1) b[n++] = *s++;
  };
  auto cifra = [&](const char* s, int v) {
    char q[8];
    int k = 0;
    pega(s);
    do q[k++] = (char)('0' + v % 10), v /= 10;
    while (v && k < 8);
    while (k && n < tam - 1) b[n++] = q[--k];
  };
  pega("nombre="), pega(a.r.nombre);
  cifra(" animo=", (int)(a.animo * 100)), cifra(" confianza=", (int)(a.confianza * 100)), cifra(" rabia=", (int)(a.rabia * 100));
  cifra(" soledad=", (int)(a.solo * 100)), cifra(" cansancio=", (int)(a.cansa * 100));
  pega(" esta="), pega(a.fuera ? "no" : a.visibleMeta < 0.5f ? "escondido" : "si");
  pega(" hace="), pega(HACE[a.proyecto]);
  if (a.invitado) pega(" de=visita");
  else pega(" clase="), pega(CLASE[menor((int)a.clase, (int)N_CLASES)]);
  if (inventor.mundo >= 0) {
    pega(" mundo=");
    for (const char* s = nombreMundo(inventor.mundo); *s && *s != '/' && n < tam - 1; s++) b[n++] = *s;
  }
  if (a.gesto >= 0) pega(" gesto="), pega(nombreGesto(a.gesto));
  if (a.r.etapa) pega(" epoca="), pega(ETAPA[a.r.etapa]);
  cifra(" obras=", a.r.obras), cifra(" rotas=", a.r.rotas), cifra(" mundos=", a.r.mundos);
  cifra(" regalos=", a.r.regalos), cifra(" golpes=", a.r.golpes), cifra(" caricias=", a.r.caricias);
  auto tres = [&](const char* s, const Gusto* f) {  // lo que más le tira y lo que menos
    pega(s);
    int hecho = 0;
    for (int v = 0; v < 3; v++) {
      int k = -1;
      for (int i = 0; i < N_RASGO; i++)
        if (!(hecho >> i & 1) && absf(f[i]) > 0.25f && (k < 0 || absf(f[i]) > absf(f[k]))) k = i;
      if (k < 0) break;
      hecho |= 1 << k;
      pega(v ? "," : ""), pega(f[k] < 0 ? "-" : "+"), pega(COSAS[k]);
    }
  };
  tres(" suyo=", a.propio), tres(" tuyo=", a.tuyo);
  b[n] = 0;
  return n;
}

// ---------------------------------------------------------------- órdenes que se da a sí mismo
// %a %b %c son números y %s un nombre. Escribe Génesis, como cualquiera.
void Motor::hazlo(const char* f, int na, int nb_, int nc, const char* s) {
  char b[MAX_LINEA];
  int n = 0;
  auto num = [&](int v) {
    char q[12];
    int k = 0;
    if (v < 0) b[n++] = '-', v = -v;
    do q[k++] = (char)('0' + v % 10), v /= 10;
    while (v);
    while (k) b[n++] = q[--k];
  };
  for (; *f && n < MAX_LINEA - 20; f++) {
    if (*f != '%') b[n++] = *f;
    else if (*++f == 's')
      for (const char* q = s; q && *q; q++) b[n++] = *q;
    else num(*f == 'a' ? na : *f == 'b' ? nb_ : nc);
  }
  b[n] = 0;
  haceSitio(4);
  ejecuta(b, n);
}

// Solo caben 15 materias y el mundo no se acaba: las que ya no están en la pantalla dejan su hueco, y
// si no basta, las que menos sitio ocupan. Lo que otras leyes esperaban de ellas vuelve a quedar en
// espera, por si regresan.
void Motor::haceSitio(int cuantos, bool bichos) {
  if (hab.invitado) return;  // aquí no se tira nada
  int libres = 0;
  for (int k = 1; k < MAX_ELEM; k++) libres += !elem[k].usado;
  if (libres < cuantos) {
    int hay[MAX_ELEM] = {0};
    u16 intocable = hab.guarda | hab.suelo;
    for (const Regla& r : regla) {  // ni lo que nombran las leyes que siguen en pie
      if (r.tipo == R_LIBRE) continue;
      const char *s = textoReglas + r.ini, *fin = s + r.largo;
      while (s < fin) {
        const char* q = s;
        while (s < fin && (esLetra(*s) || esCifra(*s))) s++;
        const int k = s > q ? buscaElem(q, (int)(s - q)) : 0;
        if (k > 0) intocable |= (u16)(1u << k);
        s += s == q;
      }
    }
    for (int y = 0; y < h; y++) {
      const u8* f = g + idx(0, y);
      for (int x = 0; x < w; x++) hay[f[x] >> 4]++;
    }
    for (const Mota& q : hab.mota)
      if (q.modo) intocable |= (u16)(1u << (q.elem & 15));
    for (const Emisor& e : emisor)
      if (e.vivo && !e.criatura) intocable |= (u16)(1u << (e.que & 15));
    for (int v = 0; v < 2 * MAX_ELEM && libres < cuantos; v++) {
      int k = 0, m = 0;
      for (int i = 1; i < MAX_ELEM; i++) {
        if (!elem[i].usado || (intocable >> i & 1)) continue;
        const int q = hay[i] * (elem[i].tipo == SOLIDO ? 3 : 1);
        if (!k || q < m) k = i, m = q;
      }
      // De un golpe no se borra nada grande, salvo que haga falta para seguir.
      if (!k || (m > w * h / 60 && libres)) break;
      intocable |= (u16)(1u << k);
      libres += olvidaElem(k);
    }
  }
  libres = 0;
  for (const Especie& e : esp) libres += !e.usada;
  if (libres) return;
  int hay[MAX_ESP] = {0}, k = 0;
  for (int i = 0; i < nPart; i++)
    if (part[i].esp < MAX_ESP) hay[part[i].esp]++;
  for (int i = 1; i < MAX_ESP; i++)
    if (hay[i] < hay[k]) k = i;
  if (hay[k] && !bichos) return;
  for (int i = 0; i < nPart; i++)  // la que menos queda deja su hueco
    if (part[i].esp == k) part[i].esp = NADIE;
  for (Emisor& e : emisor)
    if (e.vivo && e.criatura && e.que == k) e.vivo = false;
  esp[k].usada = false;
  for (Especie& e : esp) e.atrae[k] = 0, e.caza &= (u8)~(1u << k);
}

int Motor::materia(int cual) {
  Recuerdos& r = hab.r;
  if (cual == MIA) {  // la que se ha inventado: lleva su nombre y su color
    char n[14];
    copiaTexto(n, r.nombre, sizeof n);
    int k = largo(n);
    copiaTexto(n + k, "ita", (int)sizeof n - k);
    n[0] = (char)(n[0] | 32);
    if (buscaElem(n, largo(n)) <= 0) {
      char b[80];
      int q[3], v[3];
      colorHabitante(r.tono, 150, q), colorHabitante(r.tono, 235, v);
      static const char H[] = "0123456789abcdef";
      copiaTexto(b, "ELEMENTO %s solido brilla=2 c=#000000,#000000", sizeof b);
      char* c = b + 31;
      for (int z = 0; z < 3; z++) c[z * 2] = H[q[z] >> 4], c[z * 2 + 1] = H[q[z] & 15], c[8 + z * 2] = H[v[z] >> 4], c[9 + z * 2] = H[v[z] & 15];
      hazlo(b, 0, 0, 0, n);
    }
    return buscaElem(n, largo(n));
  }
  if (cual == VENTANA) {
    if (buscaElem("ventana", 7) <= 0) hazlo("ELEMENTO ventana solido c=#ffc766,#fff0bd luz=4");
    return buscaElem("ventana", 7);
  }
  const char* n = MAT[cual];
  if (buscaElem(n, largo(n)) <= 0) {
    if (cual == DORADO) hazlo("ELEMENTO dorado solido c=#b87a10,#ffe27a brilla=5");
    else haceSitio(3), asegura(n, largo(n));
  }
  return buscaElem(n, largo(n));
}

// ---------------------------------------------------------------- ideas
int Motor::altoTecho(const Idea& q) {
  const int m = (q.cuerpo == GEMELAS ? q.ancho / 3 : q.cuerpo == AFILADO ? q.ancho * 2 / 5 : q.cuerpo == ESCALON ? q.ancho / 2 : q.ancho) / 2;
  if (q.cuerpo == REDONDO) return 0;
  switch (q.techo) {
    case PLANO: return 1;
    case PICO: return m + 2;
    case ALMENAS: return 2;
    case CUPULA: return m + 1;
    case AGUJA: return m + 6;
    default: return 5;
  }
}
// ¿Qué hay en la casilla i, j (j desde el suelo)? 0 nada, 1 muro, 2 remate, 3 tejado, 4 luz.
int Motor::casilla(const Idea& q, int i, int j) {
  const int W = q.ancho, H = q.alto;
  float x = absf(i - (W - 1) * 0.5f), hw = W * 0.5f;
  const float jj = (float)j / H, X = x;
  int col = i;
  if (q.cuerpo == GEMELAS) {
    const int t = W / 3;
    if (j < H / 3 || (j >= H * 2 / 3 && j < H * 2 / 3 + 2 && j < H)) {
      if (j < H / 3 && (i < t || i >= W - t)) {}
      else return j < H / 3 ? (x < 1.6f && j < 3 ? 0 : j == H / 3 - 1 ? 2 : 1) : (i < t || i >= W - t ? 1 : 2);
    }
    if (i >= t && i < W - t) return 0;
    col = i < t ? i : W - 1 - i;
    x = absf(col - (t - 1) * 0.5f);
    hw = t * 0.5f;
  } else if (q.cuerpo == ESCALON) hw = W * 0.5f * (1 - 0.5f * suelo(menor(jj, 0.99f) * 4) / 3);
  else if (q.cuerpo == AFILADO) hw = W * 0.5f * (1 - 0.6f * menor(jj, 1.0f));
  else if (q.cuerpo == REDONDO) {
    if (j >= H) return 0;
    hw = W * 0.5f * raiz(1 - jj * jj);
  }
  if (j < H) {
    if (x > hw) return 0;
    if (q.cuerpo == ARCO) {
      const float r = W * 0.26f, a = j - H * 0.45f;
      if (X < r && (a < 0 || X * X + a * a < r * r)) return 0;
      if (X < r + 1.2f && (a < 0 || X * X + a * a < (r + 1.2f) * (r + 1.2f))) return 2;
    } else if (q.huecos && q.cuerpo != GEMELAS && X < 1.1f && j < 3) return 0;
    const bool canto = x > hw - 1;
    if (q.huecos == VENTANAS && !canto && j % 4 == 2 && (col + (q.azar & 1)) % 3 == 1) return 4;
    if (q.huecos == REJA && !canto && j % 3 == 1 && col % 2) return 2;
    if (j == H - 1 || (q.azar & 2 && canto) || (q.azar & 4 && j % 5 == 4)) return 2;
    return 1;
  }
  const int k = j - H;
  const float m = q.cuerpo == AFILADO ? W * 0.2f : q.cuerpo == ESCALON ? W * 0.25f : hw;
  switch (q.techo) {
    case PLANO: return !k && x <= m + 1 ? 3 : 0;
    case PICO: return x <= m + 1 - k ? 3 : 0;
    case ALMENAS: return x <= m && (!k || (k == 1 && !(col & 1))) ? 3 : 0;
    case CUPULA: return x * x + k * k <= m * m ? 3 : 0;
    case AGUJA: return k < m + 6 && x <= mayor(m * (1 - k * 0.45f), 0.5f) ? 3 : 0;
    default: return k < 3 ? (x <= m * 0.55f + 0.5f ? 4 : 0) : k < 5 && x <= m * 0.55f + 1.5f - (k - 3) * 1.5f ? 3 : 0;
  }
}
void Motor::rasgos(const Idea& q, float* f) {
  for (int k = 0; k < N_RASGO; k++) f[k] = 0;
  f[0] = entre((q.alto + altoTecho(q) * 0.6f - 16) / 10.0f, -1.2f, 1.2f);
  f[1] = entre((q.ancho - 11) / 6.0f, -1.2f, 1.2f);
  f[2] = q.huecos == VENTANAS || q.techo == FARO ? 1 : 0;
  f[3 + q.cuerpo] = 1;
  f[3 + N_CUERPO + q.techo] = 1;
  f[3 + N_CUERPO + N_TECHO + q.m1] = 1;
}
template <typename A>
static float por(const A* a, const float* b) {
  float s = 0;
  for (int k = 0; k < N_RASGO; k++) s += a[k] * b[k];
  return s;
}
Idea Motor::ocurrencia() {
  Habitante& a = hab;
  Idea q;
  const int altoMax = entre(h * 11 / 20 / a.lado, 8, 30), anchoMax = entre(w / a.lado / 4, 7, 21);
  const bool recuerda = a.r.nFavorita && azar.real() > 0.3f + a.r.caracter[OSADIA] / 600.0f;
  if (recuerda) {  // parte de algo que ya le gustó y le cambia una o dos cosas
    q = a.r.favorita[azar.hasta(a.r.nFavorita)];
    for (int k = 1 + azar.hasta(2); k--;) switch (azar.hasta(6)) {
        case 0: q.cuerpo = (u8)azar.hasta(N_CUERPO); break;
        case 1: q.techo = (u8)azar.hasta(N_TECHO); break;
        case 2: q.huecos = (u8)azar.hasta(4); break;
        case 3: q.m1 = (u8)azar.hasta(DORADO); break;
        case 4: q.m2 = (u8)azar.hasta(DORADO), q.m3 = (u8)azar.hasta(DORADO); break;
        default: q.alto = (u8)(q.alto + azar.hasta(9) - 4), q.ancho = (u8)(q.ancho + azar.hasta(7) - 3);
      }
  } else {
    q.cuerpo = (u8)azar.hasta(N_CUERPO), q.techo = (u8)azar.hasta(N_TECHO), q.huecos = (u8)azar.hasta(4);
    q.m1 = (u8)azar.hasta(DORADO), q.m2 = (u8)azar.hasta(DORADO), q.m3 = (u8)azar.hasta(DORADO);
    q.alto = (u8)(5 + azar.hasta(altoMax - 5)), q.ancho = (u8)(5 + azar.hasta(anchoMax - 4));
  }
  q.azar = (u8)azar.sig();
  if (a.oro > 0.3f) q.m3 = DORADO;  // lo que le regalan corona la obra
  else if (q.m3 == DORADO) q.m3 = MIA;
  q.ancho = (u8)entre((int)q.ancho, q.cuerpo == GEMELAS ? 11 : 5, mayor(anchoMax, 11));
  q.alto = (u8)entre((int)q.alto, 5, altoMax - menor(altoTecho(q), altoMax - 6));
  return q;
}
float Motor::apetece(const Idea& q) {
  Habitante& a = hab;
  float f[N_RASGO], z[N_RASGO];
  rasgos(q, f);
  float cerca = 1;  // ¿se parece a algo que ya está ahí?
  for (const Casa& c : a.casa) {
    if (!c.viva) continue;
    rasgos(c.idea, z);
    float d = 0;
    for (int k = 0; k < N_RASGO; k++) d += absf(f[k] - z[k]);
    cerca = menor(cerca, d / 8);
  }
  const float ti = por(a.tuyo, f);  // lo que duele se recuerda aunque ya no haya confianza
  return por(a.propio, f) * 0.45f + por(a.capricho, f) + ti * (ti > 0 ? 0.8f + 1.8f * a.confianza : 2.2f) + cerca * 0.5f + azar.real() * (0.1f + a.r.caracter[OSADIA] / 500.0f);
}
// Una persona ha cuidado (r > 0) o roto (r < 0) algo así.
void Motor::aprendeDeTi(const Idea& q, float r) {
  Habitante& a = hab;
  float f[N_RASGO];
  rasgos(q, f);
  const float error = r - por(a.tuyo, f), n = por(f, f) + 0.5f;
  for (int k = 0; k < N_RASGO; k++) a.tuyo[k] = entre(a.tuyo[k] + 0.35f * error * f[k] / n, -3.0f, 3.0f);
}

// Alguien de fuera le da una idea. Pesa, pero no manda. Primero los rasgos, luego los proyectos.
void Motor::sugiere(int k, float cuanto) {
  Habitante& a = hab;
  if (k < N_RASGO) {
    a.capricho[k] = entre(a.capricho[k] + 1.6f * cuanto, -3.0f, 3.0f);
    k = N_RASGO;
  }
  k -= N_RASGO;
  if (k < N_PROYECTO) a.ganas[k] = entre(a.ganas[k] + 0.6f * cuanto, -1.5f, 1.5f);
  else if ((k -= N_PROYECTO) < N_CLASES) a.ganasClase[k] = 1.2f * cuanto, a.ganas[P_MUNDO] = 0.9f;
}

// ---------------------------------------------------------------- el terreno
int Motor::firme(int x) const {  // la altura del suelo, sin contar lo que hay encima
  static const char* const SUELOS[] = {"tierra", "arena", "roca", "grava", "nieve", "barro", "ceniza"};
  u16 m = hab.suelo;
  if (!m) for (const char* s : SUELOS) {
    const int k = buscaElem(s, largo(s));
    if (k > 0) m |= (u16)(1u << k);
  }
  int y = h;
  x = entre(x, 0, w - 1);
  while (y > h / 3 && (m >> (g[idx(x, y - 1)] >> 4) & 1)) y--;
  return y;
}
bool Motor::buscaSitio(int ancho, int& x0, int& base) {
  Habitante& a = hab;
  const int c = a.lado, W = ancho * c, margen = redonda ? w / 7 : c * 2;
  float mejor = 1e9f;
  for (int x = margen; x + W <= w - margen; x += c * 2) {
    bool cabe = true;
    for (const Casa& z : a.casa)
      if (z.viva && x < z.x + z.idea.ancho * c + c * 2 && x + W + c * 2 > z.x) cabe = false;
    if (!cabe) continue;
    int arr = h, aba = 0;
    for (int k = 0; k <= 6; k++) {
      const int y = firme(x + W * k / 6);
      arr = menor(arr, y), aba = mayor(aba, y);
    }
    // Cerca de donde sueles tocar si se fía de ti; lejos si no.
    const float d = absf(x + W * 0.5f - a.tuX) / w, v = (aba - arr) * 0.06f + (a.tuX > 0 ? d * (a.confianza - 0.35f) * 3 : 0) + azar.real() * 0.8f;
    if (v < mejor) mejor = v, x0 = x, base = arr;
  }
  return mejor < 1e8f;
}

// ---------------------------------------------------------------- manos
void Motor::echaMota(float x, float y, int tx, int ty, int id, int modo) {
  for (Mota& q : hab.mota)
    if (!q.modo) {
      q.x = (i16)(x * 16), q.y = (i16)(y * 16), q.tx = (i16)tx, q.ty = (i16)ty, q.elem = (u8)id, q.t = 0;
      q.vx = (i8)(azar.hasta(103) - 51), q.vy = (i8)(azar.hasta(68) - 58);
      q.modo = (u8)modo;
      return;
    }
}
int Motor::motasLibres() const {
  int n = 0;
  for (const Mota& q : hab.mota) n += !q.modo;
  return n;
}
void Motor::pasoMotas() {
  Habitante& a = hab;
  const int c = a.lado;
  for (Mota& q : a.mota) {
    if (!q.modo) continue;
    if (q.t < 255) q.t++;
    const bool va = q.modo == M_PONE || q.modo == M_SOPLA;
    const float gx = va ? q.tx + c * 0.5f : a.x, gy = va ? q.ty + c * 0.5f : a.y;
    const float k = menor(q.t * 1.6f * DT, 1.0f) * 0.28f;
    q.vx = (i8)(q.vx * 0.86f), q.vy = (i8)(q.vy * 0.86f);
    float x_ = q.x / 16.0f, y_ = q.y / 16.0f;
    x_ += q.vx / 32.0f + (gx - x_) * k, y_ += q.vy / 32.0f + (gy - y_) * k;
    q.x = (i16)(x_ * 16), q.y = (i16)(y_ * 16);
    if (absf(gx - x_) + absf(gy - y_) > 3 && q.t < 2 * TPS) continue;
    if (q.modo == M_PONE) {
      for (int y = q.ty; y < q.ty + c; y++)
        for (int x = q.tx; x < q.tx + c; x++)
          if (dentro(x, y)) g[idx(x, y)] = nace(q.elem);
    } else if (q.modo != M_SOPLA) {
      a.late = 1;
      if (q.modo == M_ORO) a.oro = menor(a.oro + 0.03f, 1.0f);
    }
    q.modo = M_LIBRE;
  }
}

// Pone lo que falte de una obra, de abajo arriba. Falso cuando ya no queda nada.
bool Motor::ponCasilla(const Idea& q, int x0, int base, int id[5], int& cursor, bool soloHuecos) {
  const int c = hab.lado, W = q.ancho, alto = q.alto + altoTecho(q), cimiento = 6;
  for (int v = 0; v < 400; v++) {
    if (cursor >= W * (alto + cimiento)) return false;
    const int j = cursor / W - cimiento, n = cursor % W, i = (j & 1) ? W - 1 - n : n;
    cursor++;
    const int px = x0 + i * c, py = base - (j + 1) * c;
    int que = j < 0 ? (casilla(q, i, 0) ? 1 : 0) : casilla(q, i, j);
    if (!que || py < 0 || py >= h) continue;
    const int x = px + c / 2, y = py + c / 2;
    if (!dentro(x, y)) continue;
    const u8 hay = g[idx(x, y)] >> 4;
    if (j < 0 && suelo_(x, y, -1)) continue;
    if (soloHuecos && hay == id[que]) continue;
    echaMota(hab.x, hab.y + 3, px, py, id[que], M_PONE);
    hab.tx = px + c * 0.5f, hab.ty = mayor(py - 26.0f, 14.0f);
    hab.mx = (float)px, hab.my = (float)py;
    return true;
  }
  return true;
}
void Motor::materiasDe(const Idea& q, int id[5]) {
  id[0] = 0;
  hab.guarda = 0;
  const int cual[5] = {0, q.m1, q.m2, q.m3, VENTANA};
  for (int k = 1; k < 5; k++) {
    id[k] = mayor(materia(cual[k]), 0);
    hab.guarda |= (u16)(1u << id[k]);
  }
}
int Motor::cuentaCasa(const Casa& z) const {  // cuánto queda en pie, mirando una de cada cuatro
  const int c = hab.lado, alto = z.idea.alto + altoTecho(z.idea);
  int n = 0;
  for (int j = 0; j < alto; j++)
    for (int i = j & 1; i < z.idea.ancho; i += 2) {
      const int x = z.x + i * c + c / 2, y = z.base - (j + 1) * c + c / 2;
      if (casilla(z.idea, i, j) && dentro(x, y)) {
        const u8 id = g[idx(x, y)] >> 4;
        n += id && elem[id].tipo == SOLIDO;
      }
    }
  return n;
}

int Motor::escombro() {
  if (buscaElem("escombro", 8) <= 0) hazlo("ELEMENTO escombro polvo d=30 resbala=45 c=#4a4a52,#96908a vida=16>vacio");
  return buscaElem("escombro", 8);
}
void Motor::hunde(Casa& z) {  // lo que quedara en pie cae: nada se queda flotando
  const int L = hab.lado, id = escombro(), alto = (z.idea.alto + altoTecho(z.idea)) * L;
  if (z.viva && id > 0)
    for (int y = mayor(z.base - alto - 2, 0); y < menor((int)z.base, h); y++)
      for (int x = mayor(z.x - 2, 0); x < menor(z.x + z.idea.ancho * L + 2, w); x++) {
        u8& c = g[idx(x, y)];
        if (elem[c >> 4].tipo == SOLIDO && c > 15 && !elem[c >> 4].blando) c = nace(id);
      }
  z.viva = false;
}

// ---------------------------------------------------------------- el dedo
void Motor::dedoHabitante() {
  Habitante& a = hab;
  const bool esta = !a.fuera && a.visibleMeta > 0.5f;
  const float dx = dedoX - a.x, dy = dedoY - a.y, lejos = raiz(dx * dx + dy * dy), d = esta ? lejos : 999.0f, R = 9 * a.zoom;
  if (dedoAbajo && !a.tocaba) {  // acaba de tocar
    a.pulsos += esta && (!a.invitado || lejos < w * 0.16f);
    if (a.fuera) {  // ¿vuelve porque lo llaman, o solo asoma los ojos a ver quién es?
      if (azar.hasta(100) < 14 + 40 * a.confianza + 12 * a.llamado) a.vuelve = menor(a.vuelve, 0.8f), a.llamado = 9;
      else if (a.llamado++, a.asoma <= 0) a.asoma = 1.6f, a.x = entre(dedoX + azar.rango(-90, 90), 14.0f, w - 14.0f), a.y = entre(dedoY + azar.rango(-60, 60), 12.0f, h - 12.0f);
    } else if (a.proyecto == P_ESCONDE && a.fase == 1) {
      a.mx = (float)dedoX, a.my = (float)dedoY;
      if (lejos < 24) a.fase = 2, a.reloj = 0;
      else a.vozT = 0, habla(lejos < w * 0.2f ? D_CALIENTE : lejos < w * 0.42f ? D_TEMPLADO : D_FRIO, 1.2f);
    }
    a.tocaT = 0;
    a.frota = 0;
    a.frotaX = (i16)dedoX, a.frotaY = (i16)dedoY;
    a.roto = 0;
    a.dado = 0;
    a.toco = -1;
    a.solo *= 0.4f;
    a.aburre *= 0.8f;
    a.tuX = a.tuX > 0 ? a.tuX + (dedoX - a.tuX) * 0.3f : (float)dedoX;
    if (a.proyecto == P_DUERME && d < 60) a.despierta = true;
    if (d < 34 && a.confianza < 0.35f) {
      a.miedo = 1;
      habla(D_MIEDO, 1.4f);
      a.vx += -dx * 0.12f, a.vy += -dy * 0.12f;
    } else if (a.ausente > 40) habla(conHora && a.ausente > 3600 ? (hh < 6 ? D_TARDE : hh < 12 ? D_DIA : D_TU) : D_TU, 2);
    a.ausente = 0;
    if (a.proyecto == P_LLAMA || a.ultimo == P_LLAMA) a.gusto[P_LLAMA] = menor(1.0f, a.gusto[P_LLAMA] + 0.3f);  // ha servido
    for (int k = 0; k < MAX_CASA; k++) {
      const Casa& c = a.casa[k];
      const int al = (c.idea.alto + altoTecho(c.idea)) * a.lado;
      if (c.viva && dedoX > c.x - 14 && dedoX < c.x + c.idea.ancho * a.lado + 14 && dedoY > c.base - al - 34 && dedoY < c.base + 8) a.toco = (i8)k;
    }
  }
  if (!a.invitado && (dedoAbajo || a.tocaba)) apuntaTrazo();
  if (dedoAbajo) {
    a.tocaT += DT;
    a.frota = mayor((float)a.frota, absf((float)(dedoX - a.frotaX)) + absf((float)(dedoY - a.frotaY)));
    if (a.roto) quietoT = 0;  // está rompiendo, no acariciando
    a.mx = (float)dedoX, a.my = (float)dedoY;
    const u8 c = g[idx(entre(dedoX, 0, w - 1), entre(dedoY, 0, h - 1))] >> 4;
    if (d < R + 6 && !a.roto && !a.dado) {  // lo estás tocando a él
      if (a.miedo < 0.4f || a.tocaT > 1.2f) {
        a.caricia = 1;
        a.miedo *= 0.9f;
        a.rabia *= 0.97f;
        a.confianza = menor(1.0f, a.confianza + 0.03f * DT);
        if (a.tocaT > 0.7f && a.tocaT - DT <= 0.7f) habla(D_CARICIA, 1.8f), a.r.caricias++;
      }
    } else if (a.invitado || quieta() || a.proyecto == P_ESCONDE) {  // de visita, con el dedo quieto o jugando no se rompe nada
    } else if ((c && elem[c].tipo == SOLIDO) || a.roto) {  // frotando se desmorona lo que está en pie
      const int q = 5;
      for (int k = 0; k < 14 && a.frota > menor(w, h) * 0.03f; k++) {
        const int x = dedoX + azar.hasta(2 * q + 1) - q, y = dedoY + azar.hasta(2 * q + 1) - q;
        if (!dentro(x, y)) continue;
        u8& z = g[idx(x, y)];
        if (z < 16 || elem[z >> 4].tipo != SOLIDO || nPart > maxPart - 40) continue;
        lanza((float)x, (float)y, azar.rango(-1.2f, 1.2f), azar.rango(-1.5f, 0), z);
        z = 0;
        a.roto++;
      }
    } else if (!c || a.dado) {  // en el aire, un puñado de oro
      if (a.dado < 90 && nTick % 2 == 0) {
        haceSitio(1);
        const int id = asegura("oro", 3);
        for (int k = 0; k < 2 && id > 0; k++) {
          const int x = dedoX + azar.hasta(7) - 3, y = dedoY + azar.hasta(7) - 3;
          if (dentro(x, y) && !g[idx(x, y)]) g[idx(x, y)] = nace(id), a.dado++;
        }
      }
    }
  } else if (a.tocaba && a.fuera) {
    if (a.roto > a.lado * a.lado * 3) a.salida |= 128;  // ya lo verá cuando vuelva
  } else if (a.tocaba) {  // acaba de levantarse: qué ha sido eso
    if (a.roto > a.lado * a.lado * 3 / 2) {
      const float cuanto = menor(a.roto / 150.0f, 1.0f);
      const bool obra = a.toco >= 0 && a.casa[a.toco].viva;
      a.rabia = menor(1.0f, a.rabia + cuanto * (0.35f + (obra ? a.casa[a.toco].orgullo * 0.5f : 0)) * (0.6f + a.r.caracter[GENIO] / 255.0f));
      a.confianza = mayor(0.0f, a.confianza - 0.05f - 0.09f * cuanto);
      a.animo = mayor(0.0f, a.animo - 0.25f);
      a.r.golpes++;
      if (obra) aprendeDeTi(a.casa[a.toco].idea, -1);
      premia(-1);
      habla(D_AY, 2);
      a.susto = 1;
    } else if (a.dado > 6) {
      a.regaloX = (float)dedoX;
      a.regaloY = (float)dedoY;
      a.regaloT = 0;
      a.confianza = menor(1.0f, a.confianza + 0.035f);
      a.animo = menor(1.0f, a.animo + 0.2f);
      a.r.regalos++;
      if (a.toco >= 0 && a.casa[a.toco].viva) aprendeDeTi(a.casa[a.toco].idea, 1), a.casa[a.toco].orgullo = menor(1.0f, a.casa[a.toco].orgullo + 0.25f);
      premia(1);
      habla(D_REGALO, 2);
    } else if (a.caricia > 0.5f) {
      a.animo = menor(1.0f, a.animo + 0.15f);
      premia(0.7f);
    }
  }
  if (a.pulsos > 4) {  // golpear el cristal sin parar asusta
    a.miedo = 1;
    a.pulsos = 2;
    a.confianza = mayor(0.0f, a.confianza - 0.03f);
    habla(D_MIEDO, 1.4f);
  }
  a.pulsos = mayor(0.0f, a.pulsos - DT * 0.9f);
  a.tocaba = dedoAbajo;
  dedoPX = dedoX, dedoPY = dedoY;
}
// Lo que se dibuja con el dedo se lo queda él: hasta 40 puntos, sin importar el tamaño ni el sitio.
void Motor::apuntaTrazo() {
  Habitante& a = hab;
  i8(&p)[MAX_TRAZO][2] = a.r.trazo;
  const float esc = 120.0f / mayor(w, h);
  if (dedoAbajo && !a.tocaba) {
    a.trazoX = (float)dedoX, a.trazoY = (float)dedoY;
    a.nTrazo = 0;
    a.trazoPaso = 20;  // antes de esto no es un trazo, es un toque
    return;
  }
  if (dedoAbajo) {
    const float X = (dedoX - a.trazoX) * esc, Y = (dedoY - a.trazoY) * esc;
    const float ux = a.nTrazo ? X - p[a.nTrazo - 1][0] : X, uy = a.nTrazo ? Y - p[a.nTrazo - 1][1] : Y;
    if (ux * ux + uy * uy < a.trazoPaso * a.trazoPaso * esc * esc) return;
    if (!a.nTrazo) a.r.nTrazo = 0, p[0][0] = p[0][1] = 0, a.nTrazo = 1, a.trazoPaso = 6;
    if (a.nTrazo == MAX_TRAZO) {  // no cabe más: uno de cada dos, y a pasos el doble de largos
      for (int k = 1; k < MAX_TRAZO / 2; k++) p[k][0] = p[2 * k][0], p[k][1] = p[2 * k][1];
      a.nTrazo = MAX_TRAZO / 2;
      a.trazoPaso *= 2;
    }
    p[a.nTrazo][0] = (i8)entre(X, -127.0f, 127.0f), p[a.nTrazo][1] = (i8)entre(Y, -127.0f, 127.0f);
    a.nTrazo++;
    return;
  }
  if (a.nTrazo < 4) return;
  int x0 = 127, x1 = -127, y0 = 127, y1 = -127;
  for (int k = 0; k < a.nTrazo; k++) x0 = menor(x0, (int)p[k][0]), x1 = mayor(x1, (int)p[k][0]), y0 = menor(y0, (int)p[k][1]), y1 = mayor(y1, (int)p[k][1]);
  const int talla = mayor(mayor(x1 - x0, y1 - y0), 1);
  for (int k = 0; k < a.nTrazo; k++) {
    p[k][0] = (i8)entre((2 * p[k][0] - x0 - x1) * 100 / talla, -100, 100);
    p[k][1] = (i8)entre((2 * p[k][1] - y0 - y1) * 100 / talla, -100, 100);
  }
  a.r.nTrazo = a.nTrazo;
  a.nTrazo = 0;
  if (azar.hasta(4)) a.antojoGesto = (i16)buscaGesto("tutrazo", 7), a.ganas[P_GESTO] = 0.6f;
  else a.ganas[P_DIBUJA] = 0.6f;
  if (!a.roto) habla(D_TRAZO, 2);
}
void Motor::premia(float r) {  // lo que estaba haciendo, ¿ha traído algo bueno?
  Habitante& a = hab;
  if (a.fuera) return;
  const int p = a.proyecto != P_NADA ? a.proyecto : a.ultimo;
  if (p > P_NADA) {
    Gusto& q = a.juego[p - P_NADA];
    q = entre(q + 0.3f * (r - q), -1.0f, 1.0f);
  }
  if (p < N_PROYECTO) a.gusto[p] = entre(a.gusto[p] + 0.3f * (r - a.gusto[p]), p == P_LEVANTA ? -0.4f : -1.0f, 1.0f);
  if (a.gesto >= 0 && p >= P_GESTO && p <= P_DIBUJA) a.r.mana[a.gesto] = (i8)entre(a.r.mana[a.gesto] + r * 25, -100.0f, 100.0f);
  if (a.clase < N_CLASES) a.r.clase[a.clase] = (i8)entre(a.r.clase[a.clase] + r * 7, -80.0f, 80.0f);
  if (r > 0 && a.dura < 800) a.dura += 9;  // si te gusta, le durará más
}

// ---------------------------------------------------------------- mundos
int Motor::eligeMundo() {
  Habitante& a = hab;
  if (a.antojo >= 0) {  // alguien se lo ha sugerido: casi siempre le parece bien
    const int k = a.antojo;
    a.antojo = -1;
    if (azar.hasta(100) < 80) return k;
  }
  static const float BASE[N_CLASES] = {0.6f, 1, 1, 0.7f, 0.12f};
  const bool duerme = a.proyecto == P_DUERME;
  int clase = 0;
  float suma = 0;
  for (int c = 0; c < N_CLASES; c++) {
    const float g_ = a.r.clase[c] / 80.0f;  // lo que ha aprendido de ti
    float v = BASE[c] * (1 + g_ * (g_ > 0 ? 3.5f : 0.9f)) * azar.rango(0.6f, 1.4f) * (c == a.clase ? 0.45f : 1) + mayor((float)a.ganasClase[c], 0.0f) * 4;
    if (duerme) v = c == SUENO ? 4.0f : v * 0.2f;
    else if (a.r.etapa == E_CLASE && a.r.etapaTono % 4 == c) v += 5;
    suma += v = mayor(v, 0.02f);
    if (azar.real() * suma < v) clase = c;
  }
  a.ganasClase[clase] = 0;
  int e = 0;
  suma = 0;
  const int reloj_ = conHora ? -1 : buscaMundo("reloj", 5);  // sin hora no hay reloj que valga
  for (int k = 0; k < cuantosMundos(); k++) {
    if (claseMundo(k) != clase || k == reloj_) continue;
    int hace = MAX_VISTO;  // cuántos mundos hace que estuvo en ese
    for (int q = 0; q < MAX_VISTO; q++)
      if (a.r.visto[q] == k + 1) hace = menor(hace, (a.r.iVisto + MAX_VISTO - 1 - q) % MAX_VISTO);
    const float f = (hace + 0.05f) / MAX_VISTO, v = f * f * f * (0.4f + (revuelve(a.r.tono * 977u + k * 131u) & 255) / 200.0f);
    suma += v;
    if (azar.real() * suma < v) e = k;
  }
  return e;
}
// Las épocas empiezan y acaban solas, y las cuenta.
void Motor::nuevoMundo(int k, u32 semilla_) {
  Habitante& a = hab;
  Recuerdos& r = a.r;
  static const u16 DURA[N_CLASES][2] = {{240, 700}, {90, 260}, {50, 160}, {60, 200}, {40, 120}};
  borraTodo(true);
  for (Casa& c : a.casa) c.viva = false;
  for (Mota& m : a.mota) m.modo = 0;
  a.edad = 0;
  a.mar = a.conDia = false;
  a.suelo = a.guarda = a.basura = 0;
  a.gesto = -1;
  a.regaloX = -1;
  a.claro = 1;
  a.estrellas = 0;
  a.dia = azar.rango(0.0f, 0.42f);
  a.clase = (u8)claseMundo(k);
  a.dura = azar.rango(DURA[a.clase][0], DURA[a.clase][1]) * (1 + r.clase[a.clase] / 160.0f);
  for (int c = 0; c < 9; c++) a.cielo[c / 3][c % 3] = (u8)cieloMeta[c / 3][c % 3];
  r.visto[r.iVisto] = (u8)(k + 1);
  r.iVisto = (u8)((r.iVisto + 1) % MAX_VISTO);
  r.mundos++;
  if (r.etapa && r.etapaQueda && --r.etapaQueda == 0) r.etapa = E_NINGUNA, habla(D_E_FIN, 2.5f);
  else if (!r.etapa && r.mundos > 2 && azar.hasta(100) < 18) {
    r.etapa = (u8)(1 + azar.hasta(N_ETAPA - 1));
    r.etapaTono = (u8)azar.hasta(256);
    r.etapaQueda = (u8)(3 + azar.hasta(5));
    if (r.etapa == E_MANIA) r.etapaTono = (u8)(azar.sig() % MAX_GESTO);
    habla(D_E_COLOR + r.etapa - 1, 3);
  }
  empiezaMundo(k, semilla_);
}
bool Motor::imagina(int k, u32 semilla_) {
  Habitante& a = hab;
  nuevoMundo(k, semilla_);
  if (a.fuera || a.proyecto == P_DUERME) return true;  // sale solo
  a.proyecto = P_MUNDO;
  a.fase = 2;
  a.reloj = 0;
  a.zoomMeta = 1;
  a.visibleMeta = 1;
  return true;
}
void Motor::mundoListo() {  // la última ley de un mundo ya está escrita
  Habitante& a = hab;
  if (a.r.etapa == E_ESPEJO && a.clase != CASA && !espejo) hazlo(azar.hasta(3) ? "ESPEJO x" : "ESPEJO xy");
  if (a.r.etapa == E_LETRAS && !a.fuera) a.antojoGesto = (i16)buscaGesto("escribe", 7);
}
// Mientras algo se dibuja, va detrás de la punta; si se teje, dirige.
void Motor::sigueLaObra() {
  Habitante& a = hab;
  if (pluma.viva) {
    a.tx = entre(pluma.vaX, 6.0f, w - 6.0f), a.ty = entre(pluma.vaY - 9 * a.zoom, 6.0f, h - 6.0f);
    a.mx = pluma.vaX, a.my = pluma.vaY;
  } else {
    a.tx = w * (0.5f + 0.36f * seno(a.reloj * 1.3f + a.r.tono)), a.ty = h * (0.36f + 0.2f * seno(a.reloj * 0.9f + 1));
    a.mx = a.tx, a.my = h * 0.75f;
  }
}

// ---------------------------------------------------------------- gestos
bool Motor::muestraGesto(int k) {
  Habitante& a = hab;
  if (k < 0 || a.invitado) return false;
  for (int i = 0; i < MAX_REGLA; i++)  // lo que dejó puesto el anterior se acaba aquí
    if (regla[i].gesto && regla[i].tipo != R_TRAS) quitaRegla(i);
  if (!haceGesto(k, azar.sig())) return false;
  a.gesto = (i16)k;
  a.cambioAntes = sig.cambio, a.variedadAntes = sig.variedad;
  return true;
}
void Motor::juzgaGesto() {  // ¿ha pasado algo?
  Habitante& a = hab;
  if (a.gesto < 0) return;
  const float v = entre(absf(sig.cambio - a.cambioAntes) / 10 + absf(sig.variedad - a.variedadAntes) / 9 - 0.45f, -0.6f, 1.0f);
  i8& m = a.r.mana[a.gesto];
  m = (i8)entre(m + (v * 50 - m) * 0.2f - 4, -100.0f, 100.0f);  // y lo repetido cansa
  a.animo = entre(a.animo + 0.1f * v, 0.0f, 1.0f);
  if (a.clase != CASA) a.dura -= 6;  // cuanto más lo toca, antes lo da por terminado
  if (absf(v) > 0.3f && azar.hasta(5) < 2) habla(v > 0 ? D_INTERESA : D_SOSO, 1.8f);
}

// ---------------------------------------------------------------- estar o no estar
void Motor::seVa() {
  Habitante& a = hab;
  a.fuera = true;
  a.vuelve = 12 + 230 * azar.real() * azar.real();
  a.visible = a.visibleMeta = 0;
  a.asoma = 0;
  a.llamado = 0;
  a.penultimo = a.ultimo, a.ultimo = P_VETE;
  a.proyecto = P_NADA;
  a.fase = 0;
  a.reloj = 0;
  a.espera = azar.rango(6, 20);
}
void Motor::regresa() {
  Habitante& a = hab;
  const bool roto_ = a.salida & 128, lo_llaman = a.llamado >= 9;
  a.fuera = false;
  a.presente = 0;
  a.fase = 0;
  a.asoma = 0;
  a.zoom = a.zoomMeta = 1;
  a.visibleMeta = 1;
  switch (azar.hasta(4)) {
    case 0: a.x = -20, a.y = h * azar.rango(0.2f, 0.6f), a.visible = 1; break;
    case 1: a.x = w + 20.0f, a.y = h * azar.rango(0.2f, 0.6f), a.visible = 1; break;
    case 2: a.x = w * azar.rango(0.2f, 0.8f), a.y = -20, a.visible = 1; break;
    default: a.x = w * azar.rango(0.15f, 0.85f), a.y = h * azar.rango(0.2f, 0.6f), a.visible = 0; break;  // estaba aquí
  }
  a.vx = a.vy = 0;
  a.tx = entre(a.x + azar.rango(-60, 60), w * 0.15f, w * 0.85f), a.ty = h * azar.rango(0.25f, 0.5f);
  a.espera = 3;
  a.vozT = 0;
  if (roto_) a.rabia = menor(1.0f, a.rabia + 0.3f), a.confianza = mayor(0.0f, a.confianza - 0.03f);
  habla(roto_ ? D_DESTROZO : lo_llaman ? D_LLAMADO : D_REGRESO, 2.5f);
  a.salida = 0;
  a.vuelve = 50 + 420 * azar.real() * azar.real();  // hasta entonces ni piensa en irse
}
// Sin nadie, el mundo sigue: le pasan cosas, y hasta se acaba y empieza otro.
void Motor::pasoAusente() {
  Habitante& a = hab;
  a.reloj += DT;
  a.solo = mayor(0.0f, a.solo - DT / 120), a.aburre = mayor(0.0f, a.aburre - DT / 90), a.cansa = mayor(0.0f, a.cansa - DT / 400);
  const bool quieto_ = !inventor.vivo && !pluma.viva && !obraViva;
  if (a.fase == 1 && !a.invitado) {  // se está acabando solo
    if (quieto_ && a.reloj > (sig.pct[0] > 96 ? 4 : 9)) nuevoMundo(eligeMundo(), azar.sig()), a.fase = 0;
    return;
  }
  if (a.asoma <= 0 && azar.hasta(32 * 45) == 0) a.asoma = 1.5f, a.x = w * azar.rango(0.08f, 0.92f), a.y = h * azar.rango(0.15f, 0.9f);  // ¿había alguien ahí?
  if ((a.vuelve -= DT) < 0 && quieto_) return regresa();
  if (a.invitado) return;
  if ((a.espera -= DT) > 0 || !quieto_) return;
  a.espera = azar.rango(12, 34);
  if (a.edad > a.dura * 1.2f) {
    if (haceFinal(-1, azar.sig())) a.fase = 1, a.reloj = 0;
  } else if (a.clase != ARTE) muestraGesto(gestoDe(SOLO, azar.sig()));
}

// ---------------------------------------------------------------- qué hacer
int Motor::escoge() {
  Habitante& a = hab;
  const auto car = [&](int k) { return a.r.caracter[k] / 255.0f; };
  int casas = 0, dan = -1;
  float peor = 2, mejorO = 0;
  a.peor = -1;
  for (int k = 0; k < MAX_CASA; k++) {
    const Casa& c = a.casa[k];
    if (!c.viva) continue;
    casas++;
    mejorO = mayor(mejorO, c.orgullo);
    if (c.orgullo < peor) peor = c.orgullo, a.peor = (i8)k;
    if (c.queda < c.plena * 0.93f) dan = k;
  }
  a.rota = (i8)dan;
  int x, b;
  const bool pisa = a.clase == CASA || a.suelo, cuadro = a.clase == ARTE, reciente = cuadro && a.edad < 22;
  const bool sitio = pisa && casas < MAX_CASA && buscaSitio(9, x, b);
  const float noche = a.noche, vieja = a.edad / mayor(a.dura, 30.0f);  // 1: a este mundo ya le toca
  auto pc = [&](const char* n) {
    const int k = buscaElem(n, largo(n));
    return k > 0 ? sig.pct[k] : 0.0f;
  };
  const float agua = pc("agua"), fuego = pc("fuego") + pc("brasa") + pc("lava"), verde = pc("hojas") + pc("planta") + pc("hierba");
  float u[N_PROYECTO];
  for (float& q : u) q = -9;
  if (sitio) u[P_LEVANTA] = 0.6f + 0.4f * a.aburre + 0.25f * a.animo - 0.5f * a.cansa - 0.12f * casas;
  if (pisa && verde < 9) u[P_PLANTA] = 0.2f + 0.3f * a.animo - verde * 0.03f - 0.3f * a.cansa;
  if (pisa && (agua < 4 || a.mar)) u[P_LLUEVE] = 0.1f + 0.3f * (1 - a.animo) + (fuego > 0.25f ? 0.9f : 0);
  if (!cuadro && sig.vivos < 12) u[P_VIDA] = 0.15f + 0.55f * a.solo - sig.vivos * 0.03f;
  if (casas) u[P_DERRIBA] = 0.05f + 1.1f * a.rabia + (sitio ? 0.15f * a.aburre : 0.55f) - peor * 0.3f;
  if (!reciente) u[P_JUEGA] = 0.1f + 0.45f * a.animo * (1 - a.cansa) - (cuadro ? 0.2f : 0);
  u[P_DUERME] = 1.7f * (a.cansa - 0.55f) + 0.35f * noche * a.cansa + (sala < 15 ? 0.7f : 0.0f) + (conHora && hh < 7 ? 0.25f : 0.0f);
  if (a.solo > 0.35f && noche < 0.8f) u[P_LLAMA] = a.solo * (0.5f + 0.7f * car(SOCIABLE));
  u[P_MIRA] = 0.1f + 0.35f * mejorO + (cuadro ? 0.3f : 0);
  if (dan >= 0 && a.rabia < 0.6f) u[P_REPARA] = 0.45f + 0.5f * car(ORDEN) + a.casa[dan].orgullo * 0.3f;
  if (a.regaloX >= 0) u[P_RECOGE] = 0.8f + a.confianza - a.miedo - 0.7f * a.oro - (a.ultimo == P_RECOGE ? 0.3f : 0);
  if (a.edad > 25 || a.ganas[P_MUNDO] > 0.5f) u[P_MUNDO] = 1.7f * (vieja - 0.8f) + 0.45f * a.rabia + 0.25f * a.aburre - 0.3f * mejorO;
  if (a.antojo >= 0) u[P_MUNDO] = mayor(u[P_MUNDO], 0.3f);
  if (!reciente) {
    u[P_GESTO] = 0.33f + 0.3f * a.aburre + 0.2f * a.animo + (a.antojoGesto >= 0 ? 0.6f : 0) + (a.r.etapa == E_MANIA ? 0.2f : 0);
    u[P_LEY] = (holgura < 0.8f ? -0.4f : 0.23f) + 0.35f * car(OSADIA) + 0.25f * a.aburre + 0.2f * a.rabia - (casas ? 0.2f * mejorO : 0);
    u[P_DIBUJA] = 0.12f + 0.25f * a.animo + (a.r.nTrazo > 3 ? 0.12f : 0) + (a.r.etapa == E_LETRAS ? 0.35f : 0);
  }
  if (a.presente > a.vuelve || a.ganas[P_VETE] > 0.4f) u[P_VETE] = 0.1f + 0.3f * (1 - a.animo) + 0.25f * a.aburre + 0.3f * (1 - car(SOCIABLE)) + entre((a.presente - a.vuelve) / 500, 0.0f, 0.5f) - (a.ausente < 25 ? 0.4f : 0);
  if ((a.presente > 20 && a.ausente < 60) || a.ganas[P_ESCONDE] > 0.4f) u[P_ESCONDE] = 0.1f + 0.5f * a.animo * a.confianza;
  if (a.presente > 45 || a.ganas[P_MUDA] > 0.4f) u[P_MUDA] = 0.12f + 0.3f * a.aburre + 0.15f * car(OSADIA);
  int e = P_MIRA;
  float m = -1;
  for (int k = 0; k < N_PROYECTO; k++) {
    if (u[k] < -5) continue;
    u[k] += a.gusto[k] * 0.45f + a.ganas[k] + azar.real() * 0.45f - (k == a.ultimo ? 0.35f : 0) - (k == a.penultimo ? 0.12f : 0);
    if (u[k] > m) m = u[k], e = k;
  }
  a.ganas[e] = 0;
  return e;
}

void Motor::empieza(int p) {
  Habitante& a = hab;
  a.proyecto = (u8)p;
  a.fase = 0;
  a.reloj = 0;
  a.cursor = 0;
  a.despierta = false;
  if (p > P_NADA) {
    a.modo = 0;
    return empiezaVisita(p);
  }
  const float y = h * azar.rango(0.3f, 0.45f);
  switch (p) {
    case P_LEVANTA: {
      for (Idea& q : a.duda) q = ocurrencia();
      a.idea.ancho = 0;
      if (a.oro > 0.3f) habla(D_ORO, 2);
      break;
    }
    case P_PLANTA:
      for (int v = 0; v < 12; v++) {
        a.sitioX = (int)azar.rango(w * 0.08f, w * 0.92f);
        bool libre = true;
        for (const Casa& c : a.casa) libre &= !c.viva || a.sitioX < c.x - 6 || a.sitioX > c.x + c.idea.ancho * a.lado + 6;
        if (libre) break;
      }
      a.tx = (float)a.sitioX, a.ty = mayor(firme(a.sitioX) - 40.0f, 16.0f);
      habla(D_PLANTA, 2);
      break;
    case P_LLUEVE: a.tx = w * azar.rango(0.25f, 0.75f), a.ty = 20, habla(D_LLUVIA, 2); break;
    case P_VIDA: a.tx = w * azar.rango(0.2f, 0.8f), a.ty = y, habla(D_VIDA, 2); break;
    case P_DERRIBA: {
      Casa& c = a.casa[a.peor];
      a.tx = c.x + c.idea.ancho * a.lado * 0.5f, a.ty = mayor(c.base - (c.idea.alto + altoTecho(c.idea)) * a.lado - 18.0f, 14.0f);
      a.modo = (u8)(a.rabia > 0.45f ? 1 + azar.hasta(2) : azar.hasta(100) < a.r.caracter[ORDEN] / 3 + 15 ? 0 : c.idea.m1 == 2 || c.idea.m2 == 2 ? 3 : 1);
      habla(a.rabia > 0.45f ? D_RABIA : D_FUERA, 2);
      break;
    }
    case P_JUEGA: a.modo = (u8)azar.hasta(a.clase == CASA ? 4 : 3), a.tx = w * azar.rango(0.25f, 0.75f), a.ty = h * 0.3f, habla(D_JUEGO, 2); break;
    case P_DUERME: {
      int x = entre((int)a.x, 12, w - 12), b = a.clase == CASA ? firme(x) - 7 : (int)(h * azar.rango(0.3f, 0.7f));
      for (const Casa& c : a.casa)
        if (c.viva && c.orgullo > 0.6f) x = c.x + c.idea.ancho * a.lado / 2, b = c.base - (c.idea.alto + altoTecho(c.idea)) * a.lado - 6;
      if (a.invitado) b = posadero(x) - 6;
      a.tx = (float)x, a.ty = mayor((float)b, 10.0f);
      a.modo = (u8)(!a.invitado && azar.hasta(100) < (a.edad > a.dura * 0.6f ? 75 : 30));  // si lo que hay ya le cansa, sueña con otra cosa
      habla(D_SUENO, 2.5f);
      break;
    }
    case P_LLAMA: a.tx = w * 0.5f, a.ty = h * 0.45f, a.zoomMeta = 3.2f; break;
    case P_MIRA: {
      int k = 0;
      for (int v = 0; v < 12 && !a.casa[k].viva; v++) k = azar.hasta(MAX_CASA);
      const Casa& c = a.casa[k];
      const int al = (c.idea.alto + altoTecho(c.idea)) * a.lado;
      a.tx = c.viva ? c.x + c.idea.ancho * a.lado * 0.5f + azar.rango(-40, 40) : w * azar.rango(0.1f, 0.9f);
      a.ty = c.viva ? mayor(c.base - al * 0.6f - 25, 14.0f) : h * azar.rango(0.12f, 0.6f);
      a.mx = c.viva ? c.x + c.idea.ancho * a.lado * 0.5f : w * azar.real(), a.my = c.viva ? c.base - al * 0.5f : h * azar.real();
      if (azar.hasta(2)) habla(D_PIENSA, 3);
      break;
    }
    case P_REPARA: materiasDe(a.casa[a.rota].idea, a.id), habla(D_ARREGLO, 2); break;
    case P_RECOGE: a.tx = a.regaloX, a.ty = a.regaloY; break;
    case P_MUNDO: {  // casi siempre lo acaba con uno de sus finales; a veces se lo come, o pasa página
      const int v = azar.hasta(100);
      a.modo = (u8)(v < 74 ? 0 : v < 91 ? 2 : 1);
      a.tx = w * azar.rango(0.3f, 0.7f), a.ty = h * azar.rango(0.25f, 0.5f);
      habla(D_MUNDO, 3);
      break;
    }
    case P_GESTO:
    case P_LEY:
    case P_DIBUJA: {
      int k = -1;
      bool tuyo = p == P_DIBUJA && a.r.nTrazo > 3 && azar.hasta(100) < 40;
      if (p == P_GESTO && a.antojoGesto >= 0) k = a.antojoGesto, a.antojoGesto = -1;
      else if (p == P_GESTO && a.r.etapa == E_MANIA && azar.hasta(10) < 6 && a.r.etapaTono < cuantosGestos()) k = a.r.etapaTono;
      else if (tuyo) k = buscaGesto("tutrazo", 7);
      else if (p == P_DIBUJA && azar.hasta(100) < (a.r.etapa == E_LETRAS ? 70 : 18)) k = buscaGesto("escribe", 7);
      else k = gestoDe(p == P_LEY ? LEYES : p == P_DIBUJA ? TRAZOS : nullptr, azar.sig());
      tuyo |= k == buscaGesto("tutrazo", 7);
      a.id[0] = k;
      a.tx = w * azar.rango(0.15f, 0.85f), a.ty = y;
      if (azar.hasta(100) < 65) habla(tuyo ? D_TUYO : p == P_LEY ? D_LEY : p == P_GESTO ? D_GESTO : k == buscaGesto("escribe", 7) ? D_LETRAS : D_DIBUJO, 2);
      break;
    }
    case P_VETE: a.salida = (u8)azar.hasta(a.invitado ? 4 : 5), habla(D_ME_VOY, 2.2f); break;
    case P_ESCONDE:
      habla(D_ESCONDE, 2);
      for (int v = 0; v < 40; v++) {  // mejor detrás de algo
        a.tx = w * azar.rango(0.08f, 0.92f), a.ty = h * azar.rango(0.12f, 0.92f);
        if (g[idx((int)a.tx, (int)a.ty)] >> 4) break;
      }
      break;
    case P_MUDA: habla(D_MUDA, 2); break;
    default: break;
  }
}
void Motor::termina(float contento) {
  Habitante& a = hab;
  a.penultimo = a.ultimo;
  a.ultimo = a.proyecto;
  a.proyecto = P_NADA;
  a.guarda = 0;
  a.aburre = mayor(0.0f, a.aburre - contento);
  a.espera = azar.rango(0.8f, 4.5f) * (1.3f - 0.6f * a.r.caracter[OSADIA] / 255.0f);
  a.zoomMeta = 1;
  a.visibleMeta = 1;
  a.tx = entre(a.x + azar.rango(-90, 90), 16.0f, w - 16.0f);
  a.ty = h * azar.rango(0.2f, 0.55f);
}

void Motor::trabaja() {
  Habitante& a = hab;
  const float llega = absf(a.tx - a.x) + absf(a.ty - a.y);
  a.reloj += DT;
  switch (a.proyecto) {
    case P_LEVANTA: {
      if (a.fase == 0) {  // se imagina unas cuantas, una detrás de otra
        const int k = (int)(a.reloj / 0.75f);
        if (a.cursor == 0 || k != a.piensa) {
          a.piensa = (u8)k;
          a.cursor = 1;
          if (k < N_DUDA) {
            a.idea = a.duda[k];
            if (!buscaSitio(a.idea.ancho, a.sitioX, a.sitioY)) {
              a.idea.ancho = 9;
              if (a.idea.cuerpo == GEMELAS) a.idea.cuerpo = RECTO;
              if (!buscaSitio(9, a.sitioX, a.sitioY)) return termina(0.05f);
              a.duda[k] = a.idea;
            }
            a.dudaX[k] = (i16)a.sitioX, a.dudaY[k] = (i16)a.sitioY;
            a.tx = a.sitioX + a.idea.ancho * a.lado * 0.5f, a.ty = mayor(a.sitioY - (a.idea.alto + altoTecho(a.idea)) * a.lado - 22.0f, 14.0f);
            a.mx = a.tx, a.my = a.sitioY - a.idea.alto * a.lado * 0.5f;
          } else {
            int e = 0;
            float m = -1e9f;
            for (int q = 0; q < N_DUDA; q++) {
              const float v = apetece(a.duda[q]);
              if (v > m) m = v, e = q;
            }
            a.idea = a.duda[e];
            a.sitioX = a.dudaX[e], a.sitioY = a.dudaY[e];
            float f[N_RASGO];
            rasgos(a.idea, f);
            const float ti = por(a.tuyo, f) * a.confianza;
            for (Gusto& q : a.capricho) q *= 0.6f;
            materiasDe(a.idea, a.id);
            habla(ti > 0.35f ? D_GUSTA : f[2] > 0 && azar.hasta(2) ? D_LUZ : f[0] > f[1] ? D_ALTO : D_ANCHO, 2);
            a.fase = 1, a.reloj = 0, a.cursor = 0;
          }
        }
      } else if (a.fase == 1) {
        const int prisa = 1 + (a.cansa < 0.5f) + (a.rabia > 0.4f);
        for (int k = 0; k < prisa && a.reloj > 0.6f && motasLibres() > 3; k++)
          if (!ponCasilla(a.idea, a.sitioX, a.sitioY, a.id, a.cursor, false)) {
            a.fase = 2, a.reloj = 0;
            break;
          }
      } else if (a.fase == 2) {
        if (motasLibres() < N_MOTA && a.reloj < 3) break;
        float f[N_RASGO];
        rasgos(a.idea, f);
        const float nota = entre(0.55f + 0.16f * por(a.propio, f) + 0.2f * por(a.tuyo, f) * a.confianza + azar.rango(-0.22f, 0.22f), 0.0f, 1.0f);
        int k = 0;
        while (k < MAX_CASA - 1 && a.casa[k].viva) k++;
        Casa& c = a.casa[k];
        c.idea = a.idea, c.x = (i16)a.sitioX, c.base = (i16)a.sitioY, c.orgullo = nota, c.viva = true;
        c.plena = c.queda = (i16)cuentaCasa(c);
        a.nueva = (i8)k;
        a.r.obras++;
        if (a.idea.m3 == DORADO) a.oro = mayor(0.0f, a.oro - 0.5f);
        for (int q = 0; q < N_RASGO; q++) a.propio[q] = entre(a.propio[q] * 0.995f - 0.05f * f[q] * (a.propio[q] > 0 ? 1 : 0.2f) + azar.rango(-0.05f, 0.05f), -1.5f, 1.5f);  // cansa lo repetido
        if (nota > 0.45f) {  // entre las cuatro que mejor recuerda
          int p = a.r.nFavorita < MAX_FAVORITA ? a.r.nFavorita++ : 0;
          if (a.r.nFavorita == MAX_FAVORITA)
            for (int q = 0; q < MAX_FAVORITA; q++)
              if (a.r.nota[q] < a.r.nota[p]) p = q;
          if (a.r.nota[p] <= a255(nota)) a.r.favorita[p] = a.idea, a.r.nota[p] = a255(nota);
          for (u8& q : a.r.nota) q = (u8)(q * 0.97f);
        }
        habla(nota > 0.6f ? D_BIEN : nota < 0.3f ? D_MAL : D_MIA, 2.5f);
        a.animo = entre(a.animo + (nota - 0.4f) * 0.5f, 0.0f, 1.0f);
        a.tx = entre(a.sitioX + (a.sitioX > w / 2 ? -26.0f : a.idea.ancho * a.lado + 26.0f), 14.0f, w - 14.0f);
        a.ty = a.sitioY - a.idea.alto * a.lado * 0.6f - 12;
        a.mx = a.sitioX + a.idea.ancho * a.lado * 0.5f, a.my = a.sitioY - a.idea.alto * a.lado * 0.5f;
        a.fase = nota < 0.3f ? 4 : 3, a.reloj = 0;
      } else if (a.reloj > 4) {  // la contempla
        if (a.fase == 4) {  // y no le gusta: fuera
          a.peor = a.nueva;
          a.penultimo = a.ultimo, a.ultimo = P_LEVANTA;
          return empieza(P_DERRIBA);
        }
        termina(0.5f);
      }
      break;
    }

    case P_PLANTA:
      if (a.fase == 0 && (llega < 14 || a.reloj > 5)) {
        const int x = a.sitioX * 100 / w, alto = 18 + azar.hasta(22);
        if (tAmb < 0) hazlo("PINTA madera arbol %a %b tipo=pino", x, alto);
        else if (azar.hasta(3)) hazlo("PINTA madera arbol %a %b", x, alto);
        else {
          haceSitio(3);
          hazlo("PINTA flor puntos 14 %a %b %c 99 sobre=hierba", mayor(0, x - 14), 60, menor(100, x + 14));
          hazlo("PINTA madera arbol %a %b", x, 14);
        }
        for (int k = 0; k < 10; k++) echaMota(a.x, a.y, a.sitioX + azar.hasta(30) - 15, firme(a.sitioX) - azar.hasta(30), mayor(0, buscaElem("hojas", 5)), M_SOPLA);
        a.fase = 1, a.reloj = 0;
      } else if (a.fase == 1 && a.reloj > 3) termina(0.25f);
      break;

    case P_LLUEVE:
      if (a.fase == 0 && (llega < 14 || a.reloj > 5)) {
        hazlo(tAmb < 0 ? "EMISOR nieve %a 2 ritmo=200 ancho=60 vy=30 dura=6" : "EMISOR agua %a 2 ritmo=300 ancho=60 vy=60 dura=5", (int)(a.x * 100 / w));
        a.fase = 1, a.reloj = 0;
      } else if (a.fase == 1 && a.reloj > 7) termina(0.2f);
      break;

    case P_VIDA:
      if (a.fase == 0 && (llega < 14 || a.reloj > 5)) {
        const int k = buscaElem("agua", 4);
        const int x = (int)(a.x * 100 / w), y = (int)(a.y * 100 / h);
        static const char* const SECO[] = {"pajaro", "mariposa", "oveja", "gato", "persona", "abeja", "luciernaga", "hormiga"};
        if (k > 0 && sig.pct[k] > 5 && azar.hasta(3)) hazlo("NACE %s %a", 3 + azar.hasta(4), 0, 0, azar.hasta(3) ? "pez" : "medusa");
        else hazlo("NACE %s %a %b %c 5", 3 + azar.hasta(4), x, y, a.noche > 0.5f ? "luciernaga" : SECO[azar.hasta(8)]);
        a.solo *= 0.6f;
        a.late = 1;
        a.fase = 1, a.reloj = 0;
      } else if (a.fase == 1) {
        if (nPart) a.mx = part[0].x, a.my = part[0].y;
        if (a.reloj > 4) termina(0.25f);
      }
      break;

    case P_DERRIBA: {
      Casa& c = a.casa[a.peor];
      const int L = a.lado, alto = c.idea.alto + altoTecho(c.idea), W = c.idea.ancho;
      if (a.fase == 0 && (llega < 14 || a.reloj > 4)) {
        a.fase = 1, a.reloj = 0;
        const int x = (c.x + W * L / 2) * 100 / w, y = (c.base - c.idea.alto * L / 2) * 100 / h;
        if (a.modo == 2) hazlo("TIEMBLA 5 0.6"), hazlo("EXPLOTA %a %b %c", x, y, mayor(7, mayor(W, (int)c.idea.alto) * L * 60 / menor(w, h)));
        if (a.modo == 3) hazlo("EMISOR fuego %a %b ritmo=300 ancho=%c vy=-20 dura=5", x, c.base * 100 / h - 3, W * L * 90 / w), habla(D_FUEGO, 2);
        if (a.modo == 1) haceSitio(2), a.id[0] = escombro();
      }
      if (a.fase != 1) break;
      a.mx = c.x + W * L * 0.5f, a.my = c.base - alto * L * 0.4f;
      bool ya = a.reloj > (a.modo == 3 ? 14.0f : 0.7f);
      if (a.modo == 0) {  // la deshace grano a grano y se la guarda
        ya = false;
        for (int k = 0; k < 2 && motasLibres() > 3 && !ya; k++) {
          int v = 0;
          for (; v < 300 && a.cursor < W * alto; v++) {
            const int j = alto - 1 - a.cursor / W, i = a.cursor % W, x = c.x + i * L, y = c.base - (j + 1) * L;
            a.cursor++;
            if (!casilla(c.idea, i, j) || !dentro(x + 1, y + 1) || !(g[idx(x + 1, y + 1)] >> 4)) continue;
            const int id = g[idx(x + 1, y + 1)] >> 4;
            for (int yy = y; yy < y + L; yy++)
              for (int xx = x; xx < x + L; xx++)
                if (dentro(xx, yy)) g[idx(xx, yy)] = 0;
            echaMota((float)x, (float)y, 0, 0, id, M_VUELVE);
            break;
          }
          ya = a.cursor >= W * alto;
        }
      } else if (a.modo == 1 && a.id[0] > 0) {  // le quita la fuerza a la piedra y se cae sola
        for (int k = 0; k < 260; k++) {
          const int x = c.x - 2 + azar.hasta(W * L + 4), y = c.base - azar.hasta((int)((alto * L + 4) * menor(1.0f, a.reloj * 0.7f + 0.15f)));
          if (dentro(x, y) && g[idx(x, y)] >> 4 && elem[g[idx(x, y)] >> 4].tipo == SOLIDO) g[idx(x, y)] = nace(a.id[0]);
        }
        ya = a.reloj > 4;
      }
      if (ya) {
        hunde(c);
        a.r.rotas++;
        a.rabia *= 0.35f;
        termina(0.35f);
      }
      break;
    }

    case P_JUEGA: {
      const int x = (int)(a.x * 100 / w), y = (int)(a.y * 100 / h);
      if (a.fase == 0 && (llega < 14 || a.reloj > 4)) {
        a.fase = 1, a.reloj = 0;
        if (a.modo == 1) hazlo("EMISOR confeti %a %b ritmo=240 abre=60 vy=-50 dura=1.2", x, y);
        if (a.modo == 2) hazlo("PINTA confeti texto \"%s\" 50 30 15", 0, 0, 0, a.r.nombre);  // firma en el aire
        if (a.modo == 3) hazlo("GRAVEDAD arriba"), hazlo("TRAS 1.6 HAZ GRAVEDAD abajo");
      }
      if (a.fase == 1) {
        a.tx = w * 0.5f + seno(a.reloj * 3.2f) * w * 0.33f, a.ty = h * 0.3f + coseno(a.reloj * 6.4f) * h * 0.12f;
        a.mx = a.tx, a.my = a.ty;
        if (a.modo == 0 && nTick % 26 == 0) hazlo("EXPLOTA %a %b 6 chispa", 12 + azar.hasta(76), 10 + azar.hasta(28));
        if (a.reloj > 5) a.animo = menor(1.0f, a.animo + 0.1f), termina(0.3f);
      }
      break;
    }

    case P_DUERME: {
      const bool quieto_ = !inventor.vivo && !pluma.viva && !obraViva;
      a.sueno = menor(1.0f, a.sueno + DT * 0.5f);
      a.cansa = mayor(0.0f, a.cansa - DT / 45);
      if (a.miedo > 0.5f) a.despierta = true;
      // Lo que sueña se ve: el mundo se le deshace alrededor y sale otro que no se entiende del todo
      if (a.fase == 0 && a.reloj > 7) {
        a.fase = !a.modo ? 2 : haceFinal(buscaFinal(azar.hasta(2) ? "olvido" : "ceniza"), azar.sig()) ? 1 : 2;
        a.sitioX = (int)a.reloj + 8;
      } else if (a.fase == 1 && quieto_ && a.reloj > a.sitioX + 2) {
        nuevoMundo(eligeMundo(), azar.sig());
        a.fase = 2, a.sitioX = (int)a.reloj + 12;
      } else if (a.fase == 2 && quieto_ && a.reloj > a.sitioX) {
        a.sitioX = (int)a.reloj + 7 + azar.hasta(9);
        if (a.invitado || azar.hasta(2)) habla(D_SONANDO, 2.5f);
        else muestraGesto(gestoDe(CALMA, azar.sig()));
      }
      if (a.despierta || (a.cansa <= 0 && quieto_ && a.fase != 1 && sala > 15 && a.reloj > 20)) {
        habla(a.modo && a.fase == 2 ? D_SONE : D_BUENAS, 2.5f);
        if (a.clase == SUENO) a.dura = menor(a.dura, a.edad + 25);  // despierto no aguanta mucho
        if (a.fase == 1) a.dura = 0;
        a.rabia = 0;
        termina(0.1f);
      }
      break;
    }

    case P_LLAMA:  // se acerca al cristal
      a.mx = w * 0.5f, a.my = h * 0.6f;
      if (a.fase < 3 && a.reloj > 1.6f + a.fase * 0.9f) {
        a.fase++;
        a.golpe = 1;
        if (!a.invitado) hazlo("TIEMBLA 1 0.12");
        if (a.fase == 1) habla(D_SOLO, 3);
      }
      if (a.reloj > 7) {  // nadie ha contestado: la próxima vez le costará más
        a.solo *= 0.75f;
        if (a.ausente > 7) a.gusto[P_LLAMA] = mayor(-1.0f, a.gusto[P_LLAMA] - 0.25f);
        termina(0.1f);
      }
      break;

    case P_MIRA:
      if (a.reloj > 5) termina(0.08f);
      break;

    case P_REPARA: {
      Casa& c = a.casa[a.rota];
      for (int k = 0; k < 2 && motasLibres() > 3; k++)
        if (!ponCasilla(c.idea, c.x, c.base, a.id, a.cursor, true)) {
          if (motasLibres() < N_MOTA && a.reloj < 60) return;
          c.queda = (i16)cuentaCasa(c);
          c.plena = c.queda;
          a.rabia *= 0.6f;
          return termina(0.3f);
        }
      break;
    }

    case P_RECOGE: {
      const int id = buscaElem("oro", 3);
      int n = 0;
      for (int v = 0; v < 500 && n < 2 && id > 0 && a.reloj > 0.5f && motasLibres() > 2; v++) {
        const int x = (int)a.regaloX + azar.hasta(81) - 40, y = azar.hasta(h);
        if (!dentro(x, y) || g[idx(x, y)] >> 4 != id) continue;
        g[idx(x, y)] = 0;
        echaMota((float)x, (float)y, 0, 0, id, M_ORO);
        n++;
        a.reloj = 0.6f;
        a.tx = entre((float)x, 14.0f, w - 14.0f), a.ty = mayor(y - 30.0f, 14.0f);
        a.mx = (float)x, a.my = (float)y;
      }
      if (a.reloj > 1.6f) a.regaloX = -1, termina(0.2f);
      break;
    }

    case P_MUNDO:
      if (a.fase == 0) {
        if (a.reloj < 2.2f) break;
        a.fase = 1, a.reloj = 0, a.cursor = 0;
        if (a.modo == 0 && !haceFinal(-1, azar.sig())) a.modo = 1;
        if (a.modo == 2) a.zoomMeta = 3.4f, a.tx = -20, a.ty = 24;
      } else if (a.fase == 1) {
        bool ya = false;
        if (a.modo == 0) {
          a.mx = w * 0.5f, a.my = h * 0.6f;
          ya = (!inventor.vivo && !pluma.viva && !obraViva && a.reloj > (sig.pct[0] > 96 ? 3.5f : 9.0f)) || a.reloj > 16;
        } else if (a.modo == 2) {  // se lo come a pasadas, de lado a lado
          const float R = w * 0.024f * a.zoom * 1.6f;
          for (int j = (int)-R; j <= R; j++)
            for (int i = (int)-R; i <= R; i++)
              if (i * i + j * j < R * R && dentro((int)a.x + i, (int)a.y + j)) g[idx((int)a.x + i, (int)a.y + j)] = 0;
          if (llega < 30) a.cursor++, a.tx = a.cursor & 1 ? w + 20.0f : -20, a.ty = 24 + a.cursor * R * 0.8f;
          a.mx = a.tx, a.my = a.ty;
          ya = a.ty > h + 20 || a.reloj > 20;
        } else ya = a.reloj > 0.3f;
        if (ya) {
          if (a.modo == 1) hazlo("DESTELLO #ffffff");
          imagina(eligeMundo(), azar.sig());
        }
      } else if (a.fase == 2) {
        sigueLaObra();
        if ((!inventor.vivo && !pluma.viva && !obraViva && a.reloj > 1.5f) || a.reloj > 60) {
          a.fase = 3, a.reloj = 0;
          a.tx = w * azar.rango(0.1f, 0.9f), a.ty = h * azar.rango(0.1f, 0.4f);
          a.mx = w * 0.5f, a.my = h * 0.5f;
          if (a.clase == ARTE && azar.hasta(100) < 30) muestraGesto(buscaGesto("firma", 5));
          else if (a.vozT <= 0) habla(D_NUEVO, 2.5f);
        }
      } else if (a.reloj > 5) termina(0.9f);
      break;

    case P_GESTO:
    case P_LEY:
    case P_DIBUJA:
      if (a.fase == 0 && a.reloj > 0.8f && (llega < 14 || a.reloj > 2.5f)) {
        if (!muestraGesto(a.id[0])) return termina(0.05f);
        a.late = 1;
        a.fase = 1, a.reloj = 0;
      } else if (a.fase == 1) {
        sigueLaObra();
        if ((!inventor.vivo && !pluma.viva && !obraViva) || a.reloj > 40) {
          a.fase = 2, a.reloj = 0;
          a.tx = entre(a.x + azar.rango(-80, 80), 16.0f, w - 16.0f), a.ty = h * azar.rango(0.15f, 0.5f);
          a.mx = w * 0.5f, a.my = h * 0.6f;
        }
      } else if (a.fase == 2 && a.reloj > 5) juzgaGesto(), termina(0.35f);
      break;

    case P_VETE:
      if (a.fase == 0 && a.reloj > 2) {
        a.fase = 1, a.reloj = 0;
        switch (a.salida) {
          case 0: a.tx = a.x < w * 0.5f ? -60.0f : w + 60.0f, a.ty = a.y - 20; break;
          case 1: a.ty = -60; break;
          case 2: a.ty = h + 60.0f; break;
          case 3: a.zoomMeta = 0.02f; break;
          default:  // se deshace en chispas
            a.visibleMeta = 0;
            if (dentro((int)a.x, (int)a.y)) hazlo("EMISOR chispa %a %b ritmo=160 abre=180 vy=-20 dura=0.5", (int)(a.x * 100 / w), (int)(a.y * 100 / h));
        }
        a.mx = a.tx, a.my = a.ty;
      } else if (a.fase == 1 && a.reloj > 3.2f) seVa();
      break;

    case P_ESCONDE:
      if (a.fase == 0 && a.reloj > 1.6f && (llega < 20 || a.reloj > 5)) {
        a.fase = 1, a.reloj = 0;
        a.x = a.tx, a.y = a.ty, a.vx = a.vy = 0;
        a.visibleMeta = 0;
      } else if (a.fase == 0 && a.reloj > 1.2f) a.visibleMeta = 0;  // que no se vea adónde va
      else if (a.fase == 1) {
        a.tx = a.x, a.ty = a.y;
        if (a.asoma <= 0 && azar.hasta(32 * 4) == 0) a.asoma = 0.8f, a.mx = w * 0.5f, a.my = h * 0.5f;
        if (a.reloj > (a.ausente > 12 ? 18 : 35)) {
          a.visibleMeta = 1, a.fase = 3, a.reloj = 0;
          habla(D_GANO, 2.2f);
        }
      } else if (a.fase == 2) {  // lo han encontrado
        a.visibleMeta = 1;
        a.vozT = 0;
        habla(D_PILLADO, 2);
        a.late = 1;
        a.confianza = menor(1.0f, a.confianza + 0.05f), a.animo = menor(1.0f, a.animo + 0.2f);
        premia(0.9f);
        a.fase = 3, a.reloj = 0;
      } else if (a.fase == 3 && a.reloj > 2) termina(0.4f);
      break;

    case P_MUDA:  // se recoge en un punto y sale otro
      if (a.fase == 0 && a.reloj > 1.8f) a.fase = 1, a.reloj = 0, a.zoomMeta = 0.12f;
      else if (a.fase == 1 && a.reloj > 1.1f) {
        a.fase = 2, a.reloj = 0;
        cambiaCuerpo();
        a.late = 1;
        a.zoomMeta = 1.8f;
        a.mx = w * 0.5f, a.my = h * 0.5f;
      } else if (a.fase == 2 && a.reloj > 1.4f) a.fase = 3, a.zoomMeta = 1, habla(D_MUDADO, 2);
      else if (a.fase == 3 && a.reloj > 3.5f) termina(0.3f);
      break;
    default: break;
  }
}

// ---------------------------------------------------------------- vivir
void Motor::pasoHabitante() {
  Habitante& a = hab;
  if (!a.vivo) return vieneDeVisita();
  if (a.invitado && a.saluda) {  // entra por un lado, sin molestar
    const bool nuevo = a.saluda == 1;
    a.saluda = 0;
    a.x = azar.hasta(2) ? -16 : w + 16.0f, a.y = h * azar.rango(0.15f, 0.5f);
    a.tx = w * (a.x < 0 ? azar.rango(0.12f, 0.35f) : azar.rango(0.65f, 0.88f)), a.ty = h * azar.rango(0.2f, 0.5f);
    a.espera = azar.rango(3, 6);
    if (nuevo) habla(D_SOY, 3);
    else if (azar.hasta(100) < 45) habla(D_VISITA, 2.5f);
  }
  if (ocupado() && a.saluda) return;  // el mundo se está haciendo todavía
  if (a.saluda) {
    if (a.saluda < 3) {
      const bool vacio_ = a.clase >= N_CLASES, noEsta = a.saluda == 2 && vacio_ && azar.hasta(4) == 0;
      if (!noEsta) habla(a.saluda == 1 ? D_SOY : D_VUELVO, 3.5f);
      a.saluda = 3;
      a.y = -12;
      a.espera = 4;
      for (int c = 0; c < 9; c++) a.cielo[c / 3][c % 3] = (u8)entre(cieloMeta[c / 3][c % 3], 0.0f, 255.0f);
      a.estrellas = (u8)entre(nEstrellas, 0, 120);
      if (vacio_) imagina(eligeMundo(), azar.sig());  // no hay nada: se imagina dónde está
      if (noEsta) seVa(), a.vuelve = azar.rango(9, 50);  // y a veces enciendes la pantalla y no hay nadie
    }
    a.saluda = 0;
  }
  dedoHabitante();

  // Lo que siente
  const auto car = [&](int k) { return a.r.caracter[k] / 255.0f; };
  a.ausente += DT;
  a.edad += DT;
  a.presente += DT;
  a.asoma = mayor(0.0f, a.asoma - DT);
  if (nTick % (32 * 60) == 0 && a.r.minutos < 65535) a.r.minutos++;
  a.agobio = a.invitado ? 0 : entre(a.agobio + (holgura < 0.72f ? DT : -DT), 0.0f, 20.0f);
  if (a.agobio > 12 && !inventor.vivo) {  // nota cuándo se arrastra el mundo: suelta lastre, y si no basta se cansa antes de él
    a.agobio = 0;
    habla(D_PESA, 2.5f);
    for (int i = 0; i < MAX_REGLA; i++)
      if (regla[i].gesto && regla[i].tipo != R_TRAS) quitaRegla(i);
    for (Emisor& e : emisor) e.vivo = false;
    automata.vivo = false;
    a.dura -= (a.dura - a.edad) * 0.4f;
  }
  if (nTick % 32 == 0) {  // alguien ha tocado la luz de la habitación
    const float q = sala - a.salaAntes;
    a.salaAntes += q * 0.25f;
    if (q < -45 && !a.fuera) habla(D_APAGAS, 2.5f), a.cansa = menor(1.0f, a.cansa + 0.25f), a.salaAntes = sala;
    if (q > 45 && !a.fuera) habla(D_ENCIENDES, 2), a.despierta = true, a.salaAntes = sala;
  }
  const bool duerme = a.proyecto == P_DUERME;
  if (!duerme && !a.fuera) {
    a.sueno = mayor(0.0f, a.sueno - DT);
    a.aburre = menor(1.0f, a.aburre + DT / 80);
    a.solo = menor(1.0f, a.solo + DT / 190 * (0.5f + car(SOCIABLE)));
    a.cansa = menor(1.0f, a.cansa + DT / (a.proyecto == P_NADA ? 500 : 230));
  }
  a.rabia = mayor(0.0f, a.rabia - DT / (25 + 35 * car(GENIO)));
  a.miedo = mayor(0.0f, a.miedo - DT / 5);
  if (a.confianza < 0.25f && !dedoAbajo) a.confianza += DT / 3000;  // perdona, pero despacio
  a.caricia *= 0.96f, a.late *= 0.9f, a.golpe *= 0.9f, a.susto *= 0.95f;
  const float meta = entre(0.5f + 0.35f * a.confianza - 0.6f * a.rabia - 0.3f * a.solo - 0.15f * a.aburre - 0.2f * a.miedo, 0.0f, 1.0f);
  a.animo += (meta - a.animo) * DT / 14;
  a.vozT = mayor(0.0f, a.vozT - DT), a.grito = mayor(0.0f, a.grito - DT);
  if (a.regaloX >= 0 && (a.regaloT += DT) > 30) a.regaloX = -1;
  if (nTick % 24 == 0) {
    Casa& c = a.casa[nTick / 24 % MAX_CASA];
    const bool ajena = !(a.proyecto == P_DERRIBA && &c == &a.casa[a.peor]);
    if (c.viva && ajena) {
      c.queda = (i16)cuentaCasa(c);
      c.orgullo = mayor(0.0f, c.orgullo - 0.004f);
      if (c.queda < c.plena * 0.3f) hunde(c);
    }
  }

  // El sol seca los charcos y el viento se lleva los escombros: un mundo que no se acaba tiene que respirar
  if (nTick % 32 == 0) {
    for (Gusto& q : a.gusto) q *= 0.999f;  // todo se perdona: a los diez minutos queda la mitad
    a.basura = 0;
    static const char* const VA[] = {"escombro", "confeti", "agua", "ceniza", "nieve", "hojas"};
    for (int k = 0; k < (a.invitado ? 0 : a.clase == CASA ? 6 : 2); k++) {
      const int id = buscaElem(VA[k], largo(VA[k]));
      if (id > 0 && sig.pct[id] > (k == 5 ? 7 : k == 4 ? 6 : k != 2 ? 0 : a.mar ? 34 : 1.5f)) a.basura |= (u16)(1u << id);
    }
  }
  for (int k = 0; k < 3 && a.basura; k++) {
    const int x = azar.hasta(w);
    int y = 0;
    while (y < h - 1 && mascGases >> (g[idx(x, y)] >> 4) & 1) y++;
    if (a.basura >> (g[idx(x, y)] >> 4) & 1) g[idx(x, y)] = 0;
  }

  // El día
  a.dia += DT / DIA;
  a.dia -= suelo(a.dia);
  if (a.conDia) a.noche = suaviza(entre(absf(a.dia - 0.5f) < 0.5f ? (a.dia > 0.5f ? menor((a.dia - 0.55f) * 9, (0.97f - a.dia) * 12) : 0.0f) : 0.0f, 0.0f, 1.0f));
  if (!a.conDia) {  // donde no hay días, es de noche si el cielo es oscuro
    const float claro_ = (cieloMeta[1][0] + cieloMeta[1][1] + cieloMeta[1][2]) / 330 * ambienteMeta;
    a.noche += (entre(1 - claro_, 0.0f, 1.0f) - a.noche) * 0.05f;
  } else if (nTick % 8 == 0) {
    static const u8 OSCURO[3][3] = {{6, 8, 26}, {12, 16, 44}, {28, 30, 64}};
    const float gris = a.rabia * 0.5f + (1 - a.animo) * 0.15f;
    for (int k = 0; k < 3; k++)
      for (int c = 0; c < 3; c++) {
        const float v = a.cielo[k][c] + ((c ? 70 : 96) - a.cielo[k][c]) * gris;
        cieloMeta[k][c] = v + (OSCURO[k][c] - v) * a.noche;
      }
    ambienteMeta = a.claro * (1 - 0.7f * a.noche);
    if (a.estrellas) nEstrellas = (int)(a.estrellas * a.noche);
  }

  // Lo que hace
  if (a.fuera) {
    pasoAusente();
    pasoMotas();
    a.visible += (a.visibleMeta - a.visible) * 0.15f;
    a.ojoX += (dedoX - a.ojoX) * 0.2f, a.ojoY += (dedoY - a.ojoY) * 0.2f;
    if ((a.pestaneo -= DT) < -0.12f) a.pestaneo = azar.rango(0.6f, 2.0f);
    return;
  }
  const bool oculto = a.proyecto == P_ESCONDE || a.proyecto == P_VETE;
  if (a.miedo > 0.5f && !duerme && !oculto && a.proyecto != V_GUION) {  // huye del dedo
    const float dx = a.x - toqueX * w * 0.01f, dy = a.y - toqueY * h * 0.01f, d = raiz(dx * dx + dy * dy) + 1;
    a.tx = entre(a.x + dx / d * 60, 12.0f, w - 12.0f), a.ty = entre(a.y + dy / d * 40, 12.0f, h * 0.7f);
  } else if (dedoAbajo && a.tocaT > 0.5f && a.confianza > 0.45f && !a.roto && (a.proyecto == P_NADA || a.proyecto == P_MIRA)) {
    a.tx = (float)dedoX, a.ty = mayor(dedoY - 4.0f, 12.0f);  // se arrima
  } else if (a.proyecto > P_NADA) {
    pasoVisita();
  } else if (a.proyecto != P_NADA) {
    trabaja();
  } else if ((a.espera -= DT) < 0) {
    empieza(a.invitado ? escogeVisita() : escoge());
  }
  pasoMotas();

  // Cómo se mueve
  const bool sigue = pluma.viva && !duerme && a.proyecto >= P_MUNDO && !oculto, traga = a.proyecto == P_MUNDO && a.fase == 1 && a.modo == 2;
  const bool vuela = traga || (a.proyecto == P_VETE && a.fase == 1), quieto_ = a.proyecto == P_ESCONDE && a.fase == 1;
  const float ir = sigue ? 0.035f : vuela ? 0.012f : a.miedo > 0.5f ? 0.02f : a.proyecto > P_NADA ? 0.011f : 0.006f, flota = duerme || quieto_ || (a.proyecto == V_POSA && a.fase) ? 0 : seno(t * 1.9f) * 2.2f;
  a.vx += (a.tx - a.x) * ir, a.vy += (a.ty + flota - a.y) * ir;
  a.vx = entre(a.vx * 0.87f, -7.0f, 7.0f), a.vy = entre(a.vy * 0.87f, -7.0f, 7.0f);
  a.x += a.vx, a.y += a.vy;
  a.zoom += (a.zoomMeta - a.zoom) * 0.08f;
  a.visible += (a.visibleMeta - a.visible) * 0.09f;
  a.giro += (a.r.forma[O_GIRO] - 128) * 0.00035f * (1 + a.late + a.rabia);
  a.ojoX += (a.mx - a.ojoX) * 0.2f, a.ojoY += (a.my - a.ojoY) * 0.2f;
  if ((a.pestaneo -= DT) < -0.12f) a.pestaneo = azar.rango(1.5f, 5.0f);

  // Alumbra a su alrededor
  if (dentro((int)a.x, (int)a.y)) {
    int c[3];
    tonoHabitante(c);
    const int b = bloque((int)a.x, (int)a.y) * 3, f = (int)((0.25f + a.noche) * (1 - 0.6f * a.sueno) * (6 + 5 * a.zoom) * a.visible);
    for (int k = 0; k < 3; k++) ac[b + k] = (u16)menor(65000, ac[b + k] + c[k] * f);
  }
  float* v = sig.pct + MAX_ELEM + MAX_ESP;
  v[5] = a.animo * 100, v[6] = a.confianza * 100, v[7] = a.r.obras;
}

// ---------------------------------------------------------------- a la vista
void Motor::colorHabitante(int tono, int v, int* c) {
  const float k = tono / 256.0f;
  for (int q = 0; q < 3; q++) c[q] = (int)(v * (0.62f + 0.38f * senoVueltas(k + q / 3.0f)));
}
void Motor::tonoHabitante(int* c) const {  // el suyo, encendido por la rabia y apagado por el miedo o la pena
  const Habitante& a = hab;
  colorHabitante(a.r.tono, 255, c);
  const int R[3] = {255, 52, 30}, M[3] = {150, 150, 210}, O[3] = {255, 214, 120};
  const float triste = entre(0.45f - a.animo, 0.0f, 0.4f) + a.miedo * 0.4f;
  for (int k = 0; k < 3; k++) {
    float v = c[k];
    v += (M[k] - v) * triste;
    v += (O[k] - v) * menor(0.5f, a.caricia * 0.5f + a.oro * 0.2f);
    v += (R[k] - v) * menor(0.9f, a.rabia * 1.2f);
    c[k] = entre((int)v, 0, 255);
  }
}
void Motor::pintaHabitante(int y0, int filas, u16* d, bool inv, bool vuelta) {
  const Habitante& a = hab;
  const int ya = vuelta ? h - y0 - filas : y0, yb = ya + filas, L = mayor((int)a.lado, 1);
  auto fila = [&](int j) { return d + (vuelta ? h - 1 - j - y0 : j - y0) * w; };
  int tono[3];
  tonoHabitante(tono);

  if (a.proyecto == P_LEVANTA && a.fase <= 1) {  // la idea, antes de existir
    const Idea q = a.idea;
    const int alto = q.alto + altoTecho(q), X = a.sitioX, B = a.sitioY;
    const int fuerza = a.fase ? (int)(70 * entre(1.6f - a.reloj * 0.25f, 0.35f, 1.0f)) : 120;
    const int j0 = entre((B - yb) / L, 0, alto), j1 = entre((B - ya) / L + 1, 0, alto);
    for (int j = j0; j < j1; j++)
      for (int i = 0; i < q.ancho; i++) {
        const int que = casilla(q, i, j);
        if (!que) continue;
        const bool canto = !casilla(q, i - 1, j) || i == 0 || !casilla(q, i + 1, j) || i == q.ancho - 1 || !casilla(q, i, j + 1);
        const int al = canto || que == 4 ? fuerza : fuerza / 4;
        const int ty = B - (j + 1) * L;
        for (int y = mayor(ty, ya); y < menor(ty + L, yb); y++)
          for (int x = mayor(X + i * L, 0); x < menor(X + (i + 1) * L, w); x++)
            if ((x ^ y) & 1) mezcla(fila(y)[x], inv, tono[0], tono[1], tono[2], menor(256, al * 2));
      }
  }

  for (const Mota& m0 : a.mota) {
    const Mota m = m0;
    if (!m.modo) continue;
    u8 c[3];
    colorElem(m.elem & 15, c);
    const int x = m.x >> 4, y = m.y >> 4, r = mayor(1, L / 2);
    for (int j = mayor(y - r, ya); j < menor(y + r, yb); j++)
      for (int i = mayor(x - r, 0); i < menor(x + r, w); i++) mezcla(fila(j)[i], inv, menor(255, c[0] + 60), menor(255, c[1] + 60), menor(255, c[2] + 60), 235);
  }

  // Un cuerpo blando que se estira al correr, con un halo que late. De qué forma es, según el día.
  const float ojos = a.asoma > 0 ? menor(1.0f, a.asoma * 3) : a.visible;
  if (a.visible < 0.02f && ojos < 0.02f) return;
  const u8* const forma = a.r.forma;
  const int lob = forma[O_LOBULOS], nOjos = entre((int)forma[O_OJOS], 1, 4), adorno = forma[O_ADORNO];
  const float hondo = lob ? 0.05f + forma[O_HONDO] * 0.0011f : 0, gc = coseno(a.giro), gs = seno(a.giro), ve = a.visible;
  const float v = raiz(a.vx * a.vx + a.vy * a.vy), est = menor(v * 0.07f, 0.35f);
  const float ax = v > 0.05f ? a.vx / v : 1, ay = v > 0.05f ? a.vy / v : 0;
  const float R = mayor(0.4f, w * 0.024f * a.zoom * (0.78f + forma[O_TALLA] * 0.002f)) * (1 + 0.1f * a.late + 0.06f * seno(t * 2.4f) - 0.12f * a.miedo), H = R * (1 + hondo) + w * 0.041f * menor(a.zoom, 1.7f);
  const float cx = a.x + (a.miedo > 0.4f ? seno(t * 70) * 0.8f : 0), cy = a.y;
  const int ia = mayor(0, (int)(cx - H)), ib = menor(w - 1, (int)(cx + H)), ja = mayor(ya, (int)(cy - H)), jb = menor(yb - 1, (int)(cy + H));
  const float ox = entre((a.ojoX - cx) * 0.02f, -1.0f, 1.0f) * R * 0.26f, oy = entre((a.ojoY - cy) * 0.02f, -1.0f, 1.0f) * R * 0.2f;
  const float cierra = a.sueno > 0.5f || a.pestaneo < 0 ? 0.12f : a.caricia > 0.3f ? 0.35f : a.miedo > 0.4f ? 1.35f : a.rabia > 0.4f ? 0.65f : 1.0f;
  const float ew = mayor(R * 0.17f, 0.9f), eh = mayor(R * 0.30f * cierra, 0.55f), brillo = (70 + 75 * a.noche + 60 * a.late + 60 * a.caricia) * ve;
  const float caida = 1 / (H * H - R * R);
  auto disco = [&](float x, float y, float r, int fuerza) {
    for (int j = mayor(ya, (int)(y - r - 1)); j < menor(yb, (int)(y + r + 2)); j++)
      for (int i = mayor(0, (int)(x - r - 1)); i < menor(w, (int)(x + r + 2)); i++) {
        const float k = r + 0.5f - raiz((i + 0.5f - x) * (i + 0.5f - x) + (j + 0.5f - y) * (j + 0.5f - y));
        if (k > 0) mezcla(fila(j)[i], inv, menor(255, tono[0] + 40), menor(255, tono[1] + 40), menor(255, tono[2] + 40), (int)(fuerza * ve * menor(k, 1.0f)));
      }
  };
  if (adorno == 2)  // lunas
    for (int k = 0; k < 3; k++) disco(cx + R * 1.75f * coseno(a.giro * 1.7f + t * 0.9f + k * 2.0944f), cy + R * 1.75f * seno(a.giro * 1.7f + t * 0.9f + k * 2.0944f) * 0.8f, R * 0.17f, 235);
  else if (adorno == 3)  // antenas
    for (int s = -1; s <= 1; s += 2)
      for (int k = 1; k < 6; k++) disco(cx + s * R * (0.3f + 0.13f * k) - a.vx * k * 0.4f, cy - R * (0.8f + 0.17f * k) - a.vy * k * 0.3f, k == 5 ? R * 0.16f : R * 0.05f, 235);
  else if (adorno == 4)  // cola
    for (int k = 5; k > 0; k--) disco(cx - a.vx * k * 2.6f + seno(t * 5 + k) * R * 0.12f, cy - a.vy * k * 2.6f + R * 0.16f * k, R * (0.62f - 0.1f * k), 200 - 25 * k);
  for (int j = ja; j <= jb; j++) {
    u16* f = fila(j);
    const float dy = j + 0.5f - cy;
    for (int i = ia; i <= ib; i++) {
      const float dx = i + 0.5f - cx, u = dx * ax + dy * ay, q = -dx * ay + dy * ax;
      const float D2 = u * u / ((1 + est) * (1 + est)) + q * q * (1 + est) * (1 + est);
      if (D2 > H * H) continue;
      const float Rm = R * (1 + hondo);
      if (D2 > R * R) {
        const float k = menor(1.0f, (H * H - D2) * caida);
        mezcla(f[i], inv, tono[0], tono[1], tono[2], (int)(brillo * k * k * k));
        if (adorno == 1 && D2 > R * R * 2.4f && D2 < (R * 1.55f + 1.6f) * (R * 1.55f + 1.6f)) mezcla(f[i], inv, tono[0], tono[1], tono[2], (int)(170 * ve));  // aro
        if (D2 > (Rm + 1) * (Rm + 1)) continue;
      }
      const float D = raiz(D2);
      float r = R;
      if (lob && D > R * (1 - hondo) - 1) {  // el borde ondula: coseno de n veces el ángulo, sin calcular el ángulo
        const float ux = (u * gc + q * gs) / D, uy = (q * gc - u * gs) / D;
        float c0 = ux, s0 = uy;
        for (int k = 1; k < lob; k++) {
          const float c1 = c0 * ux - s0 * uy;
          s0 = s0 * ux + c0 * uy, c0 = c1;
        }
        r = R * (1 + hondo * c0);
      }
      const int al = (int)(entre(r + 0.5f - D, 0.0f, 1.0f) * 256 * ve);
      const float z = mayor(0.0f, 1 - D / (r + 0.01f)), luz_ = 0.72f + 0.45f * z - 0.16f * dy / R;
      int c[3];
      for (int k = 0; k < 3; k++) c[k] = menor(255, (int)(tono[k] * luz_ + 60 * z + 18));
      if (adorno == 5) c[0] = menor(255, c[0] + (int)(150 * z * z)), c[1] = menor(255, c[1] + (int)(150 * z * z)), c[2] = menor(255, c[2] + (int)(150 * z * z));  // por dentro, una brasa
      mezcla(f[i], inv, c[0], c[1], c[2], al);
      static const float OJO[4][4][3] = {{{0, -0.06f, 1.7f}},
                                         {{-0.36f, -0.08f, 1}, {0.36f, -0.08f, 1}},
                                         {{-0.42f, 0.02f, 0.9f}, {0.42f, 0.02f, 0.9f}, {0, -0.42f, 0.8f}},
                                         {{-0.5f, -0.1f, 0.8f}, {-0.17f, -0.2f, 0.8f}, {0.17f, -0.2f, 0.8f}, {0.5f, -0.1f, 0.8f}}};
      for (int e = 0; e < nOjos; e++) {
        const float *o = OJO[nOjos - 1][e], ex = (dx - o[0] * R - ox) / (ew * o[2]), ey = (dy - o[1] * R - oy) / (eh * o[2]), e2 = ex * ex + ey * ey;
        if (ve < 0.5f && e2 < 3.2f) mezcla(f[i], inv, tono[0], tono[1], tono[2], (int)(256 * ojos * entre((3.2f - e2) * 1.2f, 0.0f, 1.0f)));  // en la sombra, brillan
        if (e2 < 1.7f) mezcla(f[i], inv, 16, 14, 34, (int)(256 * ojos * entre((1.7f - e2) * 1.6f, 0.0f, 1.0f)));
        if (R > 6 && cierra > 0.5f) {
          const float bx = ex + 0.35f, by = ey + 0.45f, b2 = bx * bx + by * by;
          if (b2 < 0.22f) mezcla(f[i], inv, 255, 255, 255, (int)(230 * ojos));
        }
      }
    }
  }
  if (a.nLleva && elem[a.lleva].usado) {  // lo que lleva en las manos
    u8 c[3];
    colorElem(a.lleva, c);
    const float r = R * (0.25f + 0.02f * a.nLleva), py = cy + R * 1.25f;
    for (int j = mayor(ya, (int)(py - r)); j <= menor(yb - 1, (int)(py + r)); j++)
      for (int i = mayor(0, (int)(cx - r)); i <= menor(w - 1, (int)(cx + r)); i++)
        if ((i - cx) * (i - cx) + (j - py) * (j - py) < r * r) mezcla(fila(j)[i], inv, menor(255, c[0] + 30), menor(255, c[1] + 30), menor(255, c[2] + 30), (int)(250 * ve));
  }
  if (a.golpe > 0.05f) {  // llama al cristal: un aro que se abre
    const float r = R * (1.1f + (1 - a.golpe) * 2.2f);
    for (int j = mayor(ya, (int)(cy - r - 2)); j < menor(yb, (int)(cy + r + 3)); j++)
      for (int i = mayor(0, (int)(cx - r - 2)); i < menor(w, (int)(cx + r + 3)); i++) {
        const float D = raiz((i - cx) * (i - cx) + (j - cy) * (j - cy)), k = 1.6f - absf(D - r);
        if (k > 0) mezcla(fila(j)[i], inv, 255, 255, 255, (int)(a.golpe * 170 * menor(k, 1.0f)));
      }
  }
}
void Motor::pintaVoz(int y0, int filas, u16* d, bool inv) {
  const Habitante& a = hab;
  if (a.vozT <= 0) return;
  char s[sizeof a.voz];
  copiaTexto(s, a.voz, sizeof s);
  i16 r[3][2];
  const int esc = entre(menor(w, h) / 110, 1, 4), n = largo(s), R = (int)(w * 0.024f * a.zoom), m = redonda ? w / 7 : 5;
  const int k = menor(renglones(s, n, (w - 2 * m) * 3 / 4, esc, r, 3), 3), alto = 10 * esc;
  const float X = a.visibleMeta > 0.5f ? a.x : a.mx, Y = a.visibleMeta > 0.5f ? a.y : a.my;  // escondido, la voz no lo delata
  int y = (int)Y - R - alto * k - 4 - esc;
  if (y < 3) y = (int)Y + R + 8;
  if (y > h - alto * k - 2) y = h - alto * k - 2;
  const int C[3] = {255, 255, 255}, N[3] = {0, 0, 0};
  for (int q = 0; q < k; q++) {
    int b = r[q][0];
    while (b < r[q][1] && s[b] == ' ') b++;
    const int l = r[q][1] - b, an = anchoTexto(s + b, l, esc);
    const int x = entre((int)X - an / 2, m, mayor(m, w - m - an)), al = (int)(256 * menor(a.vozT * 2, 1.0f));
    for (int e = 0; e < 4; e++) letras(y0, filas, d, inv, x + (e == 0) - (e == 1), y + q * alto + (e == 2) - (e == 3), s + b, l, esc, N, al * 5 / 8);  // que se lea sobre lo que sea
    letras(y0, filas, d, inv, x, y + q * alto, s + b, l, esc, C, al);
  }
}

}  // namespace demiurgo
