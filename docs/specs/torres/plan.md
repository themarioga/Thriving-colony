# Torres que atacan: plan

Estado: fases 0 y 1 hechas. Sigue la 2. Qué se hace y por qué está en [spec.md](spec.md). Los códigos (T1, T2…) son los de su sección 3.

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

- [ ] Pasar `inRangeOfAttack` de `Unit` a `Entity`.
- [ ] `Building::update()`: buscar objetivo, soltarlo y disparar (T3, T6).
- [ ] `BuildingManager::updateBuildings()`, llamado desde `Human::Update` e `IA::Update` (T1).
- [ ] En los dos JSON, `attackDamage` 10 y `attackSpeed` 1 (T4).

**Comprobar:** criterios 1 a 6 y 10.

## Fase 3. Que se note

- [ ] Proyectil con `Billboard`, sin sonido.
- [ ] Capturas con las dos razas, en HD Ready y Full HD.
- [ ] Medir los fps con 20 torres.

**Comprobar:** criterios 7 y 8.

## Fase 4. Cierre

- [ ] Repetir todas las pruebas que ya existen (criterio 9).
- [ ] Actualizar `docs/CODEBASE_MAP.md`: quitar la nota de que las torres no atacan y explicar cómo se hace que un edificio ataque.
- [ ] Quitar este spec de los pendientes de `CLAUDE.md`.
- [ ] Que el usuario lo pruebe en una partida.
- [ ] Unir la rama a `master`, con su permiso.

## Orden y dependencias

Las fases van en orden: cada una necesita la anterior.
