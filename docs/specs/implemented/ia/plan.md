# Arreglar la IA enemiga: plan

Estado: terminado y unido a `master` el 1-1-2027. Qué se hace y por qué está en [spec.md](spec.md). Este documento dice en qué orden. Los códigos (E1, D1…) son los errores de su sección 3.

## Reglas

- Se trabaja en la rama `ia`.
- Cada fase termina compilando, con sus comprobaciones pasadas y en su propio commit.
- Después de cada fase se repite la medida de la fase 0 y se apunta el resultado al final de este documento.
- Los umbrales de `BehaviourTree::init` no se tocan hasta la fase 6.

## Fase 0. Poder medir

- [x] **Lo primero, y bloquea todo lo demás:** preguntar al usuario los tres puntos de la sección 7 de la especificación, esperar su respuesta y apuntarla allí.
- [x] Crear la rama `ia`.
- [x] Programa de prueba en `tests/`, enlazado con el juego sin `main.cpp`: arranca un mapa, avanza fotogramas y escribe cada pocos segundos los recursos, edificios, tropas, prioridad y decisión de la IA.
- [x] Poder fijar la personalidad y los recursos iniciales desde la prueba.
- [x] Objetivo `make test`, con AddressSanitizer, sin mostrar la ventana y sin sonido. El tiempo es simulado: un minuto de partida dura cerca de un segundo.
- [x] Guardar la medida inicial con recursos normales e ilimitados.

**Terminada cuando:** la medida repite el bloqueo en dos tropas. Lo repite (31-12-2026); con recursos ilimitados sale un taller más que en la medida del spec.

## Fase 1. Que no se quede parada

Va primero porque arreglar la defensa sin esto bloquearía a la IA (D4).

- [x] Separar «hace falta» de «se puede pagar» en `CBuild` y `CRecruit` (P1).
- [x] Borrar la prioridad cuando ya no hace falta, y solo darla por cumplida si la acción sale bien (P1, C7, E6).
- [x] No esperar al cristal sin tener cantera (P7).
- [x] Separar el nombre de la decisión del tipo real (D4).
- [x] Evaluar defensa y ataque antes que la prioridad (P2).
- [x] Pedir casas si faltan ciudadanos y no caben más: era otra espera sin fin.
- [x] Adelantado de la fase 5: meter en el árbol todas las ramas de Unhappy y VeryUnhappy (P4). Sin eso, VeryUnhappy no tenía cantera.

**Comprobar:** una prioridad de tropa que deja de hacer falta se borra en la siguiente evaluación. Lo comprueba `make test`, junto con el resto de la fase (31-12-2026).

## Fase 2. Ejército

- [x] Contar tropas vivas por tipo y quitar `troopsAmount` (E3). También lo usa el panel de depuración del HUD.
- [x] Sustituir los `require*` y los contadores por consultas a `BuildingManager` (E2, E5).
- [x] Elegir el grupo más alejado de su objetivo (E1).
- [x] Rehacer `ARecruit` con el edificio que corresponde a cada tropa, que ya viene en `buildingType` (E4).

**Comprobar:** criterios 1, 5 y 6. Se cumplen, y los comprueba `make test` (31-12-2026).

Para la fase 6: VeryHappy no llega a tener taller (necesita nivel 300) y gana antes con soldados básicos. Y con nivel de sobra, las tropas cuerpo a cuerpo nuevas son todas `Idol`, porque va primero en el árbol y cuesta lo mismo.

## Fase 3. Defensa y ataque

- [x] Arreglar `getUnderAttack()` (D1, D2, D3).
- [x] Atacar en grupo (D5).
- [x] Recuperar la retirada y cambiar el nombre de `areTroopsDeployed` (D6).

- [x] Que las tropas lleguen a su destino (U1).

**Comprobar:** criterio 3, con y sin prioridad pendiente. Se cumple, y lo comprueba `make test` (31-12-2026).

- Al defender salen hacia el atacante más cercano, y atacan a lo que encuentren por el camino.
- Las que ya no tienen nada que hacer cerca de la ciudad vuelven al ayuntamiento cuando acaba el ataque, para salir en el siguiente grupo.

Para la fase 6: VeryHappy ataca con dos soldados, porque su umbral es 10; el de las demás es 100.

## Fase 4. Construcción

- [x] Distancia real y metal suficiente para ampliar y construir (C2, C3).
- [x] Quitar la excepción de la IA en `Player::increaseBuildableRange` (C4). Solo después de lo anterior.
- [x] Posición comprobada igual a la devuelta, y caso sin hueco (C5, C6).
- [x] Contar lo que está en obras, también la producción, y descontarlo si se destruye.
- [x] La IA tarda en construir lo que dice el JSON (C1), y Drorania pasa a los tiempos de Kaonov (decisión 2). El cuartel pasa de 1 a 35 s en las dos razas.
- [x] Rehacer la condición de las casas (P5).

- [x] El establo y el taller esperan al primer soldado: con obras reales, Happy se pasaba 100 s ahorrando para la cantera sin tener ninguno.

**Comprobar:** criterios 2 y 7, y que no encarga dos veces lo mismo mientras está en obras. Se cumple, y lo comprueba `make test` (31-12-2026).

El criterio 1 pasa a medirse a los 95 s: los 60 de antes más los 35 que tarda ahora el cuartel.

Para la fase 6: cuando no tiene nada mejor que hacer, construye casas sin parar (`LastChoiceHouse`), y llega a 40 o 60 en 10 minutos. Suben el nivel de la ciudad, y con él lo que pide de siderurgias y canteras.

## Fase 5. Personalidades

