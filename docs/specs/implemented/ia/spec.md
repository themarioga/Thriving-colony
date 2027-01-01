# Arreglar la IA enemiga: especificación

Estado: **implementado**, 1-1-2027. Los errores que describe son los de antes del arreglo. Las decisiones tomadas están en la [sección 7](#7-decisiones-tomadas). El orden de trabajo está en [plan.md](plan.md).

## 1. Por qué

La IA tiene un árbol de comportamiento completo, con defensa, ataque, ciudad y ejército, pero varios errores dejan sin efecto buena parte. Hoy no se defiende, no pasa de dos tropas y juega siempre con la misma personalidad.

### Medido en una partida

Una partida de 60 s por caso en `test_map`, sin que el jugador haga nada, con los errores ajenos a la IA ya arreglados:

| | Recursos normales | Recursos ilimitados |
|---|---|---|
| Edificios nuevos | 3 School, 2 House | 37 House, 4 School, 4 Quarry, 3 Siderurgy, 3 Workshop, 1 Barrack, 1 Barn |
| Tropas | 0 | 2, desde el segundo 12 hasta el final |
| Defensa | no se activa | no se activa |

Es una sola ejecución por caso: sirve de punto de partida, no de media.

## 2. Objetivos

1. La IA forma un ejército que crece con su economía y usa todos los tipos de tropa.
2. Se defiende cuando atacan su ciudad.
3. Ninguna decisión la deja parada.
4. Funcionan las cinco personalidades.
5. Sigue las mismas reglas que el jugador: costes, tiempos de obra y límite del terreno.

### Fuera de alcance

- Reescribir el árbol de comportamiento o cambiar de técnica.
- Niveles de dificultad.
- Que la IA construya torres y murallas: hay umbrales, pero ningún nodo del árbol las usa.
- Que las torres ataquen y que `damageModifier` se aplique. Afecta a los dos bandos y hay que decidirlo aparte.
- Equilibrar costes y estadísticas de los JSON, salvo los tiempos de obra (decisión 2).

## 3. Errores

«Medido» significa que se ha visto en la partida de prueba; «leído», que se deduce del código y falta reproducirlo.

### 3.1 Ejército

| Nº | Dónde | Qué pasa | Base |
|---|---|---|---|
| E1 | `CRecruit.cpp`, `BehaviourTree.cpp` | **Bloqueo en dos tropas.** Con una de cada tipo, los dos ratios valen 0,5 y ya no son menores que sus umbrales (0,5 y 0,45). El hueco lo tendría que llenar el asedio, pero lo impide E2 | Medido |
| E2 | `ABuild.cpp:55` | El Workshop limpia `requireBarrack` y no `requireWorkshop`: nunca recluta asedio y sigue construyendo talleres | Medido |
| E3 | `UnitManager.cpp:161` | `troopsAmount` nunca baja. Los ratios dividen todas las tropas creadas entre las vivas, así que cada baja frena el reclutamiento | Leído |
| E4 | `ARecruit.cpp:19-39` | Busca el coste del edificio con el nombre de la tropa y siempre falla. Además usa `getBarns()` para el asedio y «Cannon» en vez de «Launcher» | Leído |
| E5 | `BehaviourTree` | `barracks`, `barns`, `workshops` y los `require*` no se enteran de que un edificio ha sido destruido: no lo reconstruye | Leído |
| E6 | `ARecruit.cpp` | Ignora si `createTroop` ha fallado, por ejemplo con la cola llena, y da la orden por cumplida | Leído |

### 3.2 Defensa y ataque

| Nº | Dónde | Qué pasa | Base |
|---|---|---|---|
| D1 | `IA.cpp:133` | Condición al revés: solo busca atacantes cuando no hay ninguno. `getUnderAttack()` siempre es falso | Medido |
| D2 | `IA.cpp:150` | Distancia con `x² - y²` en vez de `x² + y²` | Leído |
| D3 | `IA.cpp:135` | Usa el primer edificio sin comprobar que exista | Leído |
| D4 | `CRecruit.cpp:83` | Pregunta el coste de «DefenseStandardM», que no existe: nunca recluta para defender y, al arreglar D1, **dejaría a la IA bloqueada** (ver P1) | Leído |
| D5 | `CAttack.cpp` | Ataca en cuanto hay una tropa en el ayuntamiento y el nivel llega al umbral, contando las que ya están fuera: las manda de una en una | Leído |
| D6 | `CRetreat.cpp` | La condición está comentada: nunca se retira. `areTroopsDeployed()` significa «ayuntamiento vacío», no «hay tropas fuera» | Leído |
| U1 | `Unit.cpp`, `moveUnit` | **Las tropas no llegan.** Cada paso es más largo que el margen para dar por alcanzado el destino, y se pasan de largo una y otra vez. Les pasa a los dos bandos; los fotogramas irregulares lo disimulan | Medido |

### 3.3 Decisiones

| Nº | Dónde | Qué pasa | Base |
|---|---|---|---|
| P1 | `ActiveSelector.cpp`, `CRecruit.cpp` | Lo que no se puede pagar queda como prioridad y solo se evalúa eso. Si es una tropa y deja de hacer falta, la prioridad no se borra y **la IA se para** | Leído |
| P2 | Igual | Mientras ahorra para una prioridad no se defiende ni ataca | Leído |
| P3 | `IA.cpp:166` | La personalidad aleatoria se sustituye siempre por `VeryHappy` | Leído |
| P4 | `IA.cpp:451` y `:515` | `Unhappy` y `VeryUnhappy` añaden casas y servicios (y recursos en la segunda) después de copiar la lista: no entran en el árbol y se pierde su memoria | Leído |
| P5 | `CBuild.cpp`, «House» | Condiciones que se anulan entre sí: exige exactamente 200 habitantes y divide enteros | Leído |
| P7 | `CBuild.cpp`, `ActiveSelector.cpp` | **Espera sin fin al cristal.** Barn cuesta cristal; si queda como prioridad sin tener ninguna cantera, solo se evalúa eso y la cantera no se construye nunca. Con recursos normales, Neutral (en Tutorial 2) y VeryUnhappy siguen así a los 10 minutos, con más de 10 000 de metal sin gastar | Medido |
| P6 | `IA.cpp:64-75` | El reloj rápido y el lento duran lo mismo, 1 s | Leído |

### 3.4 Construcción

| Nº | Dónde | Qué pasa | Base |
|---|---|---|---|
| C1 | `ABuild.cpp:35`, `ARecruit.cpp` | Pasa `false` como tiempo de obra, es decir, 0: sus edificios son instantáneos | Medido |
| C2 | `ABuild.cpp:30` | Compara `x² - y²` con un radio sin elevar: amplía el terreno, por 1000 de metal, cuando no hace falta | Leído |
| C3 | `ABuild.cpp:30-35` | Tras pagar la ampliación no comprueba si queda metal: el edificio puede salir casi gratis | Leído |
| C4 | `Player.cpp`, `increaseBuildableRange` | Al llegar al límite, la IA sigue pagando sin ampliar. **Se ha dejado así a propósito**: con C2 sin arreglar, dejaría de construir | Leído |
| C5 | `IA.cpp:127` | Comprueba el hueco en una posición y devuelve la esquina de la celda: los edificios de lado impar quedan desplazados media celda | Leído |
| C6 | `IA.cpp:127` | No comprueba si no hay hueco (`getValidCell` puede devolver nulo) | Leído |
| C7 | `CBuild.cpp:117` | Borra la prioridad aunque la construcción haya fallado | Leído |

## 4. Diseño

### 4.1 Contar en vez de recordar

Es la causa común de E2, E3, E5 y parte de E4: el árbol guarda copias que se quedan viejas. Se quitan `requireBarrack`, `requireBarn`, `requireWorkshop` y los tres contadores, y se pregunta a los gestores:

- Edificios: `getAmount(tipo)` para los terminados, más una función nueva para los que están en obras.
- Tropas: se cuentan las vivas de cada tipo, en cola, en el ayuntamiento y en el mapa. `troopsAmount` desaparece.

Un edificio hace falta si no hay ninguno, ni terminado ni en obras, y se cumple su nivel de ciudad.

### 4.2 Elegir la tropa que falta

En lugar de exigir que cada ratio esté bajo su umbral, se recluta el grupo **más alejado de su objetivo** entre los que se pueden entrenar. Así siempre hay uno elegible y E1 no puede volver, aunque falte un edificio. Los objetivos son los umbrales actuales, incluido `siegeThreshold`, que hoy no se usa.

Dentro de cada grupo se mantiene el orden actual: primero la tropa más avanzada disponible. `Idol` cuenta como cuerpo a cuerpo, que ahora no suma en ningún grupo.

### 4.3 Prioridad

- En cada evaluación, la prioridad vuelve a comprobar **si sigue haciendo falta**; si no, se borra. Para eso, cada condición separa «hace falta» de «se puede pagar».
- Defensa y ataque se evalúan antes que la prioridad, así que ahorrar no los bloquea.
- La prioridad se borra solo si la acción ha salido bien. Las acciones devuelven su resultado de verdad.
- Si a la prioridad le falta cristal y no hay ninguna cantera, ni terminada ni en obras, la cantera pasa delante (P7).
- Si una prioridad falla por algo que no es dinero, por ejemplo falta de hueco, se borra para que se pruebe otra cosa.

### 4.4 Defensa y ataque

- `getUnderAttack()`: verdadero si hay una tropa enemiga a menos de 1000 del ayuntamiento.
- El nombre de decisión («DefenseBarrack», «LastChoiceHouse») se separa del tipo real («Barrack», «House»), que es el que se usa para costes y para crear.
- El ataque cuenta solo la fuerza que hay **en el ayuntamiento**, para salir en grupo.
- La retirada vuelve cuando la ciudad está bajo ataque y las tropas de fuera están paradas. El regreso al ayuntamiento ya funciona.

### 4.5 Construcción

- Se usa el tiempo de obra del JSON.
- Lo que está en obras cuenta para decidir: hoy cuentan felicidad, habitantes y nivel, pero no la producción. Sin esto, con obras reales, encargaría varias siderurgias seguidas.
- Si se destruye un edificio en obras, se descuenta de los valores `*InComing`.
- Distancia real al ayuntamiento, comparada con el radio.
- Si hace falta ampliar, se comprueba que haya metal para la ampliación **y** el edificio.
- Al llegar al límite no se paga; entonces se quita la excepción de `Player::increaseBuildableRange`.
- La posición devuelta es la misma que se comprobó, con `correctBuildingPosition`.

### 4.6 Personalidades

Las cinco funciones de `IA.cpp` repiten unas 60 líneas y solo cambia el orden de la ciudad. Se sustituyen por una que recibe ese orden, y P4 desaparece por construcción:

| Personalidad | Orden de la ciudad |
|---|---|
| VeryHappy | servicios, recursos, casas, ejército |
| Happy | casas, servicios, recursos, ejército |
| Neutral | recursos, casas, servicios, ejército |
| Unhappy | recursos, ejército, casas, servicios |
| VeryUnhappy | ejército, casas, recursos, servicios |

## 5. Criterios de aceptación

En `test_map`, con las cinco personalidades:

1. Con recursos ilimitados, a los 95 s hay al menos 10 tropas. Con recursos normales, a los 10 minutos las hay de los tres grupos, si la partida no ha acabado antes.
2. Con recursos normales, el ejército crece y hay al menos una tropa antes de 3 minutos.
3. Con un enemigo junto a su ayuntamiento, despliega sus tropas en menos de 2 s, también si está ahorrando.
4. En 10 minutos no pasa 60 s sin decidir nada, salvo que esté ahorrando para algo que sigue necesitando.
5. Si se destruye su Barrack, lo reconstruye.
6. No tiene más de un Workshop.
7. Ningún edificio termina antes de su tiempo de obra, ni se paga con metal que no tiene.
8. Tres partidas seguidas, sin errores de memoria con AddressSanitizer.

El valor de 2 es una propuesta. El criterio 1 pedía los tres grupos en 60 s con recursos ilimitados; se cambió en la fase 2 porque la prueba fija los ciudadanos y el ejército llega a su límite antes de que haya taller. En la fase 4 pasó de 60 a 95 s, por los 35 que tarda ahora el cuartel.

## 6. Riesgos

| Riesgo | Cómo se controla |
|---|---|
| La IA pasa de inofensiva a demasiado fuerte | Medir por fases y ajustar umbrales en la última |
| Al quitar las obras instantáneas se queda sin economía | Se hace después de arreglar el ejército y se compara con la medida anterior |
| Las personalidades sin probar esconden más errores | Se fuerza cada una en las pruebas antes de activar el azar |
| Muchas tropas bajan los fps | Medir con 20 o más; una ruta larga cuesta unos 2 ms en la compilación de prueba |

## 7. Decisiones tomadas

El usuario las tomó el 31-12-2026.

1. **Personalidad.** Al azar en cada partida, entre las que lleve el mapa en su JSON (`IA.behaviours`). Si un mapa no lleva la lista, entre las cinco.
2. **Tiempo de obra.** La IA tarda lo mismo que el jugador, y las dos razas tardan lo mismo. Se igualan a los tiempos de Kaonov, porque en Drorania todas las obras duraban 1 s.
3. **Ritmo.** Un solo reloj, de 1 s. El lento se quita.

Detalles, del mismo día:

- El cuartel, que tardaba 1 s en las dos razas, pasa a 35 s, como la siderurgia.
- Tutorial 2 lleva las dos personalidades más pacíficas, VeryHappy y Happy. Grim Hollow, las cinco. Tutorial 1 no tiene IA.
