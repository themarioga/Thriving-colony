# Migrar la interfaz a RmlUi: plan

Estado: terminado y unido a `master` el 30-12-2026.

Qué se hace y por qué está en [spec.md](spec.md). Este documento dice en qué orden.

## Reglas

- Se trabaja en la rama `rmlui`. `master` sigue jugable con nanogui hasta el final.
- Cada fase termina compilando, con sus comprobaciones pasadas y en su propio commit.
- nanogui y RmlUi conviven de la fase 1 a la 5: cada pantalla usa una u otra, nunca las dos a la vez en la misma pantalla. La excepción es la partida, donde el HUD y la pausa pueden ir por separado.
- Las pruebas automáticas se hacen en una pantalla virtual y las de pantalla completa, también en GNOME.

## Fase 0. Preparación

- [x] Tomar las decisiones de la sección 9 de la especificación (30-12-2026).
- [x] Unir `arreglos-y-specs` a `master` y subirlo.
- [x] Instalar FreeType: `sudo apt install libfreetype-dev`.
- [x] Crear la rama `rmlui` desde `master`.
- [x] Guardar capturas de todas las pantallas actuales, en los dos idiomas y a 1280x720 y 1920x1080, para comparar. Están en `test/capturas-nanogui/` y el programa que las hace, en `test/herramientas/`. Git ignora `test/`, así que solo existen en el equipo de desarrollo.
- [x] Pasar el juego a C++17.

**Terminada cuando:** el juego funciona igual en C++17 y están las capturas.

## Fase 1. RmlUi dentro del juego

Es la fase que decide si se sigue. No migra ninguna pantalla.

- [x] Añadir el submódulo `extern/RmlUi` (`https://github.com/mikke89/RmlUi.git`), en el commit de la versión 6.3 y con `shallow = true`.
- [x] Compilar desde el Makefile en `obj/RmlUi/` solo el núcleo, el depurador, el dibujado de OpenGL 3 y la parte de GLFW.
- [x] Parar `make` con un mensaje claro si falta el submódulo, y explicar en el README cómo descargarlo.
- [x] Crear `UI` y `UISystem`: arranque, cierre, tamaño, escala y registro.
- [x] Dibujar un documento de prueba en `Window::endScene`, sobre el menú y sobre una partida.
- [x] Restaurar el estado de OpenGL que necesita el motor.
- [x] Activar el depurador de RmlUi con F8, solo al compilar con `make UIDEBUG=1`. Hasta la fase 2 se ve, pero no recibe el ratón.

**Comprobar:**
- La escena se ve idéntica con y sin el documento de prueba: terreno, cielo, barras de vida y vídeo del menú.
- No hay errores nuevos de OpenGL. Ya había algunos del motor; se comparan con los de antes.
- Los fps no bajan de 60 a Full HD.
- Cambiar de resolución y entre ventana y pantalla completa redimensiona bien el documento.

**Si falla:** se para aquí. Solo se habría perdido esta fase, y queda la nanogui nueva como alternativa.

**Resultado (30-12-2026): se sigue adelante.** Con un documento de prueba, en el menú y en una partida en pausa:

- Ni un píxel distinto fuera del documento, ni al quitarlo.
- El estado de OpenGL queda igual y no hay errores en 30 fotogramas.
- Cuesta unos 0,06 ms por fotograma a 1920x1080 en la RTX 4060 Ti (de 0,41 a 0,46 ms), medido en una ventana oculta.
- El tamaño y la escala siguen a la ventana en las tres resoluciones, en ventana y a pantalla completa, en una pantalla virtual. Falta verlo en GNOME, que queda para la fase 3.

## Fase 2. Pantallas sencillas

Victoria, derrota y pausa: poco contenido y toda la mecánica.

- [x] `UIScreen`: abrir y cerrar documentos, botones y cierre aplazado.
- [x] `common.rcss`: fuente, colores y botones, comparando con las capturas.
- [x] Pasar los eventos de `Mouse` y `Keyboard` a `UI`.
- [x] Idiomas con `TranslateString`.
- [x] `end.rml` (victoria y derrota) y `pause.rml`.

**Comprobar:** ganar, perder, pausar y continuar 10 veces, y salir desde la pausa, con AddressSanitizer. Los textos salen en los dos idiomas.

**Resultado (30-12-2026):** todas las comprobaciones pasan, sin errores de memoria, con clics simulados en una pantalla virtual.

- `WinMenu` y `DefeatMenu` eran iguales salvo el texto: ahora son una sola clase, `EndMenu`.
- El aspecto coincide con las capturas, salvo diferencias de 1 o 2 píxeles en el ancho de los textos. RmlUi redondea el tamaño de la letra a píxeles enteros: conviene tenerlo en cuenta al elegir los tamaños de las demás pantallas.

## Fase 3. Menú principal

- [x] `start.rml` con sus tres pantallas, colocadas en el marco del vídeo.
- [x] Listas desplegables, con el valor guardado seleccionado.
- [x] Sonido de clic en los mismos sitios que ahora.
- [x] Recargar el documento al cambiar de idioma.
- [x] Actualizar la resolución de la lista si la ventana no cabía.

**Comprobar:** todas las combinaciones de idioma, resolución y modo, y que se guardan al reiniciar. En GNOME, que la pantalla completa sigue bien y el monitor no cambia. Empezar partida con las dos razas y los tres mapas.

- [x] Comprobar en GNOME la pantalla completa, el cambio a ventana y el sonido de los clics. Probado por el usuario el 30-12-2026, todo bien.

