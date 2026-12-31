# Génesis: el lenguaje de los universos

Un universo se escribe con órdenes, una por línea. Cada línea se cumple en cuanto llega, sin esperar a las demás. No se dibuja: se dice qué materias hay, qué les pasa al tocarse y quién vive allí; el motor hace el resto. Cada píxel de la pantalla es un átomo de una materia.

- Posiciones en % de la pantalla: `0 0` arriba a la izquierda, `100 100` abajo a la derecha. Radios, altos y grosores en % del lado corto. Velocidades en % por segundo. Temperaturas en °C.
- Da igual mayúsculas y tildes. Los datos sueltos van en orden (`circulo 50 40 10`) o con nombre (`x=50 y=40 r=10`). Donde va un número cabe una fórmula: `rnd(10,90)`, `50+20*sin(t)`.
- `# ` abre un comentario. `;` separa órdenes en la misma línea. Máximo 256 letras por línea.

## El mundo

- `UNIVERSO "nombre"` borra todo y empieza otro. Para retocar el actual, no se pone.
- `CIELO #arriba #medio #abajo estrellas=0..120` color del vacío. Se funde poco a poco: sirve para amanecer o anochecer.
- `LUZ 0..100` luz del día. Con poca luz, lo que brilla (lava, fuego, luciérnagas) ilumina lo que tiene alrededor. Entra por arriba y se apaga dentro de la materia; con `GRAVEDAD cero` llega igual a todo: úsala si la escena se ve desde arriba o es abstracta.
- `TEMPERATURA 20` la del aire. Bajo 0 el agua se hiela y sobre 100 hierve.
- `GRAVEDAD abajo|arriba|izquierda|derecha|cero|45 [fuerza=0..3]`. `GRAVEDAD centro` hace un planeta: todo cae hacia el medio (`x= y=` lo mueven). `fuera` hace lo contrario.
- `BORDE cerrado|abierto|envuelve` paredes, vacío (lo que sale desaparece) o mundo sin fin.
- `ESPEJO no|x|y|xy` refleja la imagen. `xy` es un caleidoscopio.

## Materia

Ya existen, con su física, colores y reacciones. Basta nombrarlas:

- Agua y aire: agua hielo nieve vapor nube niebla burbuja
- Suelo: arena tierra barro grava oro sal ceniza, que se desmoronan; piedra roca obsidiana metal cristal ladrillo marmol, que aguantan
- Fuego: fuego humo brasa lava chispa plasma polvora
- Vida: madera planta hojas hierba flor semilla musgo alga coral
- Otras: aceite miel acido mercurio neurona confeti

El agua apaga el fuego, la lava la evapora y se vuelve piedra, el fuego se propaga por lo vegetal, la planta crece si toca agua, la semilla brota en tierra, el alga y el coral crecen en el agua, el ácido disuelve, la pólvora estalla, la neurona transmite chispazos en ondas.

`ELEMENTO nombre tipo claves` crea una materia o retoca una que ya existe:

- Tipo: `solido` (quieto, no se cae), `polvo` (cae y se amontona), `liquido` (cae y se extiende), `gas` (sube y se mezcla). Con `solido blando` las criaturas lo atraviesan (follaje).
- `c=#a,#b,#c` hasta 4 colores: textura del material. Si tiene `vida` o `pulso`, van de recién nacido a moribundo.
- `d=0..100` densidad: lo denso se hunde en lo ligero (gas 4, líquido 50, polvo 70).
- `cae=1..8` lo rápido que cae. `fluye=0..12` lo que se extiende un líquido. `espesa=0..100` lo que le cuesta moverse (la miel, 80). `resbala=0..100` lo tendido de sus montones.
- `vida=segundos>otro` dura eso de media y se convierte en `otro` (o en nada).
- `luz=0..10` ilumina a los demás. `brilla=0..10` destella.
- `temp=°C` desprende esa temperatura. `calor=°C>otro` y `frio=°C>otro` en qué se convierte al pasar de ahí.
- `pulso=1..15` medio excitable: la excitación corre en ondas; el número es lo que tarda en descansar.

