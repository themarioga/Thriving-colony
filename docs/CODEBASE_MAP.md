---
last_mapped: 2026-12-29T23:17:56Z
total_files: 587
total_tokens: 3869770
---

# Mapa del código

> Generado por Cartographer. Último mapeo: 2026-12-29T23:17:56Z.
>
> Hecho leyendo el código. De los tokens totales, solo unos 120.000 son código propio (`src/`); el resto son cabeceras de terceros, modelos y animaciones.

## Visión general

Thriving Colony es un juego de estrategia en tiempo real (RTS) en C++17 para Linux. El jugador construye una ciudad, recluta escuadrones y se enfrenta a una IA. El renderizado lo hace **OBDEngine**, un motor propio que vive en un repositorio hermano (`../OBDEngine`).

```mermaid
graph TB
    main[main.cpp] --> Game[Game: máquina de estados]
    Game --> Menus[Menu / Win / Defeat State]
    Game --> GS[GameState + pausa]
    GS --> Map[Map: orquesta la partida]
    Map --> Human
    Map --> IA
    Map --> Hud
    Map --> Cam[CameraController]
    Human --> Mgr[BuildingManager / UnitManager]
    IA --> Mgr
    IA --> AI[AIEngine: árbol de comportamiento]
    AI --> Mgr
    Mgr --> Ent[Building / Unit / UnitFighter]
    Ent --> Path[PathPlanner: A*]
    Ent --> World[WorldEngine: rejilla + quadtree]
    Path --> World
    Ent --> GE[GraphicEngine]
    Menus --> UI[UIEngine]
    Hud --> UI
    UI --> Rml[RmlUi]
    GE --> OBD[OBDEngine]
    Game --> IO[IOEngine: ratón, teclado, timers, eventos]
    Game --> Sound[SoundEngine] --> FMOD
    IO --> GLFW
    GE --> GLFW
```

## Estructura de carpetas

```
src/                  Código del juego (en la raíz: estados, menús, jugadores, entidades, HUD)
  AIEngine/           Nodos, condiciones y acciones de la IA enemiga
  GraphicEngine/      Ventana y envoltorios sobre OBDEngine
  IOEngine/           Entrada, timers y eventos
  MathEngine/         Vectores, cajas y color
  PathPlanner/        A* y suavizado del camino
  SoundEngine/        FMOD Studio
  UIEngine/           RmlUi: contexto, eventos, base de las pantallas y ayudas
  WorldEngine/        Rejilla de celdas, quadtree y colisiones
extern/RmlUi/         Submódulo de git con la biblioteca de la interfaz
include/              Cabeceras de terceros (y priorityqueue, que usa A*)
lib/                  Bibliotecas precompiladas: FMOD y GLFW
media/
  gameConfig/         JSON de unidades, edificios y audio
  maps/               maplist.json y una carpeta por mapa
  ui/                 Pantallas (RML y RCSS), fuentes e imágenes (las genera `extras/iconGenerator`)
  languages/          Traducciones (es.json)
  shaders/            Copias de los shaders de OBDEngine; fragmentShader.glsl añade el círculo del rango y el detalle del suelo
  models/, animations/  OBJ por raza (Drorania, Kaonov)
  soundBank/, videos/, icons/
docs/specs/           En implemented/, los terminados: rmlui (la interfaz), interfaz (su rediseño), torres (que ataquen) e ia (el arreglo de la IA)
extras/treeGenerator/ Dibuja los árboles secos (`media/models/Scenery/dry_tree`): `make -C extras/treeGenerator run`
extras/groundGenerator/ Dibuja la roca del suelo de los mapas (`detail_texture`): `make -C extras/groundGenerator run`
extras/iconGenerator/  Dibuja los iconos desde los modelos, y los marcos y símbolos de la interfaz: `make -C extras/iconGenerator run`
extras/terrainGenerator/  Pese al nombre, solo abre una escena vacía del motor
obj/, bin/            Resultado de compilar (ignorado por git)
```

## Guía de módulos

