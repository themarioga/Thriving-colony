# Torres que atacan: especificación

Estado: **cerrado, listo para implementar**, 30-12-2026. Las decisiones tomadas están en la [sección 7](#7-decisiones-tomadas). El orden de trabajo está en [plan.md](plan.md).

## 1. Por qué

La ayuda del botón promete «una torre que protege tu ciudad atacando a los intrusos», pero la torre no hace nada. Cuesta 300 de metal y solo sirve de obstáculo.

Los datos de ataque ya existen y `Building` los recibe, pero ningún código los usa: los edificios no se actualizan en cada fotograma y `Building::setTarget` solo guarda el objetivo.

## 2. Objetivos

1. Una torre terminada dispara a las tropas enemigas que entran en su alcance.
2. Se nota que dispara.
3. Merece la pena construirla, sin que baste ella sola para defender la ciudad.
4. Funciona igual para el jugador y para la IA, si algún día la IA las construye.

### Fuera de alcance

- Que la IA construya torres. Ya está fuera de la [especificación de la IA](../ia/spec.md).
- Mejorar torres, guarnecerlas o elegir su objetivo a mano.
- Que ataquen otros edificios.
- Que las torres disparen a edificios enemigos.
- Que las tropas respondan cuando les disparan desde más lejos de lo que ven. Ya pasa hoy con las tropas de largo alcance (ver riesgos).
- `damageModifier`, que se calcula y no se aplica a nadie.

## 3. Cómo está hoy

T1, T2 y T5 se han reproducido en una prueba; el resto sale de leer el código.

| Nº | Dónde | Qué pasa |
|---|---|---|
| T1 | `Human::Update`, `IA::Update` | Solo actualizan las tropas. Nada actualiza los edificios |
| T2 | `Unit::takeDamage` | Al morir, trata a **todos** sus atacantes como tropas (`(Unit*)attackers[i]`). Si el atacante es una torre, escribe en memoria que no es suya: puede cerrar el juego |
| T3 | `Sensor` | Busca en un cuadrado de lado `viewRadius × √2`. Con 500, la torre solo vería a unos 350 en cada eje, menos que su alcance |
| T4 | `*Buildings.json` | `attackSpeed` son los **segundos entre disparos**, no los disparos por segundo. Con 5 de daño cada 5 s, matar un escuadrón de 80 de vida lleva 75 s |
| T5 | `Player::Update`, `Unit::takeDamage` | La felicidad resta hasta 10 de daño a cada golpe, sin mínimo. Con 50 de felicidad, un golpe de 5 no hace nada; con 100, tampoco uno de 10. Ya afecta a todas las tropas |
| T6 | `IO::Update` | Borrar temporizadores mientras se recorren es peligroso, y matar una tropa borra los suyos. No se puede disparar desde el callback de un `Timer` |

## 4. Diseño

### 4.1 Actualizar los edificios

- `BuildingManager::updateBuildings()` recorre los edificios y llama a `Building::update()`. Lo llaman `Human::Update` e `IA::Update`, antes de las tropas.
- `Building::update()` no hace nada si el edificio no está terminado o no puede atacar. Puede atacar si `attackDamage` y `attackRange` son mayores que 0; no se mira el nombre «Tower», así que basta con el JSON.
- Al pausar se para solo: `GameState::Update` ya no actualiza el mapa en pausa.

### 4.2 Elegir objetivo

- Busca cada 0,5 s, como las tropas, y solo si no tiene objetivo.
- Usa `WorldGeometry::getCollidingEntities`, que ya devuelve la tropa enemiga más cercana. La zona de búsqueda se calcula con el **alcance**, no con `viewRadius`, para evitar T3.
- Si lo devuelto es un edificio, se ignora.
- Mantiene el objetivo hasta que muere, sale del alcance o entra en su ayuntamiento. En los dos últimos casos busca otro enseguida.
- El alcance se mide como en las tropas: distancia entre centros menos los dos radios. `Unit::inRangeOfAttack` pasa a `Entity` para no repetir la cuenta.

### 4.3 Disparar

- El daño se aplica al instante, dentro de `update()`, y no en el callback de un `Timer` (T6). El temporizador solo marca que ya se puede volver a disparar.
- Después de disparar no se usa el objetivo: puede haber muerto.
- La resistencia por felicidad se aplica igual que a los golpes de las tropas, pero ningún golpe baja de 1 de daño (T5). El mínimo va en `Unit::takeDamage`, así que vale también entre tropas.

### 4.4 Arreglar la muerte de una tropa

En `Unit::takeDamage`, solo los atacantes de tipo `Unit` reciben un nuevo destino (T2). La torre pierde el objetivo por el camino normal: el destructor de `Entity` avisa a todos los atacantes.

### 4.5 Que se vea

Un proyectil pequeño va de lo alto de la torre al objetivo en unos 0,2 s:

- Es un `Billboard`, como las barras de vida, así que no necesita shaders ni cambios en OBDEngine.
- Cada torre crea uno al terminarse y lo reutiliza.
- Es solo un adorno: el daño ya se ha aplicado. Si el objetivo muere, termina el recorrido hasta su última posición.

`ParticleSystem` no sirve: está declarado, pero no lo usa nadie.

### 4.6 Fuerza

Cálculo sobre el papel de una torre (500 de vida, 300 de metal) contra escuadrones `StandardM` (80 de vida, 10 de daño por segundo, 120 de metal), ya pegados a ella y sin felicidad:

| Daño y cadencia | Tarda en matar uno | Aguanta contra | Cae contra |
|---|---|---|---|
| 5 cada 5 s (hoy) | 75 s | ninguno | 1 (120 de metal) |
| 5 cada 1 s, como una tropa | 15 s | 2, por poco | 3 (360) |
| **10 cada 1 s (elegida)** | 7 s | 3, por poco | 4 (480) |

El alcance no cambia: 500. `AdvancedR` (700) y `Launcher` (900) siguen pudiendo destruirla desde fuera, que es el papel del asedio.

## 5. Criterios de aceptación

1. Una torre terminada mata a un escuadrón enemigo quieto dentro de su alcance, en el tiempo de la tabla con un margen del 20 %.
2. No dispara en obras, en pausa, fuera de su alcance, a tropas propias ni a edificios.
3. Con dos enemigos, dispara al más cercano y, cuando muere, al otro.
4. Si el objetivo se aleja o entra en su ayuntamiento, deja de dispararle.
5. Destruir la torre mientras dispara, y matar a una tropa atacada a la vez por una torre y por otras tropas, no da errores de memoria (AddressSanitizer).
6. Funciona con las dos razas y para los dos bandos.
7. Se ve cada disparo en HD Ready y Full HD.
8. Con 20 torres disparando se mantienen los 60 fps a Full HD en el equipo de desarrollo.
9. Las pruebas que ya existen siguen pasando.
10. Con 100 de felicidad, una tropa pierde 1 de vida por cada disparo.

## 6. Riesgos

| Riesgo | Cómo se controla |
|---|---|
| Torres demasiado fuertes: la IA de hoy no pasa de dos tropas | Valores en el JSON, fáciles de ajustar. Se revisan cuando se arregle la IA |
| Una tropa parada a media distancia recibe disparos sin responder: ve a unos 320 en cada eje y la torre llega a unos 610 entre centros | Fuera de alcance. Si molesta al probarlo, se hace aparte, porque cambia el combate entero |
| Otro código que trate a un atacante como tropa | Hoy solo está el de T2; se vuelve a buscar al implementar |
| Una torre junto al ayuntamiento enemigo | Sin cambios: solo se construye dentro del radio de la ciudad |

## 7. Decisiones tomadas

Respondidas por el usuario el 30-12-2026:

1. **Fuerza.** 10 de daño cada segundo: `attackDamage` 10 y `attackSpeed` 1 en los dos JSON. La vida, el alcance y el coste no cambian.
2. **Aspecto y sonido.** Proyectil visible y sin sonido.
3. **Daño mínimo.** Todo golpe a una tropa hace al menos 1 de daño, también entre tropas.