`REACCION a+b=c+d prob` cuando `a` toca a `b`, `a` pasa a ser `c` y `b` pasa a ser `d`. `prob` 100 es casi inmediato, 10 tarda un segundo, 1 unos doce.

- Valen `vacio` y los comodines `todo solido polvo liquido gas`. Un comodín en el resultado significa que ese no cambia: `REACCION acido+solido=vacio+vacio 3`.
- `max=n` solo si `b` toca como mucho n átomos de `a`: con `max=1` crecen ramas en vez de manchas. `dir=arriba|abajo|lados|vertical` hacia dónde mira `a`.
- Cada pareja tiene una reacción: la última que escribas sustituye a la anterior, y con `prob` 0 se quita. Con `tambien` se suma a la que hubiera, y unas veces sale una y otras veces otra.

```genesis
UNIVERSO "Fiebre azul"
CIELO #050810 #0a1220
LUZ 60
ELEMENTO piel solido c=#3a1f2b,#5a2f3c
ELEMENTO fiebre solido c=#e8fbff,#4fc3ff,#1b4fa8,#12203f vida=4>ceniza luz=5
PINTA piel formula "0.75+0.2*ruido(a*2,3)>r"
REACCION fiebre+piel=fiebre+fiebre 6
REACCION ceniza+ceniza=piel+piel 0.3
PINTA fiebre puntos 4 40 40 60 60
CADA 9 HAZ PINTA fiebre disco rnd(35,65) rnd(35,65) 2 sobre=piel
```

## Criaturas

Ya existen: pez tiburon medusa pajaro murcielago mariposa abeja luciernaga hormiga persona oveja gato cangrejo arana gusano nave celula fantasma globo corazon estrella.

- `CRIATURA pez 12` pone doce donde puedan vivir. `NACE pez 3 x y radio` pone tres ahí.
- `CRIATURA nombre cuántas modo claves` inventa una especie. Modo: `vuela`, `nada` (solo en agua), `anda` (por las superficies) o `libre`.
- `forma=pez` (cualquier nombre de la lista, o punto rombo flecha, o bola, que es redonda y con volumen) o un dibujo mirando a la derecha: `forma="..#..|#####|..#.."`; `#` primer color, `+` segundo, `*` blanco, `@` oscuro, `.` nada. Hasta 26 casillas pintadas.
- `c=#a,#b vel=12 inercia=0..100 caos=0..100 ve=14` (alcance de la vista) `junta=0..100` (se alinean) `grupo=-100..100` (se atraen entre sí o se repelen) `gira=` `peso=` (caen, o flotan si es negativo) `tam=0.2..8` `luz=0..10`.
- `en=agua,alga` por dónde se mueve además del aire. `come=x` lo borra al tocarlo. `deja=x` va soltando esa materia. `muere=x` le mata. `busca=x` y `evita=x`: una materia, `luz` o `calor`.
- `caza=otra` la persigue y se la come. `cria=n` nace otra cada n comidas. `hambre=s` muere tras s segundos sin comer. `vida=s`.
- `ATRAE a b -100..100` cuánto atrae b a las a. No es recíproco: con varias especies y números al azar aparecen seres hechos de partículas.
- `FIGURA criatura "fórmula"` las lleva al borde de donde la fórmula vale más de 0 y lo recorren. Si se escapan por las esquinas, ciérrala: `"min(…,(1-r)*6)"`. `FIGURA criatura texto "HOLA" x y alto` las hace formar letras. `FIGURA criatura no` las suelta.