### Núcleo y estados (`src/`)

| Archivos | Función |
|---|---|
| `main.cpp`, `Game` | Bucle principal y máquina de estados (`changeState`, `applyState`) |
| `State`, `MenuState`, `GameState`, `WinState`, `DefeatState` | Interfaz `Init/Input/Update/Render/CleanUp` y sus estados |
| `StartMenu`, `PauseMenu`, `EndMenu` | Menú principal (con opciones, raza y mapa), pausa y final de partida (victoria y derrota). Con RmlUi: heredan de `UIScreen` y su diseño está en `media/ui/` |
| `Settings`, `Language` | Un archivo por ajuste en `$XDG_CONFIG_HOME` o `~/.config`, dentro de `thriving-colony/`; `tr()` traduce |
| `Types.h`, `Enumeration.h`, `EntityData.h` | Alias (`i32`, `f32`), `cSize=80`, `cDepth=4`, enumerados y datos de entidades |

### Partida (`src/`)

| Archivos | Función |
|---|---|
| `Map` | Singleton que carga el nivel, crea jugadores, HUD y cámara, interpreta los clics y comprueba victoria y derrota |
| `Player` | Recursos, ciudadanos, felicidad y nivel de ciudad. Base de `Human` e `IA` |
| `Human`, `IA` | Singletons de cada bando. `IA` monta y ejecuta el árbol |
| `BuildingManager`, `UnitManager` | Uno por jugador: cargan los JSON y crean, guardan y borran entidades |
| `Entity` → `Building`, `Unit` | Entidades. `Unit` es un **escuadrón** con su propia máquina de estados |
| `UnitFighter` | Soldado visual del escuadrón: animación y movimiento en grupo |
| `Sensor` | Busca enemigos cercanos para una `Unit` |
| `CameraController` | Desplazamiento, rotación, zoom y límites |
| `Hud` | Lo que usa el resto del juego de la interfaz de la partida: avisos en cola, temporizadores y llamadas a `HudScreen` |
| `Tutorial`, `TutorialScreen` | Pasos del tutorial y su panel (`tutorial.rml`). Solo existe en los mapas con `"tutorial": true`. Los pasos son una tabla en `Tutorial::createSteps`, y cada objetivo mira el estado del juego. `Hud::setHighlight` hace latir un botón |
| `HudScreen`, `LoadingScreen` | Con RmlUi: recursos, avisos, barra de construcción y panel de la ciudad (`hud.rml`), y barra de carga (`loading.rml`). Cada 0,5 s y tras cada compra miran qué se puede pagar, con las mismas funciones que el juego. Copian los valores en un modelo de datos. Los textos y los botones de cada unidad y edificio están en `HudScreen.cpp` |

### AIEngine

`Behaviour` es la base; `Composite` agrupa a `Selector`, `ActiveSelector` (raíz: defensa y ataque, después la prioridad y después el resto) y `Sequence` (sin usar). Las clases `C*` son condiciones que poseen una acción `A*`: Attack, Build, DeployTroops, Recruit y Retreat. `CBuild` y `CRecruit` heredan de `CSpend`, que separa si algo hace falta (`isNeeded`) de si se puede pagar: si no se puede, queda como prioridad y la IA ahorra para ello. `BehaviourTree` **no es un árbol**, sino una pizarra de umbrales, ratios y banderas. Qué tropa toca lo decide `getWantedGroup`: el grupo (cuerpo a cuerpo, distancia o asedio) más alejado de su umbral, entre los que se pueden entrenar.

El árbol se monta en `IA::createRootNode`, y se evalúa una vez por segundo. `IA::PERSONALITIES` tiene el orden de la ciudad de cada personalidad, y `BehaviourTree::init` sus umbrales. En cada partida se elige una al azar entre las de `IA.behaviours`, en el JSON del mapa; sin esa lista, entre las cinco:

