# Migrar la interfaz a RmlUi: especificación

Estado: **cerrado, implementado salvo el cierre (fase 7 del plan)**, 30-12-2026. Las decisiones tomadas están en la [sección 9](#9-decisiones-tomadas). El orden de trabajo está en [plan.md](plan.md).

## 1. Por qué

- El juego usa la nanogui original (`wjakob/nanogui`), sin cambios desde 2019, como binario ya compilado en `lib/libnanogui.so`.
- El aspecto está fijado en el código: cambiar un color, un tamaño o una posición obliga a tocar C++ y recompilar.
- La versión nueva de nanogui pide una versión modificada de GLFW, con riesgo para la pantalla completa en GNOME.

RmlUi describe las pantallas en RML (parecido a HTML) y el estilo en RCSS (parecido a CSS), con archivos que se leen al arrancar.

## 2. Objetivos

1. Todas las pantallas funcionan con RmlUi 6.3 y hacen lo mismo que ahora.
2. El diseño vive en `media/ui/`; cambiarlo no obliga a recompilar.
3. nanogui, nanovg y Eigen desaparecen del proyecto.
4. El juego compila en C++17, que es lo que pide RmlUi.
5. Se conserva lo ya arreglado: resoluciones, pantalla completa sin cambiar el modo del monitor, modo ventana, idiomas y ajustes guardados.

### Fuera de alcance

- Rediseñar las pantallas. Primero se igualan; el rediseño viene después y ya solo toca RML y RCSS.
- Cambiar OBDEngine, las reglas del juego o la forma de compilar el motor.
- Barras de vida sobre edificios y tropas: las dibuja el motor, no nanogui.
- Mando, pantalla táctil y otros sistemas operativos.

## 3. Situación actual

| Parte | Archivos | Líneas |
|---|---|---|
| Controles sobre nanogui | `src/GUIEngine` | 1.277 |
| Pantallas | `Hud`, `StartMenu`, `PauseMenu`, `WinMenu`, `DefeatMenu` | 2.050 |
| Uso directo de nanogui o Eigen fuera de `GUIEngine` | `Window`, `Mouse`, `StartMenu` | pocas |

`CheckBox`, `TextBox` y `Slider` no los usa ninguna pantalla.

### Pantallas que hay que migrar

| Pantalla | Contenido |
|---|---|
| Menú principal | Jugar, Opciones, Salir, dentro del marco del vídeo de fondo |
| Opciones | Listas de idioma, resolución y modo de pantalla; Aceptar |
| Partida nueva | Listas de raza y mapa; Empezar, Volver |
| Carga | Barra de progreso |
| Recursos | 7 textos que se actualizan cada 0,5 s (el tamaño del ejército está oculto) |
| Edificios | 5 grupos y 13 botones, con color por grupo, ayuda emergente y visibilidad según el mapa |
| Panel de la ciudad | 4 pestañas, lista de tropas, botones de crear tropa y colas con barra de progreso |
| Aviso | Mensaje temporal, en cola, cada 2 s |
| Pausa | Continuar, Menú principal, Salir |
| Victoria y derrota | Texto, Menú principal, Salir |

Los textos de depuración de `Hud::InitDebug` no se migran: nadie llama a esa función.

## 4. Comprobado antes de escribir esto

En una copia aparte, en el equipo de desarrollo:

- **RmlUi 6.3 compila con un Makefile sencillo**, sin CMake: 37 s con 7 procesos, a la vez que compilaba el juego. Queda una biblioteca estática de 7,9 MB (núcleo, depurador, OpenGL 3 y GLFW).
- **El juego compila en C++17 sin cambiar código**, con nanogui todavía puesto. Repetido el 30-12-2026 con los arreglos de `arreglos-y-specs`: los 87 archivos pasan el compilador.
- Hace falta `libfreetype-dev`. No está instalado; para la prueba se extrajo el paquete sin instalarlo.

Leído en su código, pero **sin probar todavía con el juego**:

- El dibujado usa sus propias imágenes intermedias y termina mezclando sobre la pantalla (framebuffer 0). Encaja con `Window::endScene`, que en ese momento ya ha puesto la escena ahí.
- Guarda y restaura casi todo el estado de OpenGL, pero **no** el programa activo, las texturas ni los VAO.
- Pasa cada texto de un documento por `SystemInterface::TranslateString`, pero no los atributos.
- Carga solo imágenes TGA; habría que ampliarlo si el rediseño usa PNG.
- No trae ayudas emergentes (*tooltips*).

## 5. Diseño

### 5.1 Piezas

```
media/ui/            RML, RCSS y fuentes
  common.rcss        colores, tipografía, botones, listas, barras
  start.rml  hud.rml  loading.rml  pause.rml  end.rml
  fonts/
src/UIEngine/
  UI.{h,cpp}         arranque, contexto, eventos, dibujado, cierre
  UISystem.{h,cpp}   reloj, registro, idiomas, cursor
  UIScreen.{h,cpp}   base de cada pantalla: abrir, cerrar, botones, datos
  Tooltip.{h,cpp}    ayuda emergente
extern/RmlUi/        submódulo de git, fijado en la versión 6.3 (commit ba95ffe8)
```

`UI` es lo único que conoce el contexto de RmlUi. Las clases `Hud`, `StartMenu`, etc. mantienen sus funciones públicas, así que `Map`, `UnitManager`, `BuildingManager` y los estados casi no cambian.

No se conserva `src/GUIEngine`: imitar sus controles sobre RmlUi dejaría el diseño dentro del C++, que es lo que se quiere evitar.

### 5.2 Datos

Cada pantalla usa un modelo de datos de RmlUi:

```html
<div data-model="hud">
  <p>{{ 'Metal' }}: {{ metal }}</p>
  <button data-for="b : buildings" data-if="b.visible" data-event-click="build(b.type)">…</button>
</div>
```

- El C++ cambia variables y avisa de cuáles han cambiado; no toca elementos.
- Los 13 botones pasan a ser una lista (tipo, texto, ayuda, grupo, visible) en lugar de 13 variables con sus `if`.
- Las colas de tropas y la lista del ayuntamiento son vectores del modelo.

La sintaxis del ejemplo es orientativa; la fase 1 fija la definitiva.

### 5.3 Dibujado

En `Window::endScene`, en el sitio de `gui->drawWidgets()`:

1. `context->Update()`
2. `BeginFrame`, `context->Render()`, `EndFrame`
3. Restaurar lo que RmlUi no restaura y necesita el motor (programa, VAO, textura)

Tiene que funcionar también desde `Map::loadProgress`, que llama a `endScene` a mitad de la carga.

La interfaz se dibuja a la resolución real de la ventana, como ahora, para que el texto se vea nítido en HD Ready a pantalla completa.

### 5.4 Escala y colocación

- Las medidas van en `dp`. La proporción es `min(ancho / 1280, alto / 720)`, la misma que ya usa `scaleGUI`.
- El tamaño del contexto es el de la ventana, no el de la escena.
- El menú principal sigue centrado en el marco del vídeo: 49,9 % del ancho y 58,4 % del alto.
- El HUD se ancla a los bordes. Ahora usa posiciones fijas pensadas para 1280x720.

### 5.5 Ratón y teclado

`Mouse` y `Keyboard` siguen recibiendo los eventos de GLFW y los pasan primero a `UI`, en píxeles de la ventana. El juego sigue recibiendo sus coordenadas de escena.

**Se conserva:** un clic o la rueda sobre la interfaz no llegan al mapa. Hoy lo decide `isOverGUI()` en `Mouse.cpp`, preguntando a nanogui; pasará a preguntar a `UI`. Mientras convivan las dos, se pregunta a ambas. Con tres condiciones:

- El contenedor del HUD que ocupa toda la pantalla lleva `pointer-events: none`; si no, bloquearía todo el mapa.
- Soltar un botón del ratón llega siempre al juego, para que no se quede pulsado.
- Mover la cámara con el borde de la pantalla no se bloquea.

El cursor lo sigue decidiendo el juego. RmlUi solo lo cambia cuando el ratón está sobre la interfaz.

### 5.6 Idiomas

- `UISystem::TranslateString` llama a `tr()`, quitando y volviendo a poner los espacios de alrededor. Los textos se escriben en inglés en el RML y `media/languages/es.json` sigue valiendo.
- Las ayudas emergentes pasan por `tr()` en el C++, porque los atributos no se traducen solos. Los costes ya no están en los textos: `costText`, `buildingTooltip` y `unitTooltip`, en `Hud.cpp`, los leen de los JSON y añaden saltos de línea. Esas funciones se conservan y la ayuda tiene que respetar los saltos.
- Al cambiar de idioma se vuelve a cargar el documento del menú.

### 5.7 Vida de las pantallas

- Un documento por pantalla; se cierra al salir de su estado.
- Un botón **nunca destruye su propia pantalla** dentro de su aviso. Hoy, «Continuar» borra `PauseMenu` desde su propio botón. Se aplaza al siguiente fotograma, como ya se hace con los cambios de estado.
- `UI` se cierra antes que la ventana, porque necesita el contexto de OpenGL.

### 5.8 Compilación

- C++17 en el Makefile del juego. El motor sigue como está.
- RmlUi es un submódulo: **no se modifica nada dentro de `extern/RmlUi`**. Lo que haya que adaptar va en `src/UIEngine/`.
- El repositorio completo trae ejemplos y pruebas que no se compilan. `.gitmodules` lleva `shallow = true` para no descargar su historial.
- Si el submódulo está vacío, `make` se para con un mensaje que dice qué ejecutar: `git submodule update --init`.
- RmlUi se compila una vez como biblioteca estática en `obj/RmlUi/`, sin sus avisos y fuera de los `.o` del juego. Un `make` normal no la vuelve a compilar.
- Sin CMake ni binarios nuevos en `lib`.
- README: añadir `libfreetype-dev`, quitar `libeigen3-dev` y clonar con `--recurse-submodules`, con la orden para quien ya tenga el repositorio.

### 5.9 Fuentes

La fuente actual, Roboto, va dentro de nanogui. Hay que añadir los archivos `.ttf` a `media/ui/fonts/`, con su licencia y con los caracteres del español.

## 6. Errores existentes

Casi todos se arreglaron con nanogui en la rama `arreglos-y-specs` (commit `0f333e13`). La migración no puede volver a introducirlos:

| Fallo | Estado |
|---|---|
| Escape no cierra el panel de la ciudad | Arreglado; conservar |
| El clic en la interfaz llega al mapa | Arreglado; se rehace sobre RmlUi (5.5) |
| La tropa montada sale en la cola del cuartel y no en la del establo | Arreglado; conservar |
| El idol aparece como «Create idol» en la lista de tropas | Arreglado; conservar |
| La ayuda de la torre habla de un muro | Arreglado; conservar |
| El botón «Create creature» está siempre oculto, y es el único que entrena `AdvancedR` | Arreglado: se muestra como «Create mounted ranged unit» / «Crear tropa montada a distancia» |

El último cambia el equilibrio: hasta ahora solo la IA podía tener esa tropa. Sus costes y estadísticas no se tocan aquí.

## 7. Criterios de aceptación

1. Cada pantalla de la sección 3 hace lo mismo que antes, salvo el botón nuevo de la sección 6, y los fallos ya arreglados no vuelven.
2. Se ve bien en HD Ready y Full HD, en ventana y a pantalla completa, y en una proporción distinta de 16:9.
3. Todos los textos de `es.json` (100 desde la fase 6) salen en español, también en las ayudas, y el cambio de idioma se aplica sin reiniciar.
4. El monitor nunca cambia de resolución.
5. Tres partidas seguidas, ganar, perder y salir desde la pausa terminan sin errores de memoria (AddressSanitizer).
6. El juego mantiene 60 fps en el equipo de desarrollo, a Full HD.
7. `grep -riE 'nanogui|nanovg|eigen' src Makefile README.md` no encuentra nada.
8. Un `make` sin cambios no compila RmlUi.
9. Un clon nuevo hecho con las instrucciones del README compila, y sin el submódulo `make` dice qué falta.
10. Con un establo se puede entrenar `AdvancedR`, y aparece en la cola del establo.

## 8. Riesgos

| Riesgo | Cómo se controla |
|---|---|
| RmlUi y el motor se pisan el estado de OpenGL | Se prueba lo primero, en la fase 1, antes de migrar nada |
| El menú bloquea clics del mapa sin querer | Prueba automática del clic dentro y fuera de cada panel |
| Un dato que ya no existe tras acabar la partida | Los modelos copian valores, no guardan punteros al juego; pruebas con AddressSanitizer |
| Alguien clona sin el submódulo y no compila | Mensaje claro en `make` e instrucciones en el README |
| El repositorio de RmlUi deja de estar disponible | El commit queda fijado; bastaría apuntar el submódulo a una copia |
| Dos interfaces conviviendo mucho tiempo | Se migra en una rama y nanogui se quita en la misma migración |
| El dibujado cuesta más que con nanogui | Medir en la fase 1; bajar el suavizado si hace falta |

## 9. Decisiones tomadas

Respondidas por el usuario el 30-12-2026:

1. **Código de RmlUi:** submódulo de git en `extern/RmlUi`, fijado en la 6.3.
2. **Aspecto:** igual que el actual. El rediseño se hace después, solo con RML y RCSS.
3. **Botón oculto del establo:** se muestra, con un nombre que describa la tropa.
4. **Rama base:** al empezar, `arreglos-y-specs` se une a `master` y `rmlui` sale de `master`.

La pregunta sobre los errores de la sección 6 ya no hace falta: están arreglados, salvo el botón del punto 3.