```genesis
UNIVERSO "Caldo primordial"
CIELO #04050a #0b0d1a
BORDE envuelve
CRIATURA rojo 90 libre punto c=#ff5a4f tam=2 vel=16 inercia=80 ve=16 luz=2 grupo=35
CRIATURA verde 90 libre punto c=#6ee56a tam=2 vel=16 inercia=80 ve=16 luz=2 grupo=-20
CRIATURA azul 70 libre punto c=#5aa8ff tam=2 vel=16 inercia=80 ve=16 luz=2 grupo=15
ATRAE rojo verde 60
ATRAE verde rojo -35
ATRAE verde azul 55
ATRAE azul rojo 45
ATRAE rojo azul -30
```

## Pintar materia

`PINTA materia forma datos [sobre=x] [densidad=0..100]`. Formas:

- `todo`; `rect x0 y0 x1 y1`; `circulo x y r`; `elipse x y rx ry`; `anillo x y r grosor`; `linea x0 y0 x1 y1 grosor`; `poligono x y x y x y…` (hasta 15 puntos).
- `terreno y altura rugosidad` suelo con relieve (`y` es la altura media). `techo y altura` lo mismo colgando. `manchas n r [x0 y0 x1 y1]` islotes. `puntos n [x0 y0 x1 y1]` motas sueltas.
- `formula "expresión" [x0 y0 x1 y1]` donde valga más de 0. Es la más potente: cuevas `"ruido(x*3,y*3)>0.5"`, coronas `"0.4<r<0.5"`, olas `"y>0.3+0.1*sin(x*6)"`.
- `texto "HOLA" x y alto`. Admite `{reloj}` y cualquier fórmula entre llaves: `"{hora}"`, `"{vivos}"`.
- `brotes alto [x0 y0 x1 y1] densidad=45 sobre=tierra` hierba, coral, cristales… que nacen de la superficie. `arbol x alto tipo=roble|pino|palmera hojas=hojas`.
- `sobre=agua` solo cambia el agua. `sobre=todo` tapa cualquier cosa. Sin `sobre`, los líquidos y gases solo llenan huecos.
- `PINTA vacio …` borra. El orden importa: lo último va encima.

`DIBUJA x y ancho m=madera t=ladrillo "..t..|.ttt.|mmmmm"` planta un dibujo hecho de materia, hasta 256 casillas; `.` es hueco y `x y` su centro. Con esto se hacen casas, barcos, castillos o invasores: usa materias sólidas, porque las sueltas se caen.

`TRAZA tinta figura x y r` dibuja con una pluma, poco a poco y a la vista. Con varias tintas, `TRAZA oro,cristal rosa 50 50 40`, se reparten según `por=paso|radio|angulo|ruido|trazo|turno|alto|azar`. Figuras: `espiral rosa lisaju espiro girasol flujo atractor dragon helecho laberinto losetas cuerdas goteo burbujas cuadros ondas circuito escritura pinceladas raices mosaico estrella cara hilbert rayas`. Claves: `n` puntos, `grosor`, `ritmo` (puntos por paso), `sim=6` la repite en rueda y con `doble` también en espejo, `sobre=agua`, `variante=0..100` y `semilla`. Hay una sola pluma: la segunda espera a que acabe la primera si van seguidas.

## Que pasen cosas

- `EMISOR materia x y ritmo=60 vx=0 vy=0 abre=0 ancho=0 dura=s` chorro continuo de materia o criaturas; `ritmo` por segundo, `vy` negativo lanza hacia arriba, `abre` lo dispersa, `ancho` lo reparte en % de la pantalla (lluvia: `EMISOR agua 50 0 ritmo=300 ancho=100`). `x` e `y` pueden moverse: `x=50+40*sin(t)`.
- `VIENTO dx dy` y `VIENTO no`. `FUERZA "fx" "fy"` empuja lo ligero, lo que vuela y lo que flota: remolino `FUERZA "-y*2" "x*2"`.
- `EXPLOTA x y r [materia]`, `TIEMBLA fuerza segundos`, `DESTELLO #color`, `EXCITA x y r` enciende la neurona.
- `AUTOMATA celda B3/S23 lado=1 cada=6` hace vivir una materia en cuadrícula, como el Juego de la Vida: nace con 3 vecinas y sigue con 2 o 3. `en=agua` solo nace ahí, `deja=ceniza` lo que muere, `dura` segundos. Con un número, `AUTOMATA cristal 110`, es una regla de Wolfram que baja línea a línea. `AUTOMATA no` lo para.
- `INVENTA mundo`, `INVENTA gesto` o `INVENTA final` hace que el chip se imagine un mundo entero, algo que le pase al que hay, o una manera de acabarlo. Se le puede dar un nombre de los de `IDEA` (`INVENTA volcan`) o una clase (`INVENTA arte`), y cada vez sale distinto; con `semilla=7` sale siempre el mismo.
- `QUITA cosas`: una materia, una criatura, `emisores`, `reglas`, `criaturas`, `textos`, `fuerza`, `piezas`, `automata`, `trazo`, `habitante` o `todo`.