- Raíz (`ActiveSelector`)
  - Defensa: retirada, desplegar, barracón de defensa y tropas de defensa
  - Ataque al ayuntamiento humano, cuando las tropas que hay en el de la IA son suficientes
  - Ciudad: servicios, recursos, casas y ejército (el orden depende de la personalidad)
  - Casa como última opción

### WorldEngine y PathPlanner

- `WorldGeometry` (singleton): rejilla de celdas de 80 unidades, 128×128 en los mapas actuales, y un quadtree de profundidad 4.
- Los edificios bloquean celdas; las unidades no.
- `closeSteepTerrain` cierra al cargar el mapa las celdas con más de 40° de pendiente (`MAX_SLOPE` en `Map.cpp`) y las que solo se alcanzan cruzándolas, como la cumbre de Grim Hollow: ni tropas ni edificios. Mide la inclinación media de la celda, así que un bache pequeño no la cierra. `isTerrainClosed()` no cambia en toda la partida; `isBlocked()` incluye también los edificios.
- `checkHitBoxCollision` devuelve **true si la zona está libre**. Entre dos edificios siempre queda una celda libre, menos entre murallas (`checkWallCollision`), que se pueden tocar. Así que el jugador puede cerrar su ciudad.
- `PathManager::createPathTo`: `getValidCell` elige la celda libre más cercana, `AStar` busca y después se suaviza por línea de visión.
- No hay nodos de recursos en el mapa: producen las Siderurgy y las Quarry.

### GraphicEngine

| Clase | Función |
|---|---|
| `Window` | Singleton: GLFW, contexto GL 3.3, motor, framebuffer de la escena, capas y delta time |
| `Compositor` | Pista X11 para saltarse el compositor. Va aparte porque Xlib también define `Window` |
| `SceneNode`, `Model`, `Animation`, `Billboard` | Nodos, OBJ, animación por fotogramas y barras de vida |
| `Terrain`, `Skybox`, `Texture`, `Light`, `Camera`, `Video` | Elementos de escena. El vídeo es solo el fondo del menú |
| `Image`, `Material`, `ParticleSystem` | Sin usar |

La escena se dibuja a la resolución elegida en un framebuffer con MSAA 4x y se escala a la ventana. La interfaz va encima a tamaño nativo. Orden de las capas: skybox, terreno y entidades, billboards, imagen y vídeo.

### UIEngine, IOEngine, SoundEngine y MathEngine

- **UI**: singleton que arranca RmlUi, le pasa los eventos y la dibuja al final de `Window::endScene`. Cada pantalla hereda de `UIScreen` y su diseño está en `media/ui/`. Se diseña a 1280×720, en `dp`, y se escala. RmlUi es un submódulo en `extern/RmlUi`, que **no se modifica** y se compila una vez en `obj/RmlUi/`.
- **IO**: singleton con `Mouse`, `Keyboard`, `EventSystem` (nombre → función), los `Timer` y su propio `ResourceManager`, distinto del que usa el motor.
- **Sound**: `playMusicEvent`, `playSFXEvent` y `playVoiceEvent`, con un solo hueco por tipo. `SoundEvent` está sin usar.
- **Math**: `Vector2`, `Vector3`, `Box2D` y `Color`. `Rect2D` está sin usar.

### Dependencias externas

| Biblioteca | Estado |
|---|---|
| OBDEngine, GLFW, RmlUi, FreeType, FMOD, OpenGL, X11, nlohmann/json | En uso |
| Irrlicht | Resto antiguo, pero `src/Building.h:11` aún lo incluye: hay que quitar esa línea antes de borrar la carpeta |
| objloader, stb_image | `src/` no los incluye |

## Flujos

### Bucle y estados

```mermaid
sequenceDiagram
    participant M as main
    participant G as Game
    participant S as Estado actual
    participant W as Window
    loop Cada fotograma
        M->>G: Input
        G->>G: applyState si hay un cambio pendiente
        G->>S: Input
        M->>G: Update
        G->>G: sonido e IO::Update (todos los timers)
        G->>S: Update
        M->>G: Render
        G->>W: beginScene (delta time)
        G->>W: endScene (dibuja, intercambia y lee eventos)
    end
```

