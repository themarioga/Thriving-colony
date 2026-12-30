# Thriving Colony

## Resumen del código

RTS en C++17 para Linux: el jugador construye una ciudad, recluta escuadrones y lucha contra una IA basada en un árbol de comportamiento. El renderizado lo hace OBDEngine, un motor propio que vive en el repositorio hermano `../OBDEngine`.

**Tecnologías**: C++17, OBDEngine (OpenGL 3.3), GLFW, RmlUi, FMOD Studio, nlohmann/json, Make y clang.
**Estructura**: `src/` tiene la partida, los estados y los menús en la raíz, y un motor por subcarpeta (`AIEngine`, `GraphicEngine`, `UIEngine`, `IOEngine`, `PathPlanner`, `SoundEngine`, `WorldEngine`, `MathEngine`). Los datos del juego están en `media/`, en JSON, y las pantallas en `media/ui/`, en RML y RCSS.
**Compilar y ejecutar**: `make -j` y `make run`, siempre desde la raíz.

## Specs pendientes

- **IA enemiga** ([docs/specs/ia/spec.md](docs/specs/ia/spec.md)): abierto. Antes de implementar cualquier parte, pregunta al usuario las tres decisiones de su sección 7 (personalidad, tiempo de obra y ritmo) y espera su respuesta. No des por buenas las propuestas.
- **Interfaz con RmlUi** ([docs/specs/rmlui/spec.md](docs/specs/rmlui/spec.md)): cerrado y casi terminado. Falta la fase 7 de su plan: que el usuario lo pruebe en su escritorio y unir la rama `rmlui` a `master`, con su permiso.

## Más información

La arquitectura, las trampas conocidas y qué archivos tocar para cada cambio están en [docs/CODEBASE_MAP.md](docs/CODEBASE_MAP.md).