## Piezas y un aprendiz

`PIEZAS 10 largo=4,6,8 c=#c91a09,#0055bf` cuelga arriba hasta 12 piezas de encaje, como las de LEGO, de 2 a 10 pivotes de largo; largos y colores se repiten en orden. Son cuerpos rígidos: pesan, chocan, vuelcan y ruedan. Se apoyan en las materias sólidas, y las sueltas y las criaturas las atraviesan.

`APRENDE puente` pone a alguien a moverlas para unir dos orillas: dos plataformas sólidas a la misma altura, una pegada a cada lado, con un hueco de unos 20 pivotes (cada pivote mide un 2,8 % del ancho). Nadie le dice cómo. Prueba, falla, apunta hasta dónde aguanta cada pieza y corrige el pulso; tras siete fallos todo se derrumba y empieza otra época con lo que sabe. Las barras que salen bajo la pieza son lo que cree que pasará en cada sitio. El dedo sopla la pieza que está cayendo. Repetir `APRENDE puente` lo tira y lo rehace sin olvidar.

En fórmulas y textos: `intentos`, `fallos`, `puestas`, `epoca` y `cerrado` (1 cuando el puente está hecho). Da para contar su historia: `CUANDO cerrado>0 HAZ DI "Lo logró en {epoca} épocas."`. Para que necesite las diez, que haga falta llegar lejos con todas: `largo=6,8,6,4,6,8,6,8,6,6`.

## Alguien que vive ahí

`HABITANTE` trae a alguien al mundo: un ser de luz con nombre, carácter y gustos propios. Ese mundo pasa a ser su casa: si está vacía se imagina dónde está, y según se aburra, se canse, se enfade o tenga miedo levanta algo, pinta, cambia una ley, trae animales, lo rompe todo, sueña, se esconde o se va. `HABITANTE nuevo nombre="Lumi"` hace que venga otro que no recuerda nada.

`HABITANTE invitado` lo trae de visita a un mundo que no es suyo: mira, comenta, coge un puñado de algo y lo deja en otro sitio, sigue a un bicho, se sienta, baila o duerme, sin construir ni cambiar nada. En la placa se pasa él solo por todos los universos. `QUITA habitante` lo echa de este.

En los dos casos se le puede dirigir; si no se le dice nada en unos segundos, sigue a lo suyo:

- `HABITANTE ve 30 40`, `mira 70 20`, `posa 60 0` (se sienta en lo primero que haya en esa columna), `baila`, `duerme`, `despierta`, `escondete`, `vete`, `ven`, `llama` (golpea el cristal), `muda` (otro cuerpo), `talla 2`.
- `HABITANTE dice "frase corta"`; `HABITANTE siente alegria|tristeza|rabia|miedo|ternura|sorpresa|sueno|calma`.
- `HABITANTE coge arena`, después `ve`, y `suelta`. `HABITANTE sigue pez`.