```mermaid
stateDiagram-v2
    [*] --> Menu
    Menu --> Partida: StartMenu
    Partida --> Victoria: evento de Map
    Partida --> Derrota: evento de Map
    Partida --> Menu: PauseMenu
    Victoria --> Menu
    Derrota --> Menu
```

`changeState` solo apunta la petición (gana la primera) y se aplica en el siguiente `Input`. La pausa no es un estado, sino `GameState::gamePaused`.

### Orden a una unidad

```mermaid
sequenceDiagram
    participant J as Jugador
    participant Map
    participant UM as UnitManager
    participant U as Unit
    participant P as PathManager
    participant T as Objetivo
    J->>Map: clic izquierdo en unidad propia
    Map->>UM: selectTroop
    J->>Map: clic derecho en el suelo
    Map->>UM: moveOrder (AttackMove con A)
    UM->>U: switchState y setPathToTarget
    U->>P: createPathTo
    P-->>U: camino suavizado
    J->>Map: clic derecho en un enemigo
    Map->>U: setTarget (pasa a Attack)
    U->>T: takeDamage si está en rango; si no, Chase
```

### Construir, reclutar y desplegar

1. Botón del HUD → `setBuildingMode` (coste y silueta) → `drawBuilding` cada fotograma (R gira el modelo y su huella, clic derecho cancela) → clic izquierdo → `buildBuilding` → timer → edificio terminado. Las murallas se construyen al soltar el botón: al arrastrar, `placeRow` coloca una fila recta y solo se construyen las que caben y se pueden pagar.
2. Pestaña del HUD → `createTroop` → `inQueueTroops` → timer → `inHallTroops` → botón Deploy y clic derecho en el suelo → `inMapTroops`. La cola admite tantas tropas como edificios terminados de ese tipo.

### Economía

Cada segundo se suman metal y cristal según las Siderurgy y Quarry terminadas y la productividad del mapa. Cada 5 s crecen los ciudadanos.

### Carga de la partida (`Map::Init`, `src/Map.cpp:35-244`)

Skybox, luces, terreno, `WorldGeometry` → economía y eventos → `Human` y sus edificios → `IA` si `IA.enabled` → `Hud` → cámara. Los edificios iniciales deben terminar antes de la primera comprobación de derrota.

## Archivos de datos

| Archivo | Lo carga |
|---|---|
| `media/gameConfig/UnitData/<Raza>Units.json` | `UnitManager.cpp` |
| `media/gameConfig/BuildingData/<Raza>Buildings.json` | `BuildingManager.cpp` |
| `media/gameConfig/AudioData/AudioConfig.json` | `SoundSystem.cpp` |
| `media/maps/maplist.json` | `StartMenu.cpp` |
| `media/maps/*/map.json` | `Map.cpp`. `tutorial` (opcional): la partida lleva los pasos del tutorial, que usan las posiciones de los dos ayuntamientos. También opcionales: `game.building_time` (parte de lo que tardan las obras) y `player.initial_people` (sitio de más para habitantes). En `IA`, opcionales: `behaviours`, `passive` (no decide nada), `troops` (tropas ya en el mapa) y `mainBuilding.hp` (vida inicial) |
| `media/languages/<código>.json` (`{texto en inglés: traducción}`) | `Language.cpp` |
| `media/animations/<Raza>/Units/*/*.json` | `Animation.cpp` |
| `media/gameConfig/config.json` | **Nadie.** La cámara usa valores fijos de `CameraController.cpp` |

## Compilar y ejecutar

`make -j` compila el motor y el juego; `make run` también lo ejecuta, y `make debug` abre lldb. Hace falta `../OBDEngine` (u `OBDENGINE=ruta`). Las rutas son relativas, así que se ejecuta desde la raíz. El Makefile recoge solo cualquier `.cpp` de `src/` y sigue las cabeceras. No hay tests en el repositorio. Más detalles en el [README](../README.md).

## Convenciones

