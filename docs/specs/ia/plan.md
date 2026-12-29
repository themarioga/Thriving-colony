# Arreglar la IA enemiga: plan

Qué se hace y por qué está en [spec.md](spec.md). Este documento dice en qué orden. Los códigos (E1, D1…) son los errores de su sección 3.

## Reglas

- Se trabaja en la rama `ia`.
- Cada fase termina compilando, con sus comprobaciones pasadas y en su propio commit.
- Después de cada fase se repite la medida de la fase 0 y se apunta el resultado al final de este documento.
- Los umbrales de `BehaviourTree::init` no se tocan hasta la fase 6.

## Fase 0. Poder medir

- [ ] **Lo primero, y bloquea todo lo demás:** preguntar al usuario los tres puntos de la sección 7 de la especificación, esperar su respuesta y apuntarla allí.
- [ ] Crear la rama `ia`.
- [ ] Programa de prueba en `tests/`, enlazado con el juego sin `main.cpp`: arranca un mapa, avanza fotogramas y escribe cada pocos segundos los recursos, edificios, tropas, prioridad y decisión de la IA.
- [ ] Poder fijar la personalidad y los recursos iniciales desde la prueba.
- [ ] Objetivo `make test`, con AddressSanitizer, en una pantalla virtual y sin sonido.
- [ ] Guardar la medida inicial con recursos normales e ilimitados.

**Terminada cuando:** la medida repite el bloqueo en dos tropas.

## Fase 1. Que no se quede parada

Va primero porque arreglar la defensa sin esto bloquearía a la IA (D4).

- [ ] Separar «hace falta» de «se puede pagar» en `CBuild` y `CRecruit` (P1).
- [ ] Borrar la prioridad cuando ya no hace falta, y solo darla por cumplida si la acción sale bien (P1, C7, E6).
- [ ] Separar el nombre de la decisión del tipo real (D4).
- [ ] Evaluar defensa y ataque antes que la prioridad (P2).

**Comprobar:** una prioridad de tropa que deja de hacer falta se borra en la siguiente evaluación.

## Fase 2. Ejército

- [ ] Contar tropas vivas por tipo y quitar `troopsAmount` (E3). También lo usa el panel de depuración del HUD.
- [ ] Sustituir los `require*` y los contadores por consultas a `BuildingManager` (E2, E5).
- [ ] Elegir el grupo más alejado de su objetivo (E1).
- [ ] Rehacer `ARecruit` con el edificio que corresponde a cada tropa, que ya viene en `buildingType` (E4).

**Comprobar:** criterios 1, 5 y 6.

## Fase 3. Defensa y ataque

- [ ] Arreglar `getUnderAttack()` (D1, D2, D3).
- [ ] Atacar en grupo (D5).
- [ ] Recuperar la retirada y cambiar el nombre de `areTroopsDeployed` (D6).

**Comprobar:** criterio 3, con y sin prioridad pendiente.

## Fase 4. Construcción

- [ ] Distancia real y metal suficiente para ampliar y construir (C2, C3).
- [ ] Quitar la excepción de la IA en `Player::increaseBuildableRange` (C4). Solo después de lo anterior.
- [ ] Posición comprobada igual a la devuelta, y caso sin hueco (C5, C6).
- [ ] Contar lo que está en obras, también la producción, y descontarlo si se destruye.
- [ ] Tiempo de obra según la decisión 2 (C1).
- [ ] Rehacer la condición de las casas (P5).

**Comprobar:** criterios 2 y 7, y que no encarga dos veces lo mismo mientras está en obras.

## Fase 5. Personalidades

- [ ] Una sola función que monta el árbol a partir del orden de la ciudad (P4).
- [ ] Probar las cinco por separado.
- [ ] Activar la elección según la decisión 1 (P3).
- [ ] Dejar un reloj o dos, según la decisión 3 (P6).

**Comprobar:** criterios 1 a 7 con cada personalidad.

## Fase 6. Ajuste y cierre

- [ ] Jugar partidas completas con las dos razas y ajustar los umbrales.
- [ ] Medir los fps con 20 tropas o más por bando.
- [ ] Criterios 4 y 8.
- [ ] Actualizar `docs/CODEBASE_MAP.md`.

## Medidas

| Fase | Recursos | Tropas a los 60 s | Edificios nuevos a los 60 s |
|---|---|---|---|
| Antes | Normales | 0 | 5 |
| Antes | Ilimitados | 2 | 53 |