El dedo no le da órdenes. Quieto dos segundos sobre lo que sea es un corazón: eso gusta. En su casa, en el aire suelta oro, que él recoge y usa; frotar algo sólido lo desmorona, y si trazas algo de un tirón se lo queda y lo usa. Golpear la pantalla le asusta. De todo eso aprende qué te gusta, y cuánto fiarse de ti.

`IDEA volcan` le sugiere algo. Pesa en lo próximo que decida, pero hará lo que quiera. Entiende:

- qué hacer: `construye pinta inventa cambia planta llueve vida derriba juega duerme llama mira arregla mundo`, y `vete ven escondete muda`
- qué clase de sitio: `pueblo escena arte alquimia sueno`
- un sitio: `prado dunas pantano isla luna gruta volcan ciudad globo botella hormiguero arrecife galerna faro pachinko invasion laberinto abismo noche ola cubismo mondrian kandinsky rothko pollock riley klimt miro matisse kusama bauhaus vaporwave glitch vidriera azulejo sumi rupestre retrato mandala monet hopper celulas plaga pendulo incendio caleidoscopio…`
- un gesto: `aurora meteoros erupcion eclipse confeti fuegos remolino granizo telarana portal arcoiris luciernagas serpiente ruleta…`
- cómo son sus obras: `alto ancho luz`; cuerpo `torre piramide montana castillo arco cupula`; remate `terraza tejado almenas boveda aguja faro`; materia `piedra ladrillo madera marmol metal musgo suya oro`

En fórmulas y textos: `animo` y `confianza` (0..100) y `obras`. En su casa, usa `IDEA` antes que `PINTA` o `EXPLOTA`, no cambies el `DEDO` y déjale materias libres, que inventa las suyas.

## Tiempo y reflejos

Los reflejos viven en el chip y hacen que el universo siga solo. Lo que va detrás de `HAZ` son órdenes separadas por `;`. Van al final, una línea cada uno.

- `CADA 8 HAZ …` se repite cada 8 segundos. `TRAS 20 HAZ …` una vez, dentro de 20.
- `CUANDO condición HAZ …` cada vez que empieza a cumplirse: `CUANDO agua<10 y t>20 HAZ …`. `CUANDO toque HAZ …` al tocar la pantalla (`tx`, `ty` dicen dónde).
- `SI condición HAZ …` se mira ahora mismo; sirve dentro de otro reflejo. `REPITE 8 HAZ …` repite ya, con `i` de 0 a 7.
- `PAUSA s` espera antes de la línea siguiente.

## La persona

- `DI "frase"` narra abajo, hasta 159 letras. `TITULO "corto"` en grande. `CALLA` los quita.
- `PREGUNTA "¿…?" "A" "B" "C"` pone dos o tres botones cortos. La respuesta te llega a ti.
- `DEDO modo [radio]` qué hace el dedo: una materia (la vierte), una criatura (la crea), `mueve`, `empuja`, `atrae`, `borra`, `explota` o `nada`.

## Fórmulas

- Variables: `x y` (0 en el centro, ±1 en el lado corto, `y` hacia abajo), `r` distancia al centro, `a` ángulo, `t` segundos, `tx ty` último toque en %, `hora minuto segundo`, `cambio` 0..100, `vivos`, `calor`, `i`, `sala` luz de la habitación 0..100 (`CUANDO sala<12 HAZ …`: alguien ha apagado la luz; sin sensor vale 100). El nombre de una materia vale su % de pantalla; el de una criatura, cuántas hay.
- `+ - * / % ^ < > == y o`, y comparaciones seguidas `0.3<r<0.5`. Verdadero vale 1.
- `sin cos tan abs sqrt exp log floor ceil round fract min max atan2 hypot mod clamp mix step ruido(x,y) rnd(a,b) pi`.

## Límites

15 materias por universo (contando las que aparecen solas: vapor, humo, ceniza…), 8 especies, 400 criaturas, 20 reflejos, 12 emisores. Lo que no se entiende se salta y se avisa.

## Más ejemplos

Algo que crece: el tallo avanza por la punta, a veces se tuerce y a veces echa flor.

