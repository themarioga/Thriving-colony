# Dry trees for the edges of the maps (scenery in their map.json). They are in the repository, so this is
# only needed to change how they look:
#   make -C extras/treeGenerator run

PROJECTROOT = ../..
CXX = clang++
CPPFLAGS = -O2 -std=c++17 -Wall
EXECUTABLE = $(PROJECTROOT)/obj/treeGenerator

.PHONY: all run clean

all: $(EXECUTABLE)

$(EXECUTABLE): src/main.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $< -o $@

run: all
	cd $(PROJECTROOT) && obj/treeGenerator media/models/Scenery/dry_tree

clean:
	$(RM) $(EXECUTABLE)
