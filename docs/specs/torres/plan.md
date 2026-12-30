# Torres que atacan: plan

Estado: terminado y unido a `master` el 30-12-2026. Qué se hace y por qué está en [spec.md](spec.md). Los códigos (T1, T2…) son los de su sección 3.

## Reglas

- Se trabaja en la rama `torres`.
- Cada fase termina compilando, con sus comprobaciones pasadas y en su propio commit.
- Las pruebas se hacen en una pantalla virtual, sin sonido y con AddressSanitizer, con el programa de `test/herramientas/`, que no está en git.

## Fase 0. Decisiones y punto de partida

- [x] Preguntar al usuario los tres puntos de la sección 7 de la especificación y apuntar su respuesta allí.
- [x] Crear la rama `torres`.
- [x] Añadir la prueba `torres`: una torre y un escuadrón enemigo quieto a distancia fija, que mide la vida cada segundo. Hoy la vida no debe bajar.

**Resultado (30-12-2026):** con un escuadrón quieto a 450 de la torre, su vida no baja en 8 s.

## Fase 1. Dejar segura la muerte de una tropa

Va primero porque, sin esto, la primera baja de una torre puede cerrar el juego.

- [x] En `Unit::takeDamage`, redirigir solo a los atacantes de tipo `Unit` (T2).
- [x] Buscar cualquier otra conversión de `Entity*` a `Unit*`.
- [x] Daño mínimo de 1 (T5).

**Comprobar:** criterio 10 con un golpe de tropa, y pasan las pruebas de combate y de tropas que ya existen.

**Resultado (30-12-2026):** antes del arreglo, la prueba terminaba con un error de memoria en `Unit::takeDamage`. No hay más conversiones de `Entity*` a `Unit*`.

## Fase 2. Disparar

- [x] Pasar `inRangeOfAttack` de `Unit` a `Entity`.
- [x] `Building::update()`: buscar objetivo, soltarlo y disparar (T3, T6).
- [x] `BuildingManager::updateBuildings()`, llamado desde `Human::Update` e `IA::Update` (T1).
- [x] En los dos JSON, `attackDamage` 10 y `attackSpeed` 1 (T4).

**Comprobar:** criterios 1 a 6 y 10.

**Resultado (30-12-2026):** criterios 1 a 6 y 10 comprobados con las dos razas y los dos bandos, sin errores de memoria.

- Un `StandardM` quieto cae en 7,9 s, contando la búsqueda.
- Con 100 de felicidad pierde 1 de vida por disparo.
- Un solo `StandardM` pegado a la torre le quita 80 de sus 500 de vida antes de caer.

## Fase 3. Que se note

- [x] Proyectil con `Billboard`, sin sonido.
- [x] Capturas con las dos razas, en HD Ready y Full HD.
- [x] Medir los fps con 20 torres.

**Comprobar:** criterios 7 y 8.

**Resultado (30-12-2026):** el proyectil es un cuadrado naranja que se ve con las dos razas y en las dos resoluciones.

- A Full HD, en el equipo de desarrollo, 20 torres disparando a la vez llevan el fotograma de 0,89 a 1,01 ms. El peor fotograma fue de 3,4 ms.
- Si el juego va a menos de unos 5 fps, el proyectil solo se ve en lo alto de la torre. El daño no cambia.

## Fase 4. Cierre

- [x] Repetir todas las pruebas que ya existen (criterio 9).
- [x] Actualizar `docs/CODEBASE_MAP.md`: quitar la nota de que las torres no atacan y explicar cómo se hace que un edificio ataque.
- [x] Quitar este spec de los pendientes de `CLAUDE.md`.
- [x] Que el usuario lo pruebe en una partida.
- [x] Unir la rama a `master`, con su permiso.

## Orden y dependencias

Las fases van en orden: cada una necesita la anterior.