```genesis
UNIVERSO "Jardín"
CIELO #6fb8e8 #b0dcf0 #f8ecd0
PINTA tierra terreno 86 8
ELEMENTO tallo solido blando c=#3f9f4a,#57b85a,#2f8a3e
ELEMENTO boton solido blando c=#ffe27a,#ffc93a
ELEMENTO petalo solido blando c=#ff5f8f,#ff9ac0
PINTA tallo brotes 1 densidad=9 sobre=tierra
REACCION tallo+vacio=tallo+tallo 40 max=1 dir=vertical
REACCION tallo+vacio=tallo+tallo 5 max=1 dir=arriba tambien
REACCION tallo+vacio=tallo+boton 3 max=1 dir=arriba tambien
REACCION boton+vacio=boton+petalo 12 max=1
CRIATURA abeja 6 busca=boton
```

Un rosetón que se pinta solo y luego echa a vivir:

```genesis
UNIVERSO "Rosetón"
CIELO #0b0820 #1a1038
ELEMENTO tinta solido c=#ffb547,#ff8a3c luz=3
ELEMENTO vidrio solido c=#3fd0ff,#2f7bff luz=2
TRAZA tinta,vidrio rosa 50 50 44 sim=8 doble grosor=1.2 por=radio
TRAS 25 HAZ AUTOMATA vidrio B3/S234 cada=5 dura=20
```

Un hormiguero visto en corte. Quien nada en una materia y come otra excava, y si el hueco se cierra solo, las obreras lo mantienen abierto al pasar:

```genesis
UNIVERSO "Hormiguero"
CIELO #8ec5e8 #bfe0f0 #f0e6c8
ELEMENTO suelo solido c=#7a5232,#8a6040,#6a4528
ELEMENTO tunel solido blando c=#1a0f08,#24150b,#3a2413,#5a3a22 vida=8>suelo
PINTA suelo terreno 22 7
PINTA tunel elipse 50 60 9 5 sobre=suelo
CRIATURA obrera 60 nada forma=hormiga c=#ffcf80,#ffe8b0 en=tunel come=suelo busca=tunel vel=13 caos=12
```

Seres que dejan estela y siguen una curva. Con `tx` y `ty` la figura persigue al dedo:

```genesis
UNIVERSO "Alguien mira"
CIELO #0a0a14 #14101e #0a0a14
GRAVEDAD cero
ELEMENTO fibra solido c=#f4ffe0,#7ff0a0,#1f8f7a,#0a2a2c vida=2.6 luz=2
CRIATURA iris 210 libre punto c=#e8ffd8 vel=22 inercia=80 deja=fibra
CRIATURA parpado 110 libre punto c=#ffffff vel=34 inercia=85 deja=fibra
FIGURA iris "0.3-hypot(x-(tx-50)/80,y-(ty-50)/120)"
FIGURA parpado "0.56*(1-(x/0.97)^2)-abs(y)"
DEDO nada
```

Un juego con reglas propias:

```genesis
UNIVERSO "Defiende la ciudad"
CIELO #0a0f24 #1c1f42 #5a3550 estrellas=80
LUZ 62
PINTA tierra terreno 90 5
ELEMENTO muro solido c=#5b6573,#8b97a4
ELEMENTO meteoro polvo d=90 c=#fff6c0,#ffa030,#ff5a10 luz=7 vida=5>humo
REPITE 9 HAZ PINTA muro rect 6+i*10 rnd(68,80) 13+i*10 92
REACCION meteoro+muro=fuego+fuego 60
DEDO explota 10
CADA max(0.5,2.6-t/35) HAZ EMISOR meteoro rnd(5,95) 0 ritmo=500 vx=rnd(-25,25) vy=40 dura=0.25
CUANDO muro<2.5 y t>5 HAZ DI "La ciudad ha caído. Aguantaste {t} segundos." ; QUITA reglas
DI "Toca los meteoros antes de que lleguen."
```
