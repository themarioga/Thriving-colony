# Rediseño de la interfaz: plan

Estado: listo para empezar. Qué se hace y por qué está en [spec.md](spec.md).

## Reglas

- Se trabaja en la rama `interfaz`.
- Cada fase termina compilando, con sus comprobaciones pasadas y en su propio commit. El juego se puede jugar al final de cada una.
- Las pruebas se hacen en una pantalla virtual, sin sonido y con AddressSanitizer, con el programa de `test/herramientas/`, que no está en git.
- Cada pantalla se compara con su captura de `maqueta/`.

## Fase 0. Decisiones y punto de partida

- [x] Preguntar al usuario las dos decisiones de la sección 9 y apuntar su respuesta allí (31-12-2026).
- [ ] Crear la rama `interfaz`.
- [ ] Guardar capturas de todas las pantallas actuales y medir lo que cuesta dibujar la interfaz a Full HD.

## Fase 1. Imágenes y prueba en RmlUi

Va primero porque decide si los marcos y los iconos funcionan. Todavía no cambia ninguna pantalla.

- [ ] Pasar el generador de iconos a `extras/iconGenerator`, con rutas por parámetro y salida en TGA. El borrador está en `test/herramientas/interfaz/`.
- [ ] Generar los 19 dibujos de cada raza, con la marca de espada o arco en los jinetes.
- [ ] Generar los marcos sin grano, el grano aparte, los iconos blancos de interfaz y los cristales.
- [ ] Añadir Chakra Petch 500, 600 y 700 a `media/ui/fonts/`, con su licencia, y cargarla.
- [ ] Documento de prueba con un panel de 1252×146, uno de 366×496, los dos botones y 14 casillas en gris.

**Comprobar:** marcos nítidos y sin estirar en las dos resoluciones, iconos limpios, tildes y ñ, y el coste del criterio 10.

**Si falla:** se usa la alternativa de la sección 8 y se apunta en la especificación antes de seguir.

## Fase 2. Estilo común, menú y pausa

- [ ] `common.rcss`: colores, letras, panel, botón, casilla, listas, barras de progreso y de desplazamiento.
- [ ] `start.rml` y tarjetas de raza en `StartMenu`.
- [ ] `pause.rml`, con el velo que recibe los clics.
- [ ] `end.rml` y `loading.rml`, con el estilo de la pausa.
- [ ] Repasar `hud.rml` lo justo para que la partida siga usable con el estilo nuevo.

**Comprobar:** criterios 1 a 3 en estas pantallas, y el 8. Empezar partida con las dos razas y los tres mapas, cambiar de idioma y volver al menú conservando raza y mapa.

## Fase 3. Partida

- [ ] Barra de recursos y avisos.
- [ ] Iconos, costes y «se puede pagar» en los botones de `HudScreen`.
- [ ] Barra de construcción, con la visibilidad por mapa de ahora.
- [ ] Pestaña para ocultarla y mostrarla.
- [ ] Ayudas con título y costes.
- [ ] Acortar los cinco textos en inglés y añadir los nuevos a `es.json`.

**Comprobar:** criterios 1 a 3 en la partida, y 5, 6 y 9. Un mapa de prueba con edificios desactivados, para ver que desaparecen sus grupos.

## Fase 4. Panel de la ciudad

- [ ] Panel a la derecha, con sus cuatro pestañas.
- [ ] Tropas guardadas en casillas, con la elegida y desplazamiento, en lugar de la lista.
- [ ] Filas de unidades con coste, en gris si no se puede pagar o la cola está llena.
- [ ] Mapa activo con el panel abierto, en `GameState::Input`.

**Comprobar:** criterios 1 a 3 en el panel, y 7 y 12. Entrenar las siete unidades, desplegar una, desplegar todas y retirarlas, con las dos razas. Con el panel abierto: pulsar otro edificio cambia de pestaña, Escape lo cierra y un segundo Escape pausa.

## Fase 5. Cierre

- [ ] Repetir todos los criterios de la sección 7 y las pruebas que ya existen.
- [ ] Quitar de los RML, los RCSS y el C++ lo que ya no se use.
- [ ] Actualizar `docs/CODEBASE_MAP.md`: imágenes, generador de iconos y, en la guía de cambios, que una unidad o un edificio nuevo necesita su icono en las dos razas.
- [ ] Quitar este spec de los pendientes de `CLAUDE.md`.
- [ ] Que el usuario lo pruebe en una partida, también en GNOME a pantalla completa.
- [ ] Unir la rama a `master`, con su permiso.

## Orden y dependencias

Las fases van en orden. La 3 y la 4 necesitan las imágenes de la 1 y el estilo de la 2.
