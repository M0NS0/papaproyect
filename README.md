# papaproyect · Demiurgo

Un universo en la pantalla de un ESP32. Cada píxel es un átomo: cae, fluye, arde, crece o nada porque obedece unas leyes, y esas leyes las escribe una IA mientras tú miras. La IA no dibuja nada. Dicta la física y deja que pase.

![Seis universos en marcha](docs/demiurgo.webp)

Puedes pedirle lo que quieras («un faro en plena tormenta», «un reloj hecho de hormigas», «que llueva oro»), tocar la pantalla, contestar a sus preguntas o dejarla sola: sigue inventando, y si se va la WiFi la placa continúa por instinto.

## Probarlo sin placa ni IA

Abre `web/index.html` en el navegador. Es el mismo motor que corre en el ESP32, con treinta y tres universos que se pueden tocar, inclinar y reescribir. No necesita conexión ni IA.

## Ponerlo en la placa

### La amarilla, desde el navegador

La ESP32-2432S028 («Cheap Yellow Display»), con uno o con dos puertos USB, se graba sin instalar nada:

1. Descarga [`instalador/demiurgo-instalador.html`](instalador/demiurgo-instalador.html) en un ordenador (en GitHub, con la flecha de descarga de arriba a la derecha) y ábrelo con Chrome o Edge.
2. Conecta la placa con un cable USB de datos, que muchos solo cargan. Al puerto USB-C de la placa hay que llegar con un cable que acabe en USB grande: de USB-C a USB-C no funciona.
3. Sigue los pasos. Graba el programa, comprueba contigo que la pantalla se ve y se toca bien, y le da tu WiFi.

### Las demás, con PlatformIO