- [x] Una sola función que monta el árbol a partir del orden de la ciudad.
- [x] Probar las cinco por separado.
- [x] Elegir al azar entre las personalidades de `IA.behaviours`, en el JSON del mapa (P3, decisión 1). Tutorial 2 lleva VeryHappy y Happy; Grim Hollow, las cinco.
- [x] Dejar un solo reloj, de 1 s (P6, decisión 3).

**Comprobar:** criterios 1 a 3 y 5 a 7. Se cumplen, y lo comprueba `make test` (31-12-2026); el 4 queda para la fase 6. Los criterios 1, 2, 6 y 7 se miran con cada personalidad, y el 3 y el 5 solo con Neutral.

- Con la función única, las 10 partidas de prueba salen idénticas a las de antes, segundo a segundo.
- El reloj único da los mismos resultados: los dos que había ya iban a 1 s.
- Tutorial 2, con Drorania: VeryHappy gana a los 5 minutos a un jugador que no hace nada, y Happy no le gana en 10.

## Fase 6. Ajuste y cierre

- [x] Jugar partidas completas con las dos razas y ajustar los umbrales.
- [x] Medir los fps con 20 tropas o más por bando.
- [x] Criterios 4 y 8.
- [x] Actualizar `docs/CODEBASE_MAP.md`.
- [x] Que lo pruebe el usuario, y unirla a `master` con su permiso (1-1-2027).

**Comprobado** con `make test` (31-12-2026):

- **Casas de relleno:** solo si caben menos de 20 ciudadanos más. En 10 minutos construye entre 21 y 25 casas, en lugar de 40 o 60.
- **VeryHappy:** ataca con la misma fuerza que las demás (100, antes 10), y pide 150 de nivel para el establo y el taller (antes 200 y 300).
- **Criterio 4:** nunca pasa más de 24 s sin decidir nada.
- **Criterio 8:** `ia series` juega tres partidas seguidas pasando por el menú, sin errores de memoria. No mira si queda memoria sin liberar.
- **Fps:** a 1920x1080 con una RTX 4060 Ti, con la ventana oculta, un fotograma cuesta 1,1 ms con 20 tropas por bando y 2,2 con 40.

## Medidas

Con `make test`: 60 s en `test_map`, la IA con Kaonov. En cada casilla, tropas vivas y edificios nuevos.

| Fase | Recursos | VeryHappy | Happy | Neutral | Unhappy | VeryUnhappy |
|---|---|---|---|---|---|---|
| Antes | Normales | 0 y 5 | 1 y 5 | 2 y 8 | 2 y 8 | 4 y 10 |
| Antes | Ilimitados | 2 y 54 | 2 y 56 | 2 y 57 | 2 y 56 | 5 y 50 |
| 1 | Normales | 0 y 5 | 1 y 5 | 2 y 8 | 2 y 9 | 4 y 10 |
| 1 | Ilimitados | 2 y 55 | 2 y 57 | 2 y 57 | 2 y 57 | 5 y 54 |
| 2 | Normales | 0 y 5 | 1 y 5 | 2 y 8 | 3 y 9 | 4 y 10 |
| 2 | Ilimitados | 18 y 24 | 25 y 22 | 27 y 19 | 33 y 10 | 31 y 14 |
| 3 | Normales | 0 y 5 | 1 y 5 | 2 y 8 | 3 y 9 | 4 y 10 |
| 3 | Ilimitados | 21 y 28 | 25 y 33 | 34 y 23 | 43 y 14 | 43 y 14 |

Partidas de 10 minutos con recursos normales, antes de los cambios:

- VeryHappy: gana a los 306 s a un jugador que no hace nada, con solo dos tropas.
- VeryUnhappy: se queda en 5 tropas, parada esperando cristal (P7).
- Neutral, en `level2_map` y con Drorania: se queda en 2 tropas, también por P7.

Las mismas partidas después de la fase 1: ninguna se queda parada. Neutral y VeryUnhappy tienen cantera, establo y taller a los 5 minutos. El ejército sigue bloqueado y acumulan talleres (hasta 16), que es lo que arregla la fase 2.

Después de la fase 2, a los 10 minutos: Happy tiene 12 tropas, Neutral 17, Unhappy 15 y VeryUnhappy 20, de los tres grupos y con un solo taller. VeryHappy gana a los 4 minutos, con 5. El jugador sigue sin hacer nada.

Después de la fase 3, las tropas llegan a su destino y atacan en grupo: a un jugador que no hace nada, Neutral, Unhappy y VeryUnhappy le ganan entre los 8 y los 10 minutos, y VeryHappy a los 4. Happy todavía no le gana a los 10.

Después de la fase 4, con obras reales y recursos normales, la primera tropa llega antes de los 48 s en Neutral, Unhappy y VeryUnhappy, a los 90 en Happy y a los 120 en VeryHappy. A un jugador que no hace nada le ganan VeryHappy a los 4 minutos, VeryUnhappy a los 8, Neutral a los 9 y Unhappy a los 10; Happy todavía no a los 10. Con recursos ilimitados tienen entre 20 y 27 tropas a los 90 s. Estas medidas no se comparan con la tabla, que es con obras instantáneas.

Después de la fase 6, con recursos normales y un jugador que no hace nada: el primer ataque llega entre los 7 y los 10 minutos, con 12 o 14 tropas. VeryUnhappy gana a los 8, y Unhappy y Neutral a los 9; Happy y VeryHappy no ganan en 10. En Tutorial 2, con Drorania, VeryHappy todavía no ha atacado a los 10. Con recursos ilimitados tienen 25 o 26 tropas a los 90 s.
