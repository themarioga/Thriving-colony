# Rediseño de la interfaz: especificación

Estado: **implementado, a falta de la prueba del usuario**, 31-12-2026. Las decisiones tomadas están en la [sección 9](#9-decisiones-tomadas). El orden de trabajo está en [plan.md](plan.md).

## 1. Por qué

- El menú tiene un vídeo con marco de piedra, metal y cristal cian, pero dentro hay botones grises genéricos. La pausa y la partida repiten ese gris.
- Los edificios se distinguen por cinco colores saturados que no salen en el resto del juego.
- Los costes solo se ven en la ayuda emergente, y pulsar algo que no se puede pagar no hace nada ni avisa.
- El panel de la ciudad tapa el centro de la pantalla.

## 2. Objetivos

1. Menú principal, pausa y partida se ven como la maqueta, con **un solo estilo para las dos razas**.
2. Se ve qué es cada edificio, cuánto cuesta y si se puede pagar sin esperar a la ayuda.
3. La interfaz deja libre el centro de la pantalla, y la barra de construcción se puede ocultar.
4. El aspecto sigue estando en `media/ui/`.

### Fuera de alcance

- Funciones nuevas: minimapa, ficha de la unidad seleccionada, atajos de teclado y botón de pausa.
- Reglas, costes, equilibrio, sonidos y el vídeo del menú.
- Barras de vida, que las dibuja el motor.
- Modificar `extern/RmlUi` u OBDEngine.

## 3. La maqueta

Aprobada por el usuario el 31-12-2026, con sus cambios. Las capturas mandan sobre el aspecto; este documento, sobre el comportamiento. Las cantidades de recursos, las tropas y las colas son de ejemplo. La versión interactiva está en <https://claude.ai/artifact/993kUE12dMm2SKVA3wkDXn>, visible solo para el usuario.

| Pantalla | Captura |
|---|---|
| Menú principal | [1](maqueta/1-menu-principal.jpg) |
| Raza y mapa | [2](maqueta/2-raza-y-mapa.jpg) |
| Opciones | [3](maqueta/3-opciones.jpg) |
| Partida, con la barra abierta y oculta | [4](maqueta/4-partida.jpg), [5](maqueta/5-partida-menu-oculto.jpg) |
| Panel de la ciudad: cuartel y edificio principal | [6](maqueta/6-panel-ciudad-cuartel.jpg), [7](maqueta/7-panel-ciudad-principal.jpg) |
| Pausa | [8](maqueta/8-pausa.jpg) |

## 4. Estilo común

| Elemento | Valor |
|---|---|
| Texto | `#e4ecec`; secundario, `#c3cfcf` |
| Títulos y acento | `#5feaf0`, con resplandor `#21dfe6` |
| Recurso que falta | `#ff9d8a` |
| Nombre de lo que no se puede pagar | `#9aa5a5` |
| Títulos y botones | Chakra Petch 500, 600 y 700 |
| Cifras y texto corrido | Roboto 400 y 700 |

Piezas: **panel** (marco grueso), **botón** (normal y encendido) y **casilla** (normal y encendida). «Encendido» es el estado bajo el ratón, el elegido y el botón principal de cada pantalla.

## 5. Pantallas

Medidas en `dp`, para 1280×720.

### 5.1 Menú principal, raza y opciones

- Se conservan el vídeo y el hueco de su marco. El contenido mide 358×318.
- La raza se elige con **dos tarjetas**: edificio principal, emblema y nombre. Sustituyen a la lista `race`, con el mismo sonido y sin olvidar la elegida al volver.
- Mapa, idioma, resolución y modo siguen siendo listas. «Menú principal» y «Empezar partida» van en la misma fila.

### 5.2 Pausa

- Panel de 400 de ancho en el centro, con cristales encima y los tres botones de ahora.
- Un velo `rgba(6, 12, 13, 0.72)` cubre la partida y el HUD, y recibe los clics: en pausa no se puede pulsar nada de detrás.

### 5.3 Recursos y avisos

- Barra pegada al borde superior y centrada: 36 visibles de alto y **760 de ancho como mínimo**. Crece con el contenido, porque en la maqueta las cifras de cuatro dígitos ya casi la llenan.
- Icono, nombre y valor de metal, cristal, habitantes, ciudadanos, guerreros y felicidad, que puede ser negativa.
- Los avisos salen debajo, a 44 del borde, centrados y con el ancho de su texto.

### 5.4 Barra de construcción

- Pegada al borde inferior: 1252 de ancho y 124 visibles de alto. Cinco grupos con título, y a la derecha el botón de la ciudad, que alterna «Abrir panel» y «Cerrar panel».
- Cada casilla mide 84×92 y lleva icono, nombre y coste.
- **Lo que no se puede pagar** sale en gris, con el recurso que falta en rojo. Conserva su ayuda y pulsarlo no hace nada, como ahora.
- «Ampliar zona» también sale en gris al llegar al límite del mapa.
- Se conserva la visibilidad por mapa: sin botones visibles no hay grupo, y sin grupos no hay barra ni pestaña.

**Pestaña.** Centrada sobre la barra, de 170×30. Con la barra abierta dice «Ocultar menú»; oculta, baja al borde y dice «Construir».

- Cada partida empieza con la barra abierta.
- Ocultarla no cierra el panel de la ciudad ni cancela un edificio a medio colocar.
- Con la barra oculta, el panel se sigue abriendo al pulsar un edificio.

### 5.5 Panel de la ciudad

- A la derecha: 366×496, a 14 del borde y 72 de arriba. Cuatro pestañas con icono y botón de cerrar.
- **Principal:** las tropas guardadas en casillas, tres por fila, con desplazamiento si no caben. Una siempre está elegida; al desplegarla o perderla se elige otra. Debajo, los tres botones de ahora.
- **Cuartel, establo y taller:** una fila por unidad, con icono, nombre y coste, y la cola con su progreso. Si no se puede pagar, o la cola está llena, la fila sale en gris. Si faltan ciudadanos, salen en rojo junto al coste.
- Sin el edificio, se conserva «Este edificio no está activo aún».
- **El mapa sigue activo** con el panel abierto: cámara, selección y órdenes. Pulsar otro edificio propio con pestaña cambia a la suya. Pulsar en otro sitio no cierra el panel.
- Escape cierra el panel; si ya está cerrado, pausa la partida.

### 5.6 Ayudas emergentes

Título, descripción y costes con icono, en un panel de 292 de ancho. Se conservan el retraso, los demás datos (habitantes, felicidad, producción) y la colocación, que ya evita salirse de la ventana. Las ayudas sin título siguen siendo un texto simple.

### 5.7 Victoria, derrota y carga

- **Victoria y derrota:** el panel de la pausa, con sus cristales, centrado. El resultado es el título, y debajo van «Menú principal» y «Salir».
- **Carga:** un panel centrado del mismo estilo, con la barra de progreso nueva.

## 6. Diseño técnico

### 6.1 Comprobado en el código

- RmlUi 6.3 tiene `ninepatch`, imágenes repetidas, `image-color`, `filter: grayscale()` y pesos de letra numéricos. En un `@spritesheet`, las medidas llevan `px`.
- Su cargador solo admite **TGA de 24 o 32 bits sin comprimir**, y no genera versiones reducidas de las imágenes.
- No tiene `clip-path`, y el proyecto no compila su módulo de SVG.
- Los tres mapas permiten todos los edificios.
- El jinete cuerpo a cuerpo y el jinete a distancia usan **el mismo modelo**, sin jinete, en las dos razas.
- Con el panel de la ciudad abierto, `GameState::Input` no llama a `Map::Input`: ni cámara ni órdenes.

### 6.2 Imágenes

```
media/ui/images/
  panel.tga  button.tga  button-on.tga  slot.tga  slot-on.tga  grain.tga
  metal.tga  crystal.tga  ...            iconos de interfaz, en blanco
  crystals.tga                           adorno de la pausa
  Drorania/  Kaonov/
    House.tga  House-off.tga ...  MainBuilding.tga  StandardM.tga ...  emblem.tga
```

- Los nombres son los tipos del juego: la ruta sale de la raza y el tipo, sin tablas en el C++.
- Edificios y unidades se dibujan desde los modelos con una herramienta en `extras/iconGenerator`, a 128×128. Son 19 por raza, cada uno también en gris (`-off`) para lo que no se puede pagar. Con los marcos, 5,9 MB en total.
- El gris no se hace con un filtro: 14 a la vez cuestan 0,52 ms por fotograma, más que el límite del criterio 10. Con imágenes no se nota.
- Los dibujos oscuros se aclaran, porque los edificios de Kaonov son casi negros, como las casillas.
- Los dos jinetes comparten dibujo y se distinguen con una marca de espada o de arco.
- Los iconos de interfaz son blancos y se tiñen con `image-color`.
- Los marcos usan `ninepatch`, que **estira** los lados. El grano de la piedra va aparte, repetido y solo en `content-box`, para que no se deforme ni asome por las esquinas.
- La parte visible de la pestaña se recorta con un contenedor con `overflow: hidden`.

### 6.3 C++

| Archivo | Cambio |
|---|---|
| `UI.cpp` | Cargar las tres fuentes nuevas |
| `UIScreen` | Una función para poner o quitar una clase, como `setVisible` |
| `StartMenu` | Dos tarjetas en lugar de la lista `race` |
| `HudScreen` | En cada botón: icono, costes, si se puede pagar y qué falta. Barra abierta u oculta. Tropa elegida, en lugar de la lista `hall` |
| `Tooltip` | Título y costes, en atributos aparte |
| `Map` | Una función para leer la raza del jugador, que ahora es privada, y así saber qué iconos usar |
| `GameState` | Llamar a `Map::Input` también con el panel de la ciudad abierto. Escape sigue cerrando primero el panel |

- «Se puede pagar» sale de los `checkCanPay` que ya existen, que en las tropas también cuentan los ciudadanos. No se repite la regla en la interfaz.
- Se recalcula con los recursos, cada 0,5 s, y tras cada compra. Solo se avisa al documento si algo cambia.
- El modelo sigue copiando valores, sin punteros al juego.

### 6.4 Textos

Medidos en Chakra Petch a 12,5, los nombres en español caben en los 82 útiles de la casilla. Cinco en inglés no: se acortan, y cambia su clave en `es.json`.

| Ahora | Ancho | Nuevo |
|---|---|---|
| Resource center | 96 | Market |
| Infantry center | 87 | Infantry |
| Healing center | 84 | Hospital |
| Expand terrain | 84 | Expand |
| Crystal quarry | 83 | Quarry |

Textos nuevos: «Build» / «Construir», «Hide menu» / «Ocultar menú», «Create troops» / «Crear tropas», «In queue» / «En cola», «Troops in the building» / «Tropas en el edificio» y los nombres cortos de pestañas y tropas.

## 7. Criterios de aceptación

1. Cada pantalla coincide con su captura a 1280×720, salvo diferencias pequeñas de letra. Victoria, derrota y carga, que no tienen, siguen el estilo de la pausa.
2. Se ve bien en HD Ready y Full HD, en ventana y a pantalla completa, y en una proporción distinta de 16:9.
3. Ningún texto se corta o se sale, en español ni en inglés, con metal y cristal de seis cifras y felicidad de -100.
4. Todo lo que se podía hacer antes se puede hacer ahora, con las dos razas y los tres mapas.
5. Una casilla se apaga y se enciende como mucho 0,5 s después de cambiar los recursos, y coincide siempre con lo que el juego deja comprar.
6. La barra se oculta y se muestra sin perder el edificio a medio colocar ni cerrar el panel. Oculta, el mapa recibe los clics en su sitio.
7. Con 20 tropas guardadas se puede elegir y desplegar cualquiera.
8. En pausa no se puede pulsar nada del HUD.
9. La cámara se sigue moviendo al llevar el ratón a los bordes, también sobre las barras.
10. La interfaz añade menos de 0,5 ms por fotograma a Full HD respecto a la actual, con todas las casillas en gris.
11. Tres partidas seguidas, ganar, perder y salir desde la pausa, sin errores de memoria con AddressSanitizer.
12. Con el panel de la ciudad abierto se mueve la cámara y se dan órdenes, y ni los clics ni la rueda sobre el panel llegan al mapa.
13. RmlUi no avisa de imágenes, fuentes ni propiedades que falten.

## 8. Riesgos

| Riesgo | Cómo se controla |
|---|---|
| Los marcos se ven estirados o borrosos | Se prueban primero, en la fase 1, a las dos resoluciones. Si falla, una imagen propia para cada panel grande |
| El gris por filtro cuesta demasiado | Medido en la fase 1: costaba demasiado, y se usa una segunda imagen en gris por icono |
| Los iconos pierden detalle al reducirlos | Se comparan en la fase 1. Si falla, una segunda imagen más pequeña |
| La interfaz dice que se puede pagar y el juego no | Una sola regla: `checkCanPay` |
| Las barras tapan clics del mapa | Prueba automática del clic dentro y fuera de cada panel, con la barra abierta y oculta |

## 9. Decisiones tomadas

Respondidas por el usuario el 31-12-2026:

1. **El mapa con el panel de la ciudad abierto:** queda activo, con cámara y órdenes.
2. **Victoria, derrota y carga:** con el estilo de la pausa, sin pasar antes por la maqueta.
