# Thriving-colony
[ABPCE17] Proyecto de videojuego del grupo Bit Beam del ABP 2017/18

## Compilar

El motor gráfico, [OBDEngine](https://github.com/themarioga/OBDEngine), está en su propio repositorio. Clónalo en la carpeta de al lado:

```sh
git clone https://github.com/themarioga/OBDEngine.git
git clone --recurse-submodules https://github.com/themarioga/Thriving-colony.git
```

[RmlUi](https://github.com/mikke89/RmlUi), la biblioteca de la interfaz, es un submódulo de git. Si ya tenías el repositorio, descárgalo con:

```sh
git submodule update --init
```

En Debian, además de un compilador, `make`, OpenGL, GLFW, glm, nlohmann/json y FFmpeg (con sus paquetes de desarrollo), hacen falta:

```sh
sudo apt install clang libeigen3-dev libfreetype-dev libxxf86vm-dev libxcursor-dev libxinerama-dev libxi-dev
```

Desde la carpeta de este repositorio:

```sh
make -j                         # compila el motor y el juego
make run                        # compila y ejecuta
make CXX=g++                    # sin clang
make OBDENGINE=/ruta/OBDEngine  # si el motor está en otra carpeta
make UIDEBUG=1                  # con el depurador de la interfaz, que se abre con F8
make clean                      # borra lo compilado
```

El motor se compila con cada `make` y se instala en `obj/OBDEngine`. Si cambia una cabecera, del motor o del juego, solo se vuelve a compilar lo que la usa. Los shaders de `media/shaders` son copias de los del motor: si cambian allí, hay que volver a copiarlos.