Hacen falta un ESP32 con pantalla en color, un cable USB de datos y [PlatformIO](https://platformio.org/install/cli) (`pip install platformio`).

```sh
cd firmware
pio run -e auto -t upload
```

Cambia `auto` por el perfil de tu placa:

| Perfil | Placa |
|---|---|
| `auto` | Un ESP32 con pantalla que LovyanGFX reconoce sola: M5Stack, TTGO T-Display, WT32-SC01… |
| `auto-s3` | Lo mismo con ESP32-S3 y PSRAM |
| `suelta` | Un ESP32 y una pantalla SPI cableada por ti. Los pines se ponen en `firmware/platformio.ini` |
| `redonda` | Lo mismo, con una GC9A01 redonda de 240 × 240 |
| `cyd` | La amarilla, si prefieres compilarla. Después, `python3 instalador/construir.py` hace otro instalador |

### Si se ve raro

Pulsa BOOT en los diez primeros segundos y saldrá una carta de ajuste. En ella, un toque de BOOT cambia los colores, un segundo cambia la postura y tres segundos calibran el dedo. La placa se acuerda. Si la amarilla se queda en blanco o en negro, `!panel` prueba el otro modelo de pantalla ([por USB](#hablar-con-la-placa-por-usb)).

### Lo que hace

La placa ya funciona sola. Va pasando por los universos que lleva dentro y los altera a su aire.

- **Dedo**: vierte, empuja o hace estallar lo que toque en cada universo.
- **Corazón**: el dedo quieto dos segundos. Si hay una mente, aprende de él; si no, le alegra el día a quien vive ahí.
- **Botón BOOT**: un toque pasa a otro universo. Mantenerlo un segundo hace que ocurra algo. Seis segundos abren la configuración de la WiFi.
- **WiFi**: encenderla es lo que más corriente pide. Si con tu cable se queda corta, sigue sin WiFi y lo dice en la pantalla. Prueba con otro cable.
- **Lo que tenga la placa**: con acelerómetro, el agua cae hacia donde inclinas. En la amarilla, el led de detrás toma el color del universo, y el sensor de luz nota si apagas la habitación.

## Darle una mente

Sin mente, quien vive en la pantalla va por instinto: mira, comenta y se mueve, pero no piensa. Con ella, detrás está Claude. Ve una foto de la pantalla, sabe qué has hecho, inventa universos y se pasea por ellos.

La forma buena es la primera, con Claude Code en tu ordenador: actúa sola y vale el plan que ya tengas de Claude (Pro, Max…). Las otras son para pedir mundos desde una conversación, para probar con Gemini o para pagar por uso.

### Con Claude Code en tu ordenador

1. Descarga el proyecto (en GitHub, Code y luego Download ZIP) y extrae todo.
2. Instala [Claude Code](https://code.claude.com/docs/en/setup) y [Node](https://nodejs.org), y entra en Claude Code con tu cuenta una vez. En Windows se instala desde PowerShell con `irm https://claude.ai/install.ps1 | iex`, y se entra con `claude auth login`.
3. En Windows, doble clic en `Demiurgo.cmd`. En Mac o Linux, `cd cerebro && ABRE=1 npm start`, o `npm install && ABRE=1 npm run cable` si la placa va por cable.

Se abre una página y la placa aparece en ella sola, por WiFi o por cable. Si el cortafuegos de Windows pregunta, permite las redes privadas. Deja la ventana abierta mientras quieras que piense; al cerrarla, la placa sigue por instinto.

**Sin placa.** Si está apagada o no tienes, la IA vive en la página, con lo mismo que allí: ideas propias, ensayos, corazones y el mismo cuaderno. Si la placa se apaga a mitad, el universo sigue en la página; cuando vuelve, la IA se pasa a ella. Para tenerla en los dos sitios, elige una medida en Pantalla con la placa encendida. Con la página cerrada o tapada no se le ocurre nada, y así no gasta.

**Cómo sabe si te gusta.** Deja el dedo quieto dos segundos sobre lo que sea: sale un corazón y la mente se entera de qué había debajo. También cuenta que toques, que te quedes, que guardes un universo o que lo quites enseguida. En la página hay un botón de Me gusta y otro de Otra cosa.

**Cómo aprende.** Claude no se reentrena: lleva un cuaderno. Antes de enseñarte algo apunta qué nota cree que le pondrás y por qué. Después compara, y escribe, corrige o borra lo que cree de ti. Lo lee entero antes de cada idea. Está en la página, y puedes borrar lo que no te guste que crea.

**Cómo crea.** No elige de una lista. Escribe un universo, lo ensaya un minuto en el motor sin que nadie lo vea, mira las fotos y lo corrige o lo tira. Unas veces parte de algo que te gustó, otras cruza dos cosas y otras salta al vacío. Los estilos también son suyos: puede trabajar a la manera de un pintor o inventarse una y ponerle nombre.

![Tres universos inventados y corregidos por la mente](docs/mente.png)

Estos tres salieron en las pruebas, sin retocar. El primero, solo, un 31 de diciembre: doce uvas de hierro que se oxidan y sueltan luz. El segundo, al pedirle «un universo como los cuadros de Dalí»: un huevo que guarda la noche. El tercero, al pulsar el botón: una boca que habla sola, y él al lado jurando que no ha sido.

**Lo que gasta.** Un cambio pequeño es una respuesta de Claude y tarda unos diez segundos. Un universo nuevo son dos o tres, y algo más de un minuto. Salen del mismo límite que usas en el chat, así que piensa cada seis minutos, menos si no hay nadie, y al llegar al 60 % de tu límite de cinco horas solo contesta si le hablas. Se cambia en `cerebro/.env`; copia `cerebro/.env.ejemplo`, que lo explica todo.

**Lo que puede hacer en tu ordenador.** Escribir texto, y nada más: se arranca sin herramientas, en una carpeta vacía y sin leer tu configuración. Si tienes una clave de la API en el sistema, no la usa.

### Desde una conversación con Claude Code

Claude escribe el universo, lo prueba en el motor y lo deja en el buzón de este repositorio, [`sesion/buzon.gen`](sesion/buzon.gen). Una página lo recoge y se lo pasa a la placa por el cable.

1. Descarga [`sesion/demiurgo-sesion.html`](sesion/demiurgo-sesion.html) y ábrelo con Chrome o Edge.
2. Enchufa la placa, cierra la página del instalador, que ocupa el cable, y pulsa Conectar.
3. Pide en la conversación lo que quieras. Llega solo en poco más de un minuto, o al momento con Mirar ahora.

Claude no ve la placa. Si algo sale raro, pulsa «Copiar cómo va, para Claude» y pégalo en la conversación. No hay claves de por medio, pero el repositorio es público: cualquiera puede leer lo que pasa por el buzón. En una copia tuya del proyecto, cambia la dirección al principio de `sesion/pagina.mjs` y la rama en `sesion/manda.py`, y ejecuta `python3 sesion/construir.py`.

### Con Gemini, desde el navegador

1. Descarga [`gemini/demiurgo-gemini.html`](gemini/demiurgo-gemini.html) en un ordenador y ábrelo con Chrome o Edge.
2. Entra con tu cuenta de Google en [aistudio.google.com/apikey](https://aistudio.google.com/apikey), copia tu clave y pégala en la página.
3. Enchufa la placa, cierra la página del instalador, que ocupa el cable, y pulsa Conectar.

Pide lo que quieras: sale en la placa y en la página a la vez. Mientras la página esté abierta, la IA la acompaña; al cerrarla, la placa sigue por instinto. Sin placa también funciona, en la pantalla de la página.

- **Lo gratis** tiene un tope de peticiones que Google no publica en cifras fijas. Si se acaba, la página lo dice: en Ajustes se puede probar con otro modelo. Por eso la IA solo actúa cuando la llamas, salvo que marques lo contrario. Si activas la facturación en ese proyecto de Google, deja de ser gratis.
- **La clave** se guarda en tu navegador y la página solo puede conectarse con Google. No se la pases a nadie ni compartas el navegador donde la guardes sin pulsar antes Olvidar la clave.
- **A Google le llega** lo que escribes, la hora, las leyes y el estado del universo, y una imagen de lo que hay en la pantalla. Fuera del Espacio Económico Europeo, Suiza y el Reino Unido, Google puede usar lo que envías con la parte gratis para mejorar sus productos.
- **[Los términos](https://aistudio.google.com/docs/terms)** piden tener 18 años. En Europa la parte gratis vale para usarla tú, no para ofrecer la página a otros.

### Con la API de Claude, por WiFi o por cable

Es el mismo cerebro, pero paga por uso con una cuenta de la API de Claude, que va aparte de claude.ai. Necesita [Node](https://nodejs.org) 20.12 o posterior.

```sh
cd cerebro
npm install
ant auth login   # or set ANTHROPIC_API_KEY, ant CLI: https://platform.claude.com/docs/en/cli-sdks-libraries/cli/quickstart
MENTE=api npm start
```

En Windows, o para no repetirlo, pon `MENTE=api` en `cerebro/.env`.

**Por WiFi.** La primera vez, la placa crea su propia red, «Demiurgo», y enseña la clave en la pantalla. Únete desde el móvil, dile cuál es tu WiFi (de 2,4 GHz) y ella encuentra el cerebro. Si no lo encuentra, escribe la IP del ordenador en esa misma página. El día que cambies de router, volverá a ofrecerte su red.

**Por cable.** Arranca con `npm run cable` en vez de `npm start`, y no hace falta WiFi. Cierra antes la página del instalador, que ocupa el puerto.

Después abre `http://localhost:7777`, o desde el móvil la dirección que aparece al arrancar. Esa página pasa a ser el mando de la placa: le pides cosas, tocas su pantalla a distancia, ves las leyes según se dictan y guardas en ella los universos que te gusten.

La IA saluda al llegar, cambia algo cada tres minutos, responde si tocas la pantalla y pregunta cuando le apetece, con botones que se pulsan en la placa. Si no hay nadie delante se va espaciando hasta una vez por hora.

### Lo que cuesta Claude

Con Claude Code, nada aparte de tu plan. Con la API, el cerebro se para al llegar a un dólar al día, y la placa sigue por instinto hasta el siguiente. Calculo entre 3 y 6 céntimos de dólar por intervención con el modelo que viene puesto, Claude Opus 5.6, y una décima de céntimo con Claude Haiku 5.5. Es una estimación por el tamaño de los mensajes; el gasto real sale en la página y en el terminal.

El límite, el modelo, la frecuencia y los puertos se cambian en `cerebro/.env`. Copia `cerebro/.env.ejemplo`, que lo explica todo. Con `CADA_MINUTOS=0` la IA solo actúa cuando le hablas o contestas a algo suyo.

### Privacidad

- A Claude le llega lo que escribes, la hora, las leyes y el estado del universo, y una imagen de lo que hay en la pantalla. No hay cámara ni micrófono.
- El cuaderno, con lo que cree de ti, es un archivo de tu ordenador (`cerebro/memoria/diario.json`). A Claude le llega con cada idea.
- Cualquiera que esté en tu WiFi puede abrir la página, leer el cuaderno y gastar el presupuesto o el plan. Con `SOLO_AQUI=1` solo entra tu ordenador, y la placa va por cable.
- La clave de la API se queda en tu ordenador. No pasa por la placa ni por la página.
- Opus 5.6 exige que tu cuenta guarde los datos 30 días. Si Claude rechaza una petición, el cerebro la pasa a otro modelo de Claude, sin que tengas que hacer nada.

### Si no conecta

- En Windows, instala Node en Windows, no dentro de WSL: desde ahí la placa no lo encuentra. Cuando el cortafuegos pregunte, permite las redes privadas.
- Algunas WiFi de invitados o de oficina no dejan que los aparatos se vean entre sí. Usa el cable.
- `!estado` cuenta en qué punto está la conexión.

## Hablar con la placa por USB

`pio device monitor` abre una consola. Lo que escribas en Génesis se cumple al momento, y lo que empieza por `!` es para la placa:

| Orden | Qué hace |
|---|---|
| `!siguiente`, `!lista`, `!carga isla` | Otro universo, los que hay, uno en concreto |
| `!wifi "red" "clave"`, `!portal` | Conectar desde aquí, o configurarlo desde el móvil |
| `!cerebro 192.168.1.20` | Dónde está el cerebro. Sin nada, lo busca |
| `!brillo 60`, `!carta`, `!colores`, `!gira`, `!calibra`, `!panel` | Pantalla y táctil: la carta de ajuste y lo que se arregla con ella |
| `!estado`, `!ayuda` | Cómo va, y el resto de órdenes |

## Génesis, el lenguaje de los universos

Una orden por línea, y cada una se cumple en cuanto llega. Con esto hay un volcán bajo la nieve que se derrite solo:

```genesis
UNIVERSO "Deshielo"
CIELO #0a1230 #2a2f5c #7a5a7a estrellas=40
LUZ 60
PINTA nieve terreno 80 9
PINTA roca poligono 18 100 44 40 56 40 82 100
PINTA lava rect 47 40 53 94
EMISOR nieve 50 0 ritmo=60 ancho=100
CADA 12 HAZ EMISOR lava 50 38 ritmo=150 vy=-80 abre=25 dura=1.5
DEDO lava 3
```

Se pueden inventar materias, reacciones entre ellas, criaturas con sus gustos y sus miedos, juegos con reglas, relojes. Todo está en [docs/GENESIS.md](docs/GENESIS.md), que es también lo que lee la IA, y los ejemplos en [universos/](universos).

![Treinta de los universos](docs/universos.jpg)

### Alguien vive ahí

En «Alguien» no hay nada, solo un ser con ganas propias. Nace con un nombre, un carácter, un cuerpo y unos gustos al azar, distintos en cada placa. Se aburre, se siente solo, se cansa y se enfada, y con eso decide qué hacer. Lo primero, dónde está.

![Doce momentos de cuatro vidas](docs/alguien.webp)

- **Se inventa mundos.** Pueblos, sí, pero también una isla, un hormiguero, una lámpara de lava o un pachinko; cuadros a la manera de Hokusai, Mondrian, Kusama o las cuevas; experimentos con plagas, péndulos y ferrofluido; y, cuando duerme, sueños. Son 120 maneras de empezar, y ninguna sale dos veces igual: cambian la paleta, el terreno, las materias, sus leyes y quién vive allí.
- **Los cambia y los deshace.** Hace que nieve hacia arriba, inventa una ley o un bicho, dibuja, escribe con un alfabeto suyo, firma. Cuando se cansa de un sitio, lo derrite, se lo come, lo apaga como una tele o pasa página.
- **No siempre está.** A veces se va. El mundo sigue sin él, y puede que al volver no lo reconozca. Si tocas, a lo mejor vuelve, o solo asoma los ojos.
- **Va cambiando.** Le dan rachas: una temporada azul, otra de espejos, otra de noche. A veces cambia de cuerpo.

No se le manda. Se le influye:

| Si… | …entonces |
|---|---|
| tocas el aire | cae oro; se fía más de ti y corona con él su próxima obra |
| frotas algo sólido | se desmorona; se enfada, y luego lo arregla o lo derriba |
| dejas el dedo quieto sobre él | es una caricia; si no se fía de ti, primero huye |
| lo dejas quieto sobre cualquier cosa | es un corazón: hará más de eso |
| dibujas de un trazo | se lo queda, y sale en lo que haga después |
| das golpes seguidos | se asusta |
| no le haces caso | se acerca al cristal y llama; si no contestas, cada vez llama menos |
| lo encuentras cuando se esconde | le encanta |
| apagas la luz de la habitación | le entra sueño (en placas con sensor de luz) |

Aprende qué te gusta. En doce vidas simuladas de 40 minutos, si alguien lo acariciaba cuando hacía cuadros, acababa dedicándoles el 57 % del tiempo; sin nadie, el 22 %; y si se los rompían, el 8 %. Lo que sabe se guarda en la placa cada dos minutos, así que al encenderla sigue siendo el mismo, aunque se despierte en otro sitio. Al arrancar, la placa va con él y se queda.

El botón BOOT lleva a los demás universos, y él se pasa también por allí, de visita: mira lo que hay, lo comenta, coge un puñado de algo y lo deja en otro sitio, sigue a un bicho o se sienta. No construye ni cambia nada, porque ese mundo no es suyo. `!compania 0` lo deja en casa.

Con la página de la sesión, «Copiar cómo va, para Claude» cuenta también cómo está. Cuando hay una mente en marcha, ese cuerpo es el suyo: `HABITANTE ve 30 40`, `HABITANTE dice "¿Lo oyes?"`.

### Un mundo que aprende

En «El puente», alguien intenta unir dos orillas con diez piezas de encaje. No sigue ningún guion: no sabe hasta dónde puede volar una pieza sin volcar ni que su mano se desvía, y tiene que descubrirlo a base de caídas. Tras siete fallos todo se viene abajo y empieza otra época con lo que ya sabe. En 32 vidas simuladas cerró el arco todas las veces, en tres o cuatro épocas y unos dos minutos. Con el mismo motor pero sin memoria, ninguna de 24 en un cuarto de hora.

![Fracasa, aprende y cierra el arco](docs/puente.png)

Para añadir uno tuyo, déjalo en `universos/` y ejecuta `web/construir.sh`. Sale en las páginas y va dentro del firmware la próxima vez que lo grabes.

## Por dentro

- **Un byte por átomo**: medio para la materia y medio para su energía (calor, edad o excitación). Una pantalla de 320 × 240 son 75 KB, y así cabe en un ESP32 corriente, sin memoria añadida. En pantallas mayores, si no hay sitio, cada átomo ocupa 2 × 2 píxeles.
- **Dos núcleos**: uno calcula 32 pasos de física por segundo y el otro pinta en franjas, sin guardar nunca un fotograma entero.
- **Un solo motor** en C++ sin dependencias (`motor/`), que se compila igual para la placa, para la web y para las pruebas.
- **Texto en los dos sentidos**: la IA manda leyes y la placa cuenta cómo va, qué no ha entendido y qué ha hecho la persona. El protocolo es el mismo por WiFi que por cable.

| Carpeta | Contenido |
|---|---|
| `motor/` | La física, el pintor, el intérprete de Génesis, el instinto y el habitante |
| `firmware/` | El programa del ESP32 |
| `instalador/` | La página que lo graba en la placa amarilla |
| `web/` | La página: simulador y mando |
| `cerebro/` | El servidor que habla con Claude |
| `gemini/` | La página que habla con Gemini, con el mismo director dentro |
| `sesion/` | El buzón de Claude Code, y la página que lo lleva a la placa |
| `universos/`, `docs/` | Los ejemplos y la guía del lenguaje |
| `pruebas/`, `herramientas/` | Comprobaciones, y lo que genera los archivos derivados |

## Comprobarlo

```sh
pruebas/correr.sh          # el motor: física, memoria y textos al azar (necesita g++)
cd cerebro && npm test     # el cerebro y las páginas, con un Claude, un Claude Code y un Gemini simulados
```

La página se prueba en un navegador si está Playwright. Con el [QEMU de Espressif](https://github.com/espressif/qemu/releases) se prueba también el firmware: `pruebas/placa.py` lo arranca, habla con él y lo configura como lo haría un móvil, y `npm test` comprueba que el instalador graba un ESP32 emulado y que el cerebro lo gobierna. La cabecera de cada prueba explica cómo.

### Qué está probado y qué no

Funciona en una placa de verdad: una ESP32-2432S028 de dos USB, grabada con el instalador desde Windows, con su WiFi. Las otras placas de la tabla solo se han compilado.

El motor, las páginas, el cerebro y el instalador pasan sus pruebas, y el firmware arranca en el emulador con una pantalla simulada de cada tipo. Allí se configura desde su portal, encuentra el cerebro por la red, cumple lo que le dicta y se repone si se corta.

Si un universo pide más de lo que el chip puede dar, va a cámara lenta en vez de a tirones. `!estado` dice los pasos por segundo: lo normal son 32. La página de Gemini falla con una clave de verdad: dice que Google ha dejado de contestar, y no se ha averiguado por qué. La mente con Claude Code se ha probado de verdad, pero con la placa simulada y en Linux: el arranque en Windows está sin probar. La API de Claude no se ha probado fuera de la simulación. El buzón lee de GitHub de verdad, pero con una placa emulada, y ni «El puente» ni «Alguien» se han visto todavía en una placa.