**Resultado (30-12-2026):** probadas con clics simulados las 12 combinaciones de idioma, resolución y modo, y las 6 de raza y mapa, sin errores de memoria. Los ajustes se conservan al reiniciar.

- El aspecto coincide con las capturas, menos el pico triangular que unía cada lista con sus opciones, que no se ha imitado.
- El menú se centra con RCSS, así que se ha quitado de `Window` el aviso de cambio de tamaño, que ya no usaba nadie.

## Fase 4. HUD: información

- [x] `hud.rml` con los recursos y los avisos, y `loading.rml` con la barra de carga.
- [x] Modelo de datos del HUD, que copia los valores del jugador.
- [x] Barra de carga funcionando desde `Map::loadProgress`.

**Comprobar:** los números coinciden con los del juego, los avisos salen en orden y la barra avanza durante la carga. Tres partidas seguidas empiezan sin nada de la anterior.

**Resultado (30-12-2026):** la barra muestra en cada paso de la carga el progreso que le da `Map::loadProgress`. Los números coinciden, los avisos salen en orden y esperan durante la pausa, y las partidas seguidas empiezan sin nada de la anterior.

- Los textos de depuración de `Hud` (`InitDebug` y `debug`) se han borrado: nadie los llamaba y dependían del panel antiguo.
- Un clic sobre un aviso llega ahora al mapa. Antes lo bloqueaba.
- RmlUi recorta la sombra de un panel antes de difuminarla, así que sin desplazamiento no se ve. Faltaba desde la fase 2 en la pausa y el final. Ahora se hace con varias sombras sin difuminar, en `common.rcss`.

## Fase 5. HUD: edificios y panel

La parte más grande.

- [x] Botones de edificios como lista, con grupos, colores y visibilidad.
- [x] Ayudas emergentes, sin salirse de la pantalla.
- [x] Panel de la ciudad: pestañas, lista de tropas y colas con progreso.
- [x] `isOverGUI()` pregunta a `UI`: el mapa sigue ignorando los clics y la rueda que son de la interfaz.
- [x] Mostrar el botón de `AdvancedR` en el establo, con su texto en los dos idiomas, en un commit separado.
- [x] Repasar la sección 6: ningún fallo ya arreglado ha vuelto.

**Comprobar:**
- Construir cada edificio desde su botón, y que aparece solo en los mapas que lo permiten.
- Crear cada tropa, verla en su cola, desplegarla y retirarla.
- Un clic en un botón no selecciona, no construye y no mueve nada en el mapa; un clic justo fuera del panel, sí.
- La cámara sigue moviéndose con el borde de la pantalla, girando y haciendo zoom.
- Partida completa contra la IA, con AddressSanitizer.

**Resultado (30-12-2026):** probado con clics simulados y AddressSanitizer: los 11 edificios construidos desde su botón, cada tropa entrenada, desplegada y retirada, y las ayudas de todos los botones, también en las esquinas de la ventana.

- La pestaña «Edificio principal» ya no sale vacía la primera vez que se abre el panel.
- Las tres colas se ven igual. La del cuartel tenía más margen y siempre mostraba la barra de desplazamiento.
- Una ayuda sin sitio debajo se pone encima, y nunca sale de la ventana.
- Los tres mapas permiten todos los edificios, así que ocultar botones y grupos se ha probado llamando a `setButtonStatus`.
- nanogui ya no dibuja nada, pero se sigue iniciando hasta la fase 6.

## Fase 6. Quitar nanogui

- [x] Borrar `src/GUIEngine`, `include/nanogui`, `include/nanovg`, `lib/libnanogui.so` y `lib/libnanovg.a`.
- [x] Quitar nanogui y Eigen del Makefile. Algunas cabeceras usan `<map>` sin incluirlo, porque hoy les llega a través de Eigen; hay que añadirlo.
- [x] Actualizar el README, `CLAUDE.md` y `docs/CODEBASE_MAP.md`.
- [x] Compilar desde cero en una carpeta limpia, siguiendo solo el README.

**Comprobar:** los diez criterios de aceptación de la sección 7 de la especificación.

**Resultado (30-12-2026):** se cumplen los criterios, menos lo que hay que ver en un escritorio real.

- Un clon nuevo compila siguiendo el README, y sin el submódulo `make` dice cómo descargarlo.
- Las pantallas caben también en 4:3, 16:10 y 21:9.
- A Full HD, en el equipo de desarrollo, un fotograma con la interfaz tarda unos 0,4 ms.
- `es.json` tiene ahora 100 textos: `Army size` se ha quitado, porque su etiqueta estaba siempre oculta.
- Corregido un fallo anterior a la migración: si al pulsar «Desplegar» había una tropa bajo el cursor, ningún clic en el suelo desplegaba.

## Fase 7. Cierre

- [x] Que lo pruebe una persona en su escritorio: ventana, pantalla completa y sonido.
- [x] Probar con clics simulados tres partidas de 5 minutos y el giro de la cámara con el botón central.
- [x] Probar lo mismo a mano. Probado por el usuario, confirmado el 31-12-2026.
- [x] Unir la rama a `master`, con permiso del usuario.
- [x] Si se quiere, empezar el rediseño. Tiene su propia especificación: [interfaz](../../interfaz/spec.md).

## Orden y dependencias

```
0 ─ 1 ─ 2 ─┬─ 3 ─────┬─ 6 ─ 7
           └─ 4 ─ 5 ─┘
```

La fase 3 no depende de la 4 ni de la 5, así que se puede cambiar el orden. La 1 y la 5 son las de más riesgo: la 1 por OpenGL y la 5 por tamaño y por los clics.
