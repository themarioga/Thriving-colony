# Rediseño de la interfaz: plan

Estado: terminado y unido a `master` el 31-12-2026. Qué se hace y por qué está en [spec.md](spec.md).

## Reglas

- Se trabaja en la rama `interfaz`.
- Cada fase termina compilando, con sus comprobaciones pasadas y en su propio commit. El juego se puede jugar al final de cada una.
- Las pruebas se hacen en una pantalla virtual, sin sonido y con AddressSanitizer, con el programa de `test/herramientas/`, que no está en git.
- Cada pantalla se compara con su captura de `maqueta/`.

## Fase 0. Decisiones y punto de partida

- [x] Preguntar al usuario las dos decisiones de la sección 9 y apuntar su respuesta allí (31-12-2026).
- [x] Crear la rama `interfaz`.
- [x] Guardar capturas de todas las pantallas actuales y medir lo que cuesta dibujar la interfaz a Full HD.

**Resultado (31-12-2026):** capturas en los dos idiomas y las dos resoluciones, en `test/capturas-antes-interfaz/`. A Full HD, en el equipo de desarrollo, un fotograma tarda 0,52 ms, así que el límite del criterio 10 es 1,02 ms.

## Fase 1. Imágenes y prueba en RmlUi

Va primero porque decide si los marcos y los iconos funcionan. Todavía no cambia ninguna pantalla.

- [x] Pasar el generador de iconos a `extras/iconGenerator`, con rutas por parámetro y salida en TGA. El borrador está en `test/herramientas/interfaz/`.
- [x] Generar los 19 dibujos de cada raza, con la marca de espada o arco en los jinetes.
- [x] Generar los marcos sin grano, el grano aparte, los iconos blancos de interfaz y los cristales.
- [x] Añadir Chakra Petch 500, 600 y 700 a `media/ui/fonts/`, con su licencia, y cargarla.
- [x] Documento de prueba con un panel de 1252×146, uno de 366×496, los dos botones y 14 casillas en gris.

**Comprobar:** marcos nítidos y sin estirar en las dos resoluciones, iconos limpios, tildes y ñ, y el coste del criterio 10.

**Si falla:** se usa la alternativa de la sección 8 y se apunta en la especificación antes de seguir.

**Resultado (31-12-2026): se sigue adelante.**

- Los marcos se ven nítidos y sin estirar a 1280x720 y 1920x1080, y las tildes y la ñ salen bien. RmlUi no da ningún aviso.
- El documento de prueba, encima del HUD actual, añade 0,03 ms por fotograma.
- El gris por filtro costaba 0,52 ms con 14 casillas. Se ha pasado a la alternativa prevista: una segunda imagen por icono.
- Los iconos de Kaonov se aclaran al generarlos. Las monturas se giran para que se les vea la cara y la marca no las tape.
- El generador se ejecuta con `make -C extras/iconGenerator run`, con el juego ya compilado.
- Las pruebas anteriores de la interfaz siguen pasando, sin AddressSanitizer: en el juego solo se han cargado tres fuentes más.

## Fase 2. Estilo común, menú y pausa

- [x] `common.rcss`: colores, letras, panel, botón, casilla, listas, barras de progreso y de desplazamiento.
- [x] `start.rml` y tarjetas de raza en `StartMenu`.
- [x] `pause.rml`, con el velo que recibe los clics.
- [x] `end.rml` y `loading.rml`, con el estilo de la pausa.
- [x] Repasar `hud.rml` lo justo para que la partida siga usable con el estilo nuevo.

**Comprobar:** criterios 1 a 3 en estas pantallas, y el 8. Empezar partida con las dos razas y los tres mapas, cambiar de idioma y volver al menú conservando raza y mapa.

**Resultado (31-12-2026):**

- Comprobado en español e inglés, a 1280x720 y 1920x1080, y también en ventanas de 1280x960, 1280x800 y 1720x720. RmlUi no da avisos.
- Partida con las dos razas y los tres mapas, y cambio de idioma y resolución, sin fallos con AddressSanitizer.
- En pausa, los clics no llegan al mapa ni a los botones del HUD.
- El HUD y el panel de ciudad solo han cambiado de estilo. Sus botones pequeños se rehacen en las fases 3 y 4.

## Fase 3. Partida

