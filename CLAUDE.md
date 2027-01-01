# Thriving Colony

## Resumen del código

RTS en C++17 para Linux: el jugador construye una ciudad, recluta escuadrones y lucha contra una IA basada en un árbol de comportamiento. El renderizado lo hace OBDEngine, un motor propio que vive en el repositorio hermano `../OBDEngine`.

**Tecnologías**: C++17, OBDEngine (OpenGL 3.3), GLFW, RmlUi, FMOD Studio, nlohmann/json, Make y clang.
**Estructura**: `src/` tiene la partida, los estados y los menús en la raíz, y un motor por subcarpeta (`AIEngine`, `GraphicEngine`, `UIEngine`, `IOEngine`, `PathPlanner`, `SoundEngine`, `WorldEngine`, `MathEngine`). Los datos del juego están en `media/`, en JSON, y las pantallas en `media/ui/`, en RML y RCSS.
**Compilar y ejecutar**: `make -j` y `make run`, siempre desde la raíz. `make -j test` simula partidas de la IA.

## Specs pendientes

- **Tutorial**: [docs/specs/tutorial/](docs/specs/tutorial/). En curso: los 17 pasos están terminados. Falta que lo juegue el usuario, ajustar lo que diga y cerrar la fase 5.

Los terminados están en [docs/specs/implemented/](docs/specs/implemented/).

## Más información

La arquitectura, las trampas conocidas y qué archivos tocar para cada cambio están en [docs/CODEBASE_MAP.md](docs/CODEBASE_MAP.md).