- **Singletons** con `Instance()`, que no se destruyen: `Game`, `Map`, `Human`, `IA`, `Hud`, `Window`, `IO`, `SoundSystem` y `WorldGeometry`.
- **Memoria** manual con `new`/`delete`. Lo de cada partida se crea en `Init` y se libera en `CleanUp`, no en los destructores.
- **Nombres**: clases en PascalCase y métodos en camelCase, salvo `Init`, `Input`, `Update`, `Render` y `CleanUp`.
- **Identificadores de entidades**: cadenas (`"Barrack"`, `"StandardM"`) comparadas con `if/else` en muchos sitios.
- **Textos de interfaz** en inglés, dentro de `tr()`. Comentarios en inglés y español. Commits y documentación en español.

## Trampas

### IA enemiga

El diseño y las medidas de su arreglo están en [specs/implemented/ia/](specs/implemented/ia/). Después de tocarla, `make -j test`.

### Pendiente fuera de la IA

- `damageModifier` se calcula, pero no se aplica. Con los valores actuales anularía el daño de muchas tropas de una ciudad infeliz.
- Una tropa parada no responde a quien le dispara desde más lejos de lo que ve, sea una torre o una tropa de largo alcance.
- `Entity.cpp`: el tamaño de la barra de vida tiene mal los paréntesis. Se ve bien; al corregirlo cambia de tamaño y de orientación.
- Una tropa que persigue a un enemigo encerrado va lo más cerca posible y ataca el edificio que tenga más cerca (`Unit::attackObstacle`). Si no hay ninguno a la vista, espera y busca ruta cada 0,5 s.
- La huella de la torre (`cellsX` y `cellsY`) es menor que su modelo: es de 80×80 y el modelo mide unos 188×188. Dos torres con una sola celda libre entre ellas se solapan un poco.

### Comportamientos que sorprenden

- **Coordenadas**: el juego usa +z y el motor -z. La conversión no es uniforme: unas clases niegan siempre, otras solo si z>0, y `Light` nunca.
- `keyPressed` significa «mantenida»: para una sola pulsación hay que detectar el flanco, como hacen `GameState` y `BuildingManager`.
- `Vector2::dotProduct()` devuelve la longitud del vector, no un producto escalar.
- Fuera del mapa no hay terreno: lo que se ve son las montañas de `GraphicEngine/Mountains`, que se generan al cargar. Son solo una imagen, con el material del terreno. Su sombra y su bruma están en `drawDistance`, en `fragmentShader.glsl`. Dan por hecho un mapa de 10240 con escala 40.
- Nadie puede estar a menos de `MAP_EDGE` (800, en `Map.cpp`) del límite del mapa: `closeSteepTerrain` cierra esas casillas.
- La bandera y la barra de una tropa pueden no estar en su posición: `Unit::separateFlags` las aparta (`modelOffset`) para que no se tapen entre ellas. La posición que vale es la de la tropa.
- Con `Move` y `AttackMove`, una tropa no va siempre al punto que se le pide: si otra de su equipo está o va a estar ahí, `Unit::findFreePlace` le da un hueco al lado. Si se paran juntas, `makeRoom` aparta a una. Los soldados son solo imagen, y `Unit::separateFighters` evita que se atraviesen.
- Solo hay un círculo en el terreno (`Terrain::showRange`): mientras el tutorial marca una zona, no se ve el alcance del edificio elegido.
- En pausa se paran todos los `Timer` (`IO::setTimersPaused`).
- El objetivo de una entidad se cambia con `Entity::changeTarget`, que mantiene al día la lista de atacantes.
- Un clic o la rueda sobre la interfaz no llegan al mapa (`Mouse.cpp`).
- Una pantalla de RmlUi con datos llama a `UIScreen::open` en su constructor, con sus variables ya creadas, y las cambia con `setData`; si no, el documento no se entera.
- RmlUi no dibuja un `box-shadow` difuminado sin desplazamiento ni extensión: recorta la sombra antes de difuminarla.
- Las ayudas emergentes son el atributo `tooltip` de cualquier elemento, en inglés; `Tooltip` las traduce y las coloca. Con `tooltip-title` son un panel con título y costes, y salen junto al antecesor con `tooltip-area`, si lo hay.
- RmlUi solo carga TGA sin comprimir, y no lo reduce bien a menos de la mitad de su tamaño.
- Los filtros de RmlUi (`filter`) son caros: 14 iconos en gris doblaban el tiempo del fotograma. Por eso cada icono tiene su versión `-off`.
- Los marcos son `ninepatch`: sus lados se estiran, así que no pueden llevar dibujo a lo largo.
- **Los billboards necesitan un tamaño positivo**: el motor descarta las caras de espaldas, y con un ancho o un alto negativo no se ven. No da ningún error.
- `bbOffset`, en los datos, es la altura de las barras de vida y de obra (`Building::updateProgressBar`). Tiene que ser mayor que la del modelo, o quedan dentro de él y no se ven.
- Con el panel de la ciudad abierto, el mapa sigue recibiendo la entrada (`GameState::Input`).
- Los clics de RmlUi (`UIScreen::onClick` y `bindAction`) se ejecutan al empezar el siguiente `Game::Input`, así que pueden borrar su propia pantalla.
- El id del contexto de RmlUi (`ui-context`) es también el del padre de todos los documentos: un estilo con ese id se aplicaría a todo.
- RmlUi recibe antes los eventos: el mapa no ve el clic si el cursor está sobre un panel.
- Un `Timer` no puede borrarse desde su propio callback. Tampoco se puede hacer daño desde uno: matar una tropa borra los suyos. Las torres solo marcan ahí que pueden disparar.
- Un error de FMOD termina el programa, y un nombre de sonido desconocido es comportamiento indefinido.
- Una voz o efecto nuevo se descarta si el anterior sigue sonando.
- El orden de creación de los nodos en `Window::Init` fija el orden de dibujo.

