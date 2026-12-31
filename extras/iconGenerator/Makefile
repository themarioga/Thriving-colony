# Images of the interface, from the models of the game. They are in the repository, so this is only
# needed when a model, a unit or a building changes:
#   make -C extras/iconGenerator run

PROJECTROOT = ../..
# json.hpp comes with the engine: the game has to be compiled before
ENGINEINCLUDE = $(PROJECTROOT)/obj/OBDEngine/include/OBDEngine
CXX = clang++
CPPFLAGS = -O2 -std=c++17 -Wall -isystem $(ENGINEINCLUDE) -isystem $(PROJECTROOT)/include
EXECUTABLE = $(PROJECTROOT)/obj/iconGenerator

.PHONY: all run clean

all: $(EXECUTABLE)

$(EXECUTABLE): $(wildcard src/*.cpp src/*.h)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(wildcard src/*.cpp) -o $@

run: all
	cd $(PROJECTROOT) && obj/iconGenerator

clean:
	$(RM) $(EXECUTABLE)
