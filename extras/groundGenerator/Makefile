# Detail of the ground of the maps (detail_texture in their map.json). It is in the repository, so this is
# only needed to change how the rock looks:
#   make -C extras/groundGenerator run

PROJECTROOT = ../..
CXX = clang++
CPPFLAGS = -O2 -std=c++17 -Wall -pthread
EXECUTABLE = $(PROJECTROOT)/obj/groundGenerator

.PHONY: all run clean

all: $(EXECUTABLE)

$(EXECUTABLE): src/main.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $< -o $@

run: all
	cd $(PROJECTROOT) && obj/groundGenerator media/maps/tutorial/tutorial_detail.tga

clean:
	$(RM) $(EXECUTABLE)
