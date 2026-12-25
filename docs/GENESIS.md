# Génesis: el lenguaje de los universos

Un universo se escribe con órdenes, una por línea. Cada línea se cumple en cuanto llega, sin esperar a las demás. No se dibuja: se dice qué materias hay, qué les pasa al tocarse y quién vive allí; el motor hace el resto. Cada píxel de la pantalla es un átomo de una materia.

- Posiciones en % de la pantalla: `0 0` arriba a la izquierda, `100 100` abajo a la derecha. Radios, altos y grosores en % del lado corto. Velocidades en % por segundo. Temperaturas en °C.
- Da igual mayúsculas y tildes. Los datos sueltos van en orden (`circulo 50 40 10`) o con nombre (`x=50 y=40 r=10`). Donde va un número cabe una fórmula: `rnd(10,90)`, `50+20*sin(t)`.
- `# ` abre un comentario. `;` separa órdenes en la misma línea. Máximo 256 letras por línea.

## El mundo

- `UNIVERSO "nombre"` borra todo y empieza otro. Para retocar el actual, no se pone.
- `CIELO #arriba #medio #abajo estrellas=0..120` color del vacío. Se funde poco a poco: sirve para amanecer o anochecer.
- `LUZ 0..100` luz del día. Con poca luz, lo que brilla (lava, fuego, luciérnagas) ilumina lo que tiene alrededor.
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
- `max=n` solo si `a` tiene como mucho n vecinos iguales (hace ramas en vez de manchas). `dir=arriba|abajo|lados` hacia dónde mira `a`.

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
- `forma=pez` (cualquier nombre de la lista, o punto bola rombo flecha) o un dibujo mirando a la derecha: `forma="..#..|#####|..#.."`; `#` primer color, `+` segundo, `*` blanco, `@` oscuro, `.` nada. Hasta 26 casillas pintadas.
- `c=#a,#b vel=12 inercia=0..100 caos=0..100 ve=14` (alcance de la vista) `junta=0..100` (se alinean) `grupo=-100..100` (se atraen entre sí o se repelen) `gira=` `peso=` (caen, o flotan si es negativo) `tam=0.2..8` `luz=0..10`.
- `en=agua,alga` por dónde se mueve además del aire. `come=x` lo borra al tocarlo. `deja=x` va soltando esa materia. `muere=x` le mata. `busca=x` y `evita=x`: una materia, `luz` o `calor`.
- `caza=otra` la persigue y se la come. `cria=n` nace otra cada n comidas. `hambre=s` muere tras s segundos sin comer. `vida=s`.
- `ATRAE a b -100..100` cuánto atrae b a las a. No es recíproco: con varias especies y números al azar aparecen seres hechos de partículas.
- `FIGURA criatura "fórmula"` las coloca donde la fórmula vale más de 0. `FIGURA criatura texto "HOLA" x y alto` las hace formar letras. `FIGURA criatura no` las suelta.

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

## Que pasen cosas

- `EMISOR materia x y ritmo=60 vx=0 vy=0 abre=0 ancho=0 dura=s` chorro continuo de materia o criaturas; `ritmo` por segundo, `vy` negativo lanza hacia arriba, `abre` lo dispersa, `ancho` lo reparte en % de la pantalla (lluvia: `EMISOR agua 50 0 ritmo=300 ancho=100`). `x` e `y` pueden moverse: `x=50+40*sin(t)`.
- `VIENTO dx dy` y `VIENTO no`. `FUERZA "fx" "fy"` empuja lo ligero, lo que vuela y lo que flota: remolino `FUERZA "-y*2" "x*2"`.
- `EXPLOTA x y r [materia]`, `TIEMBLA fuerza segundos`, `DESTELLO #color`, `EXCITA x y r` enciende la neurona.
- `QUITA cosas`: una materia, una criatura, `emisores`, `reglas`, `criaturas`, `textos`, `fuerza` o `todo`.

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

Una lámpara de lava, con dos ceras inventadas que suben al calentarse y bajan al enfriarse:

```genesis
UNIVERSO "Lámpara de lava"
CIELO #1a0a12 #2a0f1c
LUZ 45
ELEMENTO cristalera solido c=#3b2a44,#5c4468
ELEMENTO licor liquido d=50 fluye=8 c=#5a1440,#8a2460
ELEMENTO cera liquido d=62 fluye=2 espesa=40 c=#ff7a2a,#ffb24a luz=4 calor=62>calida
ELEMENTO calida liquido d=36 fluye=2 espesa=40 c=#ffb84a,#fff0a0 luz=6 frio=38>cera
ELEMENTO placa solido c=#ff5a2a luz=5 temp=150
PINTA cristalera rect 34 4 66 100
PINTA licor rect 37 8 63 94
PINTA placa rect 37 94 63 97
PINTA cera rect 38 76 62 93 sobre=licor
DEDO calida 4
DI "Paciencia: necesita calentarse."
```

Un juego con reglas propias:

```genesis
UNIVERSO "Defiende la ciudad"
CIELO #0a0f24 #1c1f42 #5a3550 estrellas=80
LUZ 55
PINTA tierra terreno 90 5 30
ELEMENTO muro solido c=#4b5563,#7b8794
ELEMENTO ventana solido c=#ffd76a luz=4
REPITE 9 HAZ PINTA muro rect 6+i*10 rnd(70,82) 13+i*10 92
PINTA ventana puntos 60 0 72 100 90 sobre=muro
REACCION lava+muro=fuego+fuego 30
REACCION lava+ventana=fuego+fuego 30
DEDO explota 9
CADA 2.5 HAZ EMISOR lava rnd(5,95) 0 ritmo=260 vx=rnd(-25,25) vy=45 dura=0.25
CUANDO muro<3 y t>5 HAZ DI "La ciudad ha caído. Aguantaste {t} segundos." ; QUITA reglas
DI "Toca los meteoros antes de que lleguen."
```
