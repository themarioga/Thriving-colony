# Tutorial: plan

Estado: terminado y unido a `master` el 1-1-2027. Qué se hace y por qué está en [spec.md](spec.md). Este documento dice en qué orden.

## Reglas

- Se trabaja en la rama `tutorial`.
- Cada fase termina compilando, con sus comprobaciones pasadas y en su propio commit. El juego se puede jugar al final de cada una.
- Las pruebas se hacen en una pantalla virtual, con clics y teclas simulados, con el programa de `test/herramientas/`, que no está en git. Lo que se pueda comprobar sin ratón va a `tests/`, para que lo repita `make test`.
- Los textos nuevos se escriben con su traducción en el mismo commit.

## Fase 0. Decisiones

- [x] Preguntar al usuario los tres puntos de la sección 9 de la especificación y apuntar la respuesta allí (1-1-2027).

## Fase 1. Mapa y acceso

Un tutorial sin pasos, pero al que ya se entra y del que se sale bien.

- [x] `media/maps/tutorial/`, con el terreno de Tutorial 1, las posiciones nuevas y solo los archivos que usa.
- [x] `IA.passive` e `IA.mainBuilding.hp`.
- [x] Botón Tutorial en el menú principal.
- [x] Quitar Tutorial 1 de `maplist.json` y su carpeta `level1_map`, con su terreno ya en `tutorial/`.
- [x] Tutorial 2 pasa a ser «Frozen Valley» en `maplist.json`, y se gana al destruir el ayuntamiento enemigo. Su carpeta sigue siendo `level2_map`. Cambiar su nombre en los mensajes de `tests/ia.cpp`.
- [x] Ajustar las posiciones: que quepan los edificios del tutorial y que la tropa de guardia no vea la ciudad del jugador.

**Comprobar:** criterio 1. En Frozen Valley, construir un hospital ya no gana la partida, y destruir el ayuntamiento enemigo sí. El enemigo no construye ni entrena nada en 10 minutos. Captura del menú a las dos resoluciones y en los dos idiomas.

## Fase 2. Motor de pasos y cámara

- [x] Clase `Tutorial`: tabla de pasos, condiciones, objetivos que se marcan y se desmarcan, saltar y continuar.
- [x] `TutorialScreen` y `tutorial.rml`.
- [x] Pasos 1 a 5.
- [x] Prueba en `tests/` que recorra la tabla: todos los pasos tienen título, texto y traducción.

**Comprobar:** los pasos 1 a 5 con el ratón y el teclado simulados, y que ninguno avanza sin hacer nada durante 30 s. **Enseñar al usuario una captura del panel antes de seguir**, porque las demás fases lo llenan de texto.

## Fase 3. Ciudad

- [x] `highlight` en el HUD, con el borde que late.
- [x] Edificios que aparecen paso a paso (decisión 3).
- [x] Completar metal y ciudadanos cuando falten.
- [x] Pasos 6 a 10.

**Comprobar:** los pasos con clics de verdad. Gastar todo el metal a propósito, construir antes de tiempo y cancelar una obra con el clic derecho. Medir las esperas.

## Fase 4. Tropas y final

- [x] Zona marcada en el terreno.
- [x] Corregir la R que gira y retira a la vez.
- [x] Patrulla enemiga del paso 15, lanzada por el tutorial.
- [x] Refuerzos si mueren las tropas.
- [x] Quitar la última muralla si el jugador se encierra.
- [x] Pasos 11 a 17, y el título propio de la pantalla final.

**Comprobar:** criterios 2, 3, 5 y 6. La R, con una tropa elegida y colocando la torre. Las murallas, arrastrando con el ratón simulado: una fila, una a una con clics sueltos, y cerrando la ciudad entera.

## Fase 5. Cierre

- [x] Repasar los textos en los dos idiomas, a 1280x720 y 1920x1080 (criterios 7 y 8).
- [x] Una partida normal después del tutorial, y dos tutoriales seguidos (criterio 9).
- [x] `make -j test` y las pruebas del juego completas (criterio 10).
- [x] Coste por fotograma del panel. El límite es 0,5 ms a Full HD, el mismo que tuvo la interfaz.
- [x] Que lo juegue el usuario, y ajustar textos y ritmo con lo que diga.
- [x] Actualizar `docs/CODEBASE_MAP.md`: clase nueva, claves del JSON del mapa y cómo añadir un paso.
- [x] Mover la carpeta a `docs/specs/implemented/` y actualizar `CLAUDE.md`.

## Resultados

Se apuntan aquí al terminar cada fase.

### Fase 1 (1-1-2027)

- Ayuntamientos en (4040, 4440) y (6440, 6040), centrados en su celda. La guardia, en (6040, 5720), y el cuartel enemigo, en (7040, 6160).
- El radio de construcción es de 1500 y no de 2000, para que la guardia no vea ningún edificio del jugador. Dentro no hay ninguna celda en ladera.
- El jugador empieza solo con el ayuntamiento: la siderurgia la construye en el paso 9. Hasta entonces no gana metal.
- Clave nueva en el JSON, además de las previstas: `IA.troops`, para la guardia. La crea `UnitManager::placeTroop`, gratis y sin cuartel, que también servirá para la patrulla y los refuerzos.
- Los cuatro botones caben en el menú sin cambiar medidas.
- `make test` lo repite: `tests/ia.cpp`, con `ia tutorial`.
- De momento salen todos los edificios en la barra, hasta que haya pasos (fase 3).

