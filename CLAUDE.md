# Thriving Colony

## Resumen del código

RTS en C++17 para Linux: el jugador construye una ciudad, recluta escuadrones y lucha contra una IA basada en un árbol de comportamiento. El renderizado lo hace OBDEngine, un motor propio que vive en el repositorio hermano `../OBDEngine`.

**Tecnologías**: C++17, OBDEngine (OpenGL 3.3), GLFW, RmlUi, FMOD Studio, nlohmann/json, Make y clang.
**Estructura**: `src/` tiene la partida, los estados y los menús en la raíz, y un motor por subcarpeta (`AIEngine`, `GraphicEngine`, `UIEngine`, `IOEngine`, `PathPlanner`, `SoundEngine`, `WorldEngine`, `MathEngine`). Los datos del juego están en `media/`, en JSON, y las pantallas en `media/ui/`, en RML y RCSS.
**Compilar y ejecutar**: `make -j` y `make run`, siempre desde la raíz. `make -j test` simula partidas de la IA.

## Specs pendientes

- **IA enemiga** ([docs/specs/ia/spec.md](docs/specs/ia/spec.md)): en marcha en la rama `ia`, con las decisiones ya tomadas (sección 7). Sigue las fases de [su plan](docs/specs/ia/plan.md); en las fases 4 y 5 queda un detalle por preguntar al usuario.

## Más información

La arquitectura, las trampas conocidas y qué archivos tocar para cada cambio están en [docs/CODEBASE_MAP.md](docs/CODEBASE_MAP.md).