## Trabajo previsto

**Tutorial**: [specs/implemented/tutorial/](specs/implemented/tutorial/). Implementado: 17 pasos en su propio mapa, que enseñan la cámara, la ciudad y las tropas y acaban en una batalla.

**IA enemiga**: [specs/implemented/ia/](specs/implemented/ia/). Implementado: se defiende, ataca en grupo, construye con las reglas del jugador y cambia de personalidad en cada partida. `make -j test` mide cómo juega la IA con cada personalidad: compila el juego aparte con AddressSanitizer y simula el tiempo. También juega tres partidas seguidas y comprueba decisiones sueltas ([tests/ia.cpp](../tests/ia.cpp)).

**Torres**: [specs/implemented/torres/](specs/implemented/torres/). Implementado: atacan a las tropas enemigas. La IA construye hasta dos según crece su ciudad (`towerMilestone`) y hasta cuatro si la han atacado (`BehaviourTree::needsTower`), en el camino por el que llegan las tropas del jugador (`IA::determinatePositionTower`). No construye murallas.

**RmlUi**: [specs/implemented/rmlui/](specs/implemented/rmlui/). Implementado: la interfaz usa solo RmlUi. Se puede rediseñar solo con RML y RCSS.

**Rediseño de la interfaz**: [specs/implemented/interfaz/](specs/implemented/interfaz/). Implementado, con capturas de la maqueta aprobada y las decisiones tomadas.

## Guía de cambios