### Fase 2 (1-1-2027)

- `Tutorial` y `TutorialScreen`, con los pasos 1 a 5 hechos con ratón, rueda y teclado simulados, a las dos resoluciones y en los dos idiomas.
- Lo que se hace con la cámara cuenta desde que empieza cada paso, y no desde antes: al moverla es fácil girar o hacer zoom sin querer, y el paso pasaría sin leerse. En los de construir y entrenar, lo hecho antes sí contará.
- Con los objetivos cumplidos, el paso se queda 1 s para que se vean marcados.
- Los controles van entre `<em>` y `</em>` en los textos, también en la traducción.
- La cámara empieza a 1200 en vez de a 750, para que se vea algo más que el ayuntamiento.
- El total de pasos sale de la tabla: de momento pone «de 5», y tras el último se cierra el panel.

### Fase 3 (1-1-2027)

- Pasos 6 a 10 hechos con clics simulados, a las dos resoluciones y en los dos idiomas: quedarse sin metal, cancelar con el clic derecho, cerrar la barra y construir antes de tiempo (esto último, en `tests/`).
- Esperas: 25 s para la casa y 34 s para el cuartel, con la siderurgia por colocar mientras tanto.
- El mapa empieza sin ningún edificio en la barra ni «Ampliar zona», y cada paso enseña los suyos. La fase 4 tiene que enseñar los demás que use.
- Late una sola cosa a la vez: la primera que el jugador no ha encargado. Si la barra está cerrada, late «Construir»; con las tropas, el botón del panel, la pestaña y la tropa, en ese orden. Mientras se coloca un edificio no late nada.
- El metal se completa solo hasta el coste de lo que late, con un aviso.
- Al saltar un paso, lo que pedía se da hecho y gratis: el edificio, terminado, y la tropa, en el ayuntamiento (`UnitManager::giveTroop`).

### Fase 4 (1-1-2027)

- Los 17 pasos, completados con ratón y teclado simulados sin saltar ninguno, en español a 1280x720 y en inglés a 1920x1080: 3 minutos y medio, con los clics instantáneos. También saltando todos menos el último.
- **Espera más larga: 42 s**, la de la torre, si el resto se hace al instante. Pasa por poco del límite de 40 (criterio 6), pero solo para un robot: lo que una persona tarde en entrenar, desplegar y levantar las murallas se descuenta.
- El círculo está a 1000 unidades del ayuntamiento, hacia el enemigo. La patrulla espera en el suyo, a más de 750 de cualquier torre o tropa, para que no muera sola antes de que el jugador aprenda a atacar.
- El paso 16 no cuenta una tropa que acaba de llegar al ayuntamiento: tiene que haber estado en el mapa. Si no queda ninguna fuera, la nueva llega al mapa.
- En el paso 17 hay siempre dos tropas como mínimo. Con una, quien ataca el ayuntamiento sin hacer caso a la guardia necesitaba unas diez rondas; con dos tarda 94 s, y 45 si ataca antes a la guardia.
- Saltar el paso de las murallas no las construye: nada más las necesita. Saltar el último cierra el panel, sin ganar.
- Errores del juego corregidos, que también pasaban en las partidas normales:
  - la R giraba el edificio y retiraba la tropa elegida;
  - con una tropa elegida, «Desplegar» y el clic derecho movían esa tropa, y la nueva no salía;
  - con más guerreros que sitio, los ciudadanos bajaban de 0 y no se podía construir nada.

### Fase 5 (1-1-2027)

- **Textos:** medidos los 17 pasos en los dos idiomas y a las dos resoluciones, con el panel de la ciudad abierto, la barra, los avisos más largos y los controles al construir. Nada se sale del panel y el panel no tapa nada. El más alto es el 13, en español: 343 px de 720.
- **Partidas seguidas:** tras ganar, el segundo tutorial empieza de cero. Después, en Grim Hollow con Kaonov, están los 12 botones de la barra, la IA construye y no queda nada del tutorial.
- **Coste del panel:** menos de 0,01 ms por fotograma a 1920x1080 en la RTX 4060 Ti (0,34 ms con él y sin él), y 0,0004 ms el `Tutorial::Update`. Medido en una ventana oculta.

**Lo que ha dicho el usuario al jugarlo:** las obras son lentas y se tarda demasiado en tener ciudadanos para las tropas de la batalla final. Cambios, solo en el mapa del tutorial:

| | Antes | Ahora |
|---|---|---|
| Casa / cuartel / torre | 25 / 35 / 50 s | 7,5 / 10,5 / 15 s (`game.building_time`: 0,3) |
| Ciudadanos | 1 cada 5 s | 6 cada 5 s (`game.citizen_increment`) |
| Sitio para habitantes, con una casa | 10 | 35 (`player.initial_people`: 25) |
| De dos tropas a cinco | nunca, sin más casas | 13 s |
| Tutorial entero, con clics instantáneos | 3 min 30 s | 2 min 10 s |

Con sitio para 10, las dos tropas (12 guerreros) ya lo llenaban y no llegaba nadie más. El paso 7 pasa a ser informativo, con «Continuar»: la casa se terminaba antes de poder leerlo.

**Lo que se ha añadido después, a petición del usuario:** roca con relieve en el suelo del mapa (`map.detail_texture`), 52 árboles secos en el borde (`map.scenery`) y la bandera de la tropa elegida, que se levanta, crece y cambia de color en todas las partidas. El usuario lo ha jugado y lo ha dado por bueno.