- [x] Barra de recursos y avisos.
- [x] Iconos, costes y «se puede pagar» en los botones de `HudScreen`.
- [x] Barra de construcción, con la visibilidad por mapa de ahora.
- [x] Pestaña para ocultarla y mostrarla.
- [x] Ayudas con título y costes.
- [x] Acortar los cinco textos en inglés y añadir los nuevos a `es.json`.

**Comprobar:** criterios 1 a 3 en la partida, y 5, 6 y 9. Un mapa de prueba con edificios desactivados, para ver que desaparecen sus grupos.

**Resultado (31-12-2026):**

- Con once combinaciones de metal y cristal, lo que sale apagado coincide siempre con lo que el juego no deja comprar.
- La barra se oculta y se muestra con un edificio a medio colocar y con el panel abierto, sin perder ninguno. Oculta, el mapa recibe los clics.
- Con metal y cristal de seis cifras y felicidad de -100 cabe todo, en español e inglés.
- Los edificios desactivados se han probado ocultando sus botones durante la partida, no con un mapa propio.
- A Full HD, con todo en gris, un fotograma tarda 0,50 ms. Antes del rediseño tardaba 0,52.
- Las pruebas de la interfaz pasan con AddressSanitizer.
- La ayuda de las casillas sale encima de toda la barra, como en la maqueta, y no tapa la pestaña.

## Fase 4. Panel de la ciudad

- [x] Panel a la derecha, con sus cuatro pestañas.
- [x] Tropas guardadas en casillas, con la elegida y desplazamiento, en lugar de la lista.
- [x] Filas de unidades con coste, en gris si no se puede pagar o la cola está llena.
- [x] Mapa activo con el panel abierto, en `GameState::Input`.

**Comprobar:** criterios 1 a 3 en el panel, y 7 y 12. Entrenar las siete unidades, desplegar una, desplegar todas y retirarlas, con las dos razas. Con el panel abierto: pulsar otro edificio cambia de pestaña, Escape lo cierra y un segundo Escape pausa.

**Resultado (31-12-2026):**

- Con las dos razas: entrenar las siete unidades, llegar a 20 tropas, elegir la última con la rueda y desplegarla. Desplegar todas y retirarlas, solo con Drorania.
- Con el panel abierto se mueve la cámara, hay zoom y se dan órdenes. Los clics y la rueda sobre el panel no llegan al mapa.
- Pulsar los cuatro edificios cambia a su pestaña, y pulsar el suelo no cierra el panel. Escape lo cierra, y un segundo Escape pausa.
- Las pruebas de la interfaz pasan con AddressSanitizer.
- Los botones de desplegar siguen cerrando el panel, como antes.
- Añadido: si faltan ciudadanos para una unidad, su fila los muestra en rojo, y la ayuda dice cuántos cuesta. Sin eso, la fila se apagaba sin motivo a la vista.

## Fase 5. Cierre

- [x] Repetir todos los criterios de la sección 7 y las pruebas que ya existen.
- [x] Quitar de los RML, los RCSS y el C++ lo que ya no se use.
- [x] Actualizar `docs/CODEBASE_MAP.md`: imágenes, generador de iconos y, en la guía de cambios, que una unidad o un edificio nuevo necesita su icono en las dos razas.
- [x] Quitar este spec de los pendientes de `CLAUDE.md`.
- [x] Que el usuario lo pruebe en una partida. Dio el visto bueno el 31-12-2026, sin decir si probó la pantalla completa en GNOME.
- [x] Unir la rama a `master`, con su permiso.

**Resultado (31-12-2026):**

- Criterios comprobados con pruebas automáticas y capturas, salvo la pantalla completa del criterio 2, que queda para la prueba del usuario.
- La interfaz, los combates, la economía, las torres y una partida contra la IA pasan con AddressSanitizer. Las demás pruebas de juego, sin él.
- A Full HD, con todo en gris, un fotograma tarda 0,51 ms, y 0,53 con el panel de la ciudad abierto. El límite era 1,02.
- Abrir el panel mientras se gira la cámara ya no corta el giro: acaba al soltar el botón.
- Tras la prueba del usuario, «Jugar» es más grande y dorado, los costes de los edificios son más pequeños y vuelven a verse las barras de vida, que habían desaparecido al quitar nanogui.

## Orden y dependencias

Las fases van en orden. La 3 y la 4 necesitan las imágenes de la 1 y el estilo de la 2.