| Para | Tocar |
|---|---|
| Reequilibrar una unidad o edificio | Los JSON de `media/gameConfig` (ambas razas). Los tooltips leen de ahí los costes |
| Añadir una unidad | Ambos `*Units.json`, `AudioConfig.json`, `UNITS` en `HudScreen.cpp`, sus iconos (`make -C extras/iconGenerator run`, las dos razas), `IA::createRootNode`, `CRecruit::getChoice`, `BehaviourTree` (`getGroup`, `getWantedGroup` y `canTrain`), `IAChoices` e `initializeChoices` (mismo orden), animaciones |
| Añadir un edificio | Ambos `*Buildings.json`, `buildables` de cada `map.json`, `createButtons` en `HudScreen.cpp`, sus iconos (`make -C extras/iconGenerator run`, las dos razas), `buildBuilding` en `BuildingManager.cpp` si entrena tropas, `IA.cpp`, `CBuild`, `ABuild` |
| Hacer que un edificio ataque | `attackDamage`, `attackRange` y `attackSpeed` (segundos entre disparos) en ambos `*Buildings.json`. El código está en `Building::update`, y lo que se ve, en `Projectile`. El disparo sale a la altura de una torre (`SHOT_HEIGHT`) |
| Añadir un mapa | `media/maps/<nombre>/` y `maplist.json`. Entre los dos ayuntamientos tiene que haber un camino sin laderas de más de 40° |
| Añadir o cambiar un paso del tutorial | La tabla de `Tutorial::createSteps` y `media/languages/es.json`. Un objetivo `Build`, `Finish`, `Train` o `Deploy` ya completa los recursos, hace latir su botón y se da hecho al saltarlo; uno `Do` solo lleva su condición. Los edificios que enseñe van en `buildings`, porque el mapa empieza sin ninguno. `make -j test` comprueba que tenga traducción y que no avance solo |
| Añadir un texto | `tr("...")` y `media/languages/es.json` |
| Añadir un idioma | `LANGUAGES` en `Language.cpp` y `media/languages/<código>.json` |
| Añadir un ajuste | `loadSetting`/`saveSetting` `StartMenu` y `media/ui/start.rml` |
| Añadir un estado o menú | Copiar `WinState` y `EndMenu`, y crear su `.rml` en `media/ui/`; añadirlo a `Enumeration::State`, a `Game.h` y a `Game.cpp` (`applyState`) |
| Ajustar la IA | `BehaviourTree::init` (umbrales), `IA::PERSONALITIES` (orden de la ciudad) y `IA.behaviours` en `media/maps/*/map.json` (cuáles salen en cada mapa). Medir con `make -j test` |
| Añadir una acción de IA | Par `C*`/`A*` en `AIEngine/` y cada función de `IA.cpp` |
| Añadir un shader | `Window::Init`, `Window.h` y `media/shaders/`. OBDEngine no rellena los uniforms nuevos: se hace a mano, como en `Terrain::showRange` |
| Poner árboles u otros adornos en un mapa | `map.scenery` de su `map.json` (opcional): `model`, `x`, `z`, `rotation` en grados y `scale`. Cada uno cierra la casilla donde está, y nadie pasa ni construye en ella: hay que dejar hueco entre ellos. Los árboles, en `extras/treeGenerator` |
| Cambiar el suelo de un mapa | `map.texture` da los colores, `map.texture_brightness` (opcional) los aclara u oscurece y `map.detail_texture` (opcional, `""` para no usarla) la roca que se repite encima. La roca, en `extras/groundGenerator`; su tamaño y su luz, en `drawGround` de `media/shaders/fragmentShader.glsl`. Va en el hueco de las oclusiones, y `Terrain::setTexture` la marca con alfa 0 en el color difuso |
| Cambiar la bandera de la tropa elegida | `Unit::updateFlag` y las constantes `FLAG_*` de `Unit.cpp` (tiempo, altura y tamaño), y `selectedFlagColor` en cada `*Units.json` (color, que multiplica a la textura) |
| Cambiar el rango que se ve al elegir un edificio | `Building::getRange` (cuánto), los colores en `Map.cpp` y `drawRange` en `media/shaders/fragmentShader.glsl` (cómo se dibuja) |
| Cambiar el aspecto de la interfaz | `media/ui/`: `common.rcss` para todas las pantallas y el `.rml` de cada una. Los marcos y los símbolos, en `extras/iconGenerator` |
| Añadir un sonido | Banco de FMOD, `AudioConfig.json` y `play*Event("Nombre")` |
| Añadir una tecla | No hay tabla: consultar `keyPressed` en el `Input` que toque |
