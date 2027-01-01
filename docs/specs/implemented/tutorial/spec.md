# Tutorial: especificación

Estado: terminado y unido a `master` el 1-1-2027. Las decisiones tomadas están en la [sección 9](#9-decisiones-tomadas). El orden de trabajo está en [plan.md](plan.md).

## 1. Por qué

- «Tutorial 1» y «Tutorial 2» no enseñan nada. Son mapas normales, sin una sola indicación, que se ganan al construir un hospital. Tampoco lo dicen en ningún sitio.
- Hay que buscarlos en Jugar, entre los mapas, y elegir raza antes.
- Los controles no se explican en ninguna pantalla, y varios no se adivinan: la cámara se mueve llevando el cursor al borde, se gira con el botón central y las tropas se despliegan con el botón **derecho**.

## 2. Objetivos

1. Un solo tutorial, con su botón en el menú principal. Un clic y empieza.
2. Enseña, **haciéndolo**, todo lo necesario para jugar una partida: cámara, construcción, economía, tropas, defensa y ataque.
3. Cada paso se da por hecho cuando el jugador lo hace, no al pulsar «siguiente».
4. Nadie se queda atascado: siempre se puede terminar, saltar un paso o salir.

### Fuera de alcance

- Controles nuevos, como mover la cámara con el teclado. El tutorial enseña los que hay.
- Voces, vídeos o animaciones propias.
- Guardar el progreso. Si se sale, se empieza de nuevo.
- Enseñar cada edificio y cada tropa. Las ayudas emergentes ya los describen.
- Cambiar costes, tiempos o equilibrio de las partidas normales.
- Modificar `extern/RmlUi` u OBDEngine.

## 3. Cómo se ve

- **Menú principal:** Jugar, **Tutorial**, Opciones y Salir. El hueco del marco mide unos 340 px de alto a 1280x720 y los cuatro botones ocupan 310 con las medidas actuales. Caben justos, así que puede que haya que reducir la separación.
- **Panel del tutorial:** arriba a la izquierda, bajo la barra de recursos, con el marco de los demás paneles. No tapa el centro, ni el panel de la ciudad (derecha), ni la barra de construcción (abajo). Lleva:
  - el número de paso, por ejemplo «3 de 17», y un título;
  - una o dos frases con lo que hay que hacer, con los controles resaltados;
  - los objetivos del paso, que se van marcando;
  - el botón «Saltar paso», o «Continuar» en los que solo informan.
- **Botón resaltado:** el que hay que pulsar late con un borde azul.
- **Zona marcada en el terreno:** para «ve aquí», con el mismo círculo que enseña el alcance de los edificios.
- **Final:** la pantalla de victoria, con el título «Tutorial completado».

Todos los textos van en inglés dentro de `tr()`, con su traducción en `es.json`.

## 4. Los pasos

Los edificios aparecen en la barra a medida que se explican.

| Nº | Paso | Qué se enseña | Se completa cuando |
|---|---|---|---|
| 1 | Bienvenida | Qué es el ayuntamiento, y que si lo pierdes, pierdes la partida | Pulsa «Continuar» |
| 2 | Mover la cámara | Llevar el cursor al borde de la pantalla | La cámara se ha movido 600 unidades |
| 3 | Girar la cámara | Mantener el **botón central** y mover el ratón: a los lados gira y arriba o abajo inclina | Ha girado 45° y ha inclinado 10° |
| 4 | Zoom | Rueda del ratón | Ha acercado y ha alejado |
| 5 | Volver a casa | **Espacio** centra la cámara en el ayuntamiento, o en la tropa elegida | La cámara está sobre el ayuntamiento tras pulsarlo |
| 6 | Construir una casa | Elegir en la barra, colocar con clic izquierdo, girar con **R**, cancelar con clic derecho. Azul significa que ahí no se puede | La casa está en obras |
| 7 | Los recursos | Metal, cristal, habitantes y ciudadanos. La barra azul es el progreso de la obra | Pulsa «Continuar» |
| 8 | Construir un cuartel | Sirve para entrenar tropas | El cuartel está en obras |
| 9 | Ganar metal | La siderurgia da metal cada segundo; la cantera, cristal | La siderurgia está en obras y el cuartel, terminado |
| 10 | Entrenar una tropa | Clic en el cuartel, o «Abrir panel» y su pestaña | Hay una tropa en el ayuntamiento |
| 11 | Desplegarla | Pestaña principal, «Desplegar» y **clic derecho** en el terreno | La tropa está en el mapa |
| 12 | Moverla | Clic izquierdo para elegirla y derecho para moverla | Llega a la zona marcada |
| 13 | Defenderse | Construir una torre en la zona marcada. Mientras tanto, entrenar y desplegar una segunda tropa, esta a distancia | La torre está en obras y hay dos tropas en el mapa |
| 14 | Levantar murallas | Elegir la muralla, **pinchar, arrastrar y soltar** en la zona marcada, junto a la torre: se construye una fila, que se orienta sola. Las azules no se construyen. Cierran el paso, así que hay que dejar por dónde salir | Hay tres murallas, en obras o terminadas, y la torre está terminada |
| 15 | Atacar | Llega una patrulla enemiga. Con una tropa elegida, **clic derecho** en el enemigo. Con **A** y clic derecho, avanza y ataca a lo que encuentre | La patrulla ha muerto |
| 16 | Retirarse | **R**, o clic derecho en el ayuntamiento, devuelve la tropa elegida. El panel las retira o las despliega todas | Hay al menos una tropa de vuelta |
| 17 | La batalla final | Ganar es destruir el ayuntamiento enemigo | El ayuntamiento enemigo ha caído |

En este mapa las obras tardan un 30 % de lo normal: casa 7,5 s, cuartel y siderurgia 10,5, torre 15, muralla 3. También llegan más ciudadanos y caben más, para poder entrenar tropas antes de la batalla final. Los pasos 7, 9, 13 y 14 enseñan algo mientras se espera: las murallas se levantan mientras se termina la torre.

## 5. Que nadie se atasque

| Situación | Qué hace el tutorial |
|---|---|
| Falta metal para lo que pide el paso | Lo completa hasta el coste al empezar el paso, y otra vez si se gasta en otra cosa |
| Faltan ciudadanos | Igual. En Drorania una tropa a pie cuesta 6 |
| Mueren sus tropas y el paso las necesita | Llega otra al ayuntamiento, y un aviso lo dice. En la batalla final, hasta tener dos |
| Destruyen la torre, las murallas o el cuartel y el paso los necesita | El objetivo se desmarca y se pueden construir otra vez |
| Cierra su ciudad con murallas: sus tropas no podrían salir, las murallas no se pueden demoler y este enemigo no las ataca | Si no queda camino entre los dos ayuntamientos, quita la última muralla construida, devuelve su coste y un aviso lo dice |
| Ya ha hecho lo que se pide, por ejemplo entrenar dos tropas antes de tiempo | El paso se completa solo |
| No puede hacerlo, por ejemplo si su ratón no tiene botón central | «Saltar paso». Si el paso deja algo necesario, como el cuartel, se lo pone ya construido |
| Destruye el ayuntamiento enemigo antes de tiempo | Termina: victoria |
| Pierde su ayuntamiento | Derrota, como en cualquier partida. No debería pasar: solo ataca una patrulla |

## 6. El mapa

Uno propio, `media/maps/tutorial/`, con el terreno de «Tutorial 1». Su centro es una llanura de unas 5000 unidades de lado, sin laderas cerradas.

- Los dos ayuntamientos quedan en el llano, a unas 2900 unidades: 15 o 16 s andando, a 187 unidades por segundo. Están en (4040, 4440) y (6440, 6040).
- **El enemigo no piensa.** Tiene su ayuntamiento, un cuartel y una tropa de guardia, pero su árbol de decisiones está parado. Solo hace lo que manda el tutorial.
- **Su ayuntamiento empieza dañado, con 600 de vida de 3000.** Cada tropa a pie hace 10 por segundo en Drorania, salvo la de a distancia, que hace 5. Con la vida completa, las dos tropas del tutorial tardarían más de 3 minutos; con 600 tardan unos 40 s.
- Se juega siempre con Drorania contra Kaonov, sin elegir (decisión 2).

## 7. Diseño

### 7.1 Clase `Tutorial`

Nueva, en `src/Tutorial.{h,cpp}`. La crea `Map::Init` si el JSON del mapa lleva `"tutorial": true`, y `Map::Update` la actualiza en cada fotograma. En pausa no avanza, porque `Map::Update` tampoco se llama.

Los pasos son una tabla en el código. Cada uno tiene título, texto, objetivos (texto y condición), botones que enseña, botón que resalta, zona, y qué hace al empezar y al saltarse.

Las condiciones **miran el estado del juego** (cámara, edificios, tropas) en vez de recibir avisos desde cada sitio. Así, el resto del código casi no sabe que hay un tutorial, y lo que se hace antes de tiempo también cuenta.

### 7.2 Interfaz

- `TutorialScreen` y `media/ui/tutorial.rml`, con sus propios datos, como el HUD.
- `HudScreen` gana una variable, `highlight`, con el botón resaltado. `hint` ya existe: es el aviso con los controles mientras se coloca un edificio. En `hud.rml`, cada botón compara su tipo con ella.
- Los edificios se enseñan con `Hud::setButtonStatus`, que ya existe.

### 7.3 Cambios en lo que hay

| Dónde | Qué |
|---|---|
| `StartMenu`, `start.rml` | Botón Tutorial: pone el mapa y las razas, y empieza |
| `maplist.json`, `level2_map/map.json` | Sale Tutorial 1. Tutorial 2 pasa a llamarse «Frozen Valley» y cambia su condición de victoria (decisión 1) |
| `IA::Init`, `Map::Init` | `IA.passive` en el JSON: no arranca el reloj de decisiones. `IA.troops`: tropas que ya están en el mapa |
| `Map::Init` | `IA.mainBuilding.hp` en el JSON: vida inicial |
| `Map::Update` | La zona del tutorial usa el círculo del terreno. Solo hay uno: mientras haya zona, manda ella sobre el alcance del edificio elegido |
| `WinState`, `EndMenu` | Título propio si se viene del tutorial |
| `UnitManager::updateUnitManager` | **Error actual:** con una tropa elegida, pulsar R para girar un edificio también la retira. El tutorial enseña las dos cosas, así que se corrige: mientras se coloca un edificio, R solo gira |

## 8. Criterios de aceptación

1. Desde el menú, un clic lleva al tutorial. Al terminar o al salir se vuelve al menú, y «Jugar» sigue con la raza y el mapa que tocan.
2. Se completa entero con ratón y teclado simulados, sin saltar pasos, en español y en inglés.
3. También se completa saltando todos los pasos salvo el último.
4. Ningún paso se completa solo sin que el jugador haya hecho lo que pide, salvo lo que hubiera hecho antes.
5. Cada fila de la sección 5 tiene su prueba.
6. Sin esperas de más de 40 s en las que no haya nada que hacer. Duración total, jugando sin prisa, de 10 minutos como mucho. El valor es una propuesta.
7. Todos los textos tienen traducción, y caben en el panel a 1280x720 y 1920x1080.
8. El panel no tapa la barra de construcción, el de la ciudad ni los avisos, tampoco el de los controles al construir.
9. Tras el tutorial, una partida normal en Grim Hollow tiene todos sus edificios, a la IA jugando y nada del tutorial.
10. `make -j test` pasa, con AddressSanitizer.

## 9. Decisiones tomadas

El usuario las tomó el 1-1-2027.

1. **Mapas de ahora.** El terreno de Tutorial 1 pasa al tutorial. Tutorial 2 se queda como mapa normal: se llama «Frozen Valley» y se gana al destruir el ayuntamiento enemigo. La IA sigue con sus dos personalidades pacíficas, VeryHappy y Happy.
2. **Raza.** No se elige: siempre Drorania contra Kaonov.
3. **Edificios.** Aparecen en la barra a medida que se explican.
4. **Murallas.** El tutorial enseña a construirlas, arrastrando para poner varias seguidas.

## 10. Riesgos

| Riesgo | Cómo se controla |
|---|---|
| Una condición no se cumple nunca y bloquea | «Saltar paso» siempre visible, y la sección 5 con pruebas |
| Los textos prometen un control que no funciona así | Las pruebas usan clics y teclas de verdad, no llamadas internas |
| Algo del tutorial se queda para la siguiente partida | Se crea y se borra con el mapa, y el criterio 9 lo comprueba |
| La patrulla mata la tropa del jugador: cuerpo a cuerpo empatan | Llega con la torre terminada y dos tropas fuera, y si mueren llega otra |
| Resulta largo o pesado | Medir la duración en la fase 4, y que lo pruebe el usuario antes de cerrar |
