# Makefile for Thriving colony
# Created by Mario Gonzalez and Julian Garcia

# Name of the executable created
TARGET = ThrivingColony
# Project root
PROJECTROOT = .
# Path for the executable
BINPATH = $(PROJECTROOT)/bin
# Path for the .o files
BUILDPATH = $(PROJECTROOT)/obj
#Directories
SOURCEPATHS = $(PROJECTROOT)/src
# Repository of OBDEngine. It is compiled and installed in ENGINEPATH, inside of the .o folder
OBDENGINE ?= $(PROJECTROOT)/../OBDEngine
ENGINEPATH = $(abspath $(BUILDPATH))/OBDEngine
ENGINETMP = $(abspath $(BUILDPATH))/OBDEngine.tmp
# RmlUi, the library of the interface. It is a git submodule, that is compiled once in RMLUIBUILD
RMLUIPATH = $(PROJECTROOT)/extern/RmlUi
RMLUIBUILD = $(BUILDPATH)/RmlUi
RMLUILIB = $(RMLUIBUILD)/libRmlUi.a
# make UIDEBUG=1 adds the debugger of the interface, that is opened with F8
UIDEBUG ?=
#C++ compiler
CXX = clang++
#C++ debugger
DBG = lldb

####
# FLAGS
####
# Include paths
# The ones of the engine go first: it has to be used with its own versions of json and aabbtree
CPPFLAGS = -I$(ENGINEPATH)/include -I$(ENGINEPATH)/include/OBDEngine -I/usr/include -I$(PROJECTROOT)/include
# Compiler params
CPPFLAGS += -g -O3 -std=c++17 -m64 -ffast-math -pthread -Wall -Wno-macro-redefined -Wno-unused-value -Wno-delete-non-virtual-dtor -Wno-nan-infinity-disabled -DGL_GLEXT_PROTOTYPES -DUSEVIDEO
# RmlUi
CPPFLAGS += -isystem $(RMLUIPATH)/Include -isystem $(RMLUIPATH)/Backends -DRMLUI_STATIC_LIB $(if $(UIDEBUG),-DUIDEBUG)
# Without -ffast-math, and without its warnings
RMLUIFLAGS = -I$(RMLUIPATH)/Include -I$(RMLUIPATH)/Backends -I/usr/include/freetype2 -O2 -std=c++17 -m64 -pthread -w -DNDEBUG -DRMLUI_STATIC_LIB -DRMLUI_FONT_ENGINE_FREETYPE -DRMLUI_VERSION='"6.3"'
# Lib paths
# At run time the libraries of the system go before ./lib, whose libstdc++ is too old for the engine,
# and with --disable-new-dtags the paths are also used for the libraries of the libraries
LDFLAGS = -Wl,--disable-new-dtags -Wl,-rpath,$(ENGINEPATH)/lib -Wl,-rpath,/usr/lib/x86_64-linux-gnu
LDFLAGS += -L$(ENGINEPATH)/lib -L/usr/lib -L/usr/lib/x86_64-linux-gnu -L/usr/lib/X11 -L/usr/local/lib -L$(PROJECTROOT)/lib -Wl,-R -Wl,$(PROJECTROOT)/lib -Wl,--no-as-needed
# Libs
LIBS = $(RMLUILIB) -lfreetype -lOBDEngine -lGL -lXxf86vm -lXext -lX11 -lXcursor -lXrandr -lXinerama -lXi -lpthread -ldl -lrt -lglfw -lfmod -lfmodstudio

######## DON'T EDIT ANYTHING BELOW THIS LINE
EXECUTABLE := $(BINPATH)/$(TARGET)

rwildcard = $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2) $(filter $(subst *,%,$2),$d))

SRC_DIRS := $(foreach DIR,$(SOURCEPATHS),$(shell find $(DIR) -type d))
OBJ_DIRS := $(foreach DIR,$(SOURCEPATHS),$(patsubst %, $(BUILDPATH)/%,$(shell find $(DIR) -type d ! -path .)))

SRC_FILES := $(foreach DIR,$(SRC_DIRS),$(wildcard $(DIR)/*.cpp))
OBJ_FILES := $(foreach FILE,$(SRC_FILES),$(patsubst %.cpp, $(BUILDPATH)/%.o, $(FILE)))

INCLUDE_DIRS := $(foreach DIR,$(SOURCEPATHS),$(patsubst %, -I%, $(DIR)))
CPPFLAGS += $(INCLUDE_DIRS)

RMLUI_FILES := $(shell find $(RMLUIPATH)/Source/Core $(RMLUIPATH)/Source/Debugger -name '*.cpp' 2>/dev/null)
RMLUI_FILES += $(RMLUIPATH)/Backends/RmlUi_Renderer_GL3.cpp $(RMLUIPATH)/Backends/RmlUi_Platform_GLFW.cpp
RMLUI_OBJ := $(patsubst $(RMLUIPATH)/%.cpp, $(RMLUIBUILD)/%.o, $(RMLUI_FILES))

#MAKE OPTIONS
.PHONY: all game run debug clean cleanfolder engine checkrmlui test FORCE

# In two steps, so that the game sees which headers of the engine have changed
all: checkrmlui engine
	@$(MAKE) --no-print-directory game

game: checkrmlui $(OBJ_FILES) $(RMLUILIB)
	$(info =================================)
	$(info Creando el ejecutable $(TARGET)...)
	$(info =================================)
	@$(CXX) $(CPPFLAGS) $(OBJ_FILES) -o $(EXECUTABLE) $(LDFLAGS) $(LIBS)
    
# Its own Makefile only compiles what has changed
# It is installed first in ENGINETMP, and only what is different is moved: with new dates in all the
# headers, the whole game would be compiled each time
engine: | checkrmlui $(BUILDPATH)
	@$(MAKE) -C $(OBDENGINE) install PREFIX=$(ENGINEPATH) DESTDIR=$(ENGINETMP)
	@cd $(ENGINETMP)$(ENGINEPATH) && find . ! -type d | while read -r f; do \
		cmp -s "$$f" "$(ENGINEPATH)/$$f" && continue; \
		mkdir -p "$(ENGINEPATH)/$${f%/*}" && mv -f "$$f" "$(ENGINEPATH)/$$f" || exit 1; \
	done

$(OBJ_FILES): | $(BUILDPATH)
# Compile everything again if the flags change
$(OBJ_FILES): Makefile

$(BUILDPATH)/%.o: %.cpp
	$(info Creando el binario para el archivo $<...)
	@mkdir -p $(@D)
	@$(CXX) $(CPPFLAGS) -MMD -MP -c $< -o $@

# git does not download the submodules when cloning, unless it is asked to
checkrmlui:
	@test -f $(RMLUIPATH)/Include/RmlUi/Core.h || { \
		echo "Falta RmlUi. Descargalo con: git submodule update --init"; exit 1; }

$(RMLUI_OBJ): | checkrmlui
$(RMLUIBUILD)/%.o: $(RMLUIPATH)/%.cpp
	$(info Creando el binario para el archivo $<...)
	@mkdir -p $(@D)
	@$(CXX) $(RMLUIFLAGS) -MMD -MP -c $< -o $@

$(RMLUILIB): $(RMLUI_OBJ)
	$(info Creando la biblioteca de RmlUi...)
	@$(RM) $@
	@ar rcs $@ $^

-include $(RMLUI_OBJ:.o=.d)

# It only changes when UIDEBUG does, to compile again what uses it
$(BUILDPATH)/uidebug: FORCE | $(BUILDPATH)
	@echo "$(UIDEBUG)" | cmp -s - $@ || echo "$(UIDEBUG)" > $@
FORCE:
$(BUILDPATH)/$(PROJECTROOT)/src/UIEngine/UI.o $(BUILDPATH)/$(PROJECTROOT)/src/UIEngine/UISystem.o $(BUILDPATH)/$(PROJECTROOT)/src/IOEngine/Keyboard.o: $(BUILDPATH)/uidebug

# The compiler writes in the .d files the headers that each .cpp uses
-include $(OBJ_FILES:.o=.d)

$(BUILDPATH):
	$(info =================================)
	$(info Creando la estructura de carpetas...)
	$(info =================================)
	@mkdir -p $(OBJ_DIRS)
	@mkdir -p $(BINPATH)

clean:
	$(info =================================)
	$(info Limpiando todo el proyecto...)
	$(info =================================)
	@$(RM) $(EXECUTABLE)
	@$(RM) -r $(OBJ_DIRS)
	@$(RM) -r $(BUILDPATH)

cleanfolder:
	$(info =================================)
	$(info Limpiando la carpeta $(FOLDER)...)
	$(info =================================)
	@$(RM) $(EXECUTABLE)
	@$(RM) -r $(BUILDPATH)/$(FOLDER)

run: all
	$(info =================================)
	$(info Ejecutando...)
	$(info =================================)
	@$(EXECUTABLE)

debug: all
	$(info =================================)
	$(info Ejecutando...)
	$(info =================================)
	@$(DBG) $(EXECUTABLE)

# Matches of the AI alone, with the time simulated: see tests/ia.cpp. The whole game is compiled
# again for them, with the sanitizers. They need a screen, but they do not show any window
#   make test
#   make test BEHAVIOURS="Happy Neutral" RESOURCES=rich SECONDS_rich=600
TESTPATH = $(BUILDPATH)/tests
TESTFLAGS = $(CPPFLAGS) -g1 -O1 -w -fsanitize=address,undefined -fno-sanitize=vptr,function -fno-omit-frame-pointer
TEST_OBJ := $(patsubst $(SOURCEPATHS)/%.cpp, $(TESTPATH)/%.o, $(filter-out %/main.cpp, $(SRC_FILES)))
BEHAVIOURS ?= VeryHappy Happy Neutral Unhappy VeryUnhappy
RESOURCES ?= normal rich
# Of the match, for each kind of resources
SECONDS_normal ?= 600
SECONDS_rich ?= 95
TESTENV = XDG_CONFIG_HOME=$(abspath $(TESTPATH))/config \
	ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1

$(TESTPATH)/%.o: $(SOURCEPATHS)/%.cpp Makefile
	@mkdir -p $(@D)
	@$(CXX) $(TESTFLAGS) -MMD -MP -c $< -o $@

$(TESTPATH)/ia.test.o: tests/ia.cpp Makefile
	@mkdir -p $(@D)
	@$(CXX) $(TESTFLAGS) -fno-access-control -MMD -MP -c $< -o $@

$(TESTPATH)/ia: $(TEST_OBJ) $(TESTPATH)/ia.test.o $(RMLUILIB)
	@$(CXX) $(TESTFLAGS) $^ -o $@ $(LDFLAGS) $(LIBS)

test: checkrmlui $(TESTPATH)/ia
	@mkdir -p $(TESTPATH)/config/thriving-colony
	@echo en > $(TESTPATH)/config/thriving-colony/language
	@echo "1280x720 window" > $(TESTPATH)/config/thriving-colony/resolution
	@for c in checks series tutorial; do \
		( $(TESTENV) timeout 600 $(TESTPATH)/ia $$c > $(TESTPATH)/$$c.log 2>&1; echo "salida $$?" >> $(TESTPATH)/$$c.log ) & \
	done; \
	for b in $(BEHAVIOURS); do for r in $(RESOURCES); do \
		( $(TESTENV) timeout 600 $(TESTPATH)/ia $$b $$r $$([ $$r = rich ] && echo $(SECONDS_rich) || echo $(SECONDS_normal)) > $(TESTPATH)/$$b-$$r.log 2>&1; echo "salida $$?" >> $(TESTPATH)/$$b-$$r.log ) & \
	done; done; wait; bad=0; \
	for c in checks series tutorial; do log=$(TESTPATH)/$$c.log; \
		echo "== $$c ($$log)"; grep "^partida\|^  \(bien\|MAL\)" $$log; \
		grep -q "^salida 0" $$log && ! grep -q "runtime error\|AddressSanitizer" $$log || { echo "FALLO"; tail -3 $$log; bad=1; }; \
	done; \
	for b in $(BEHAVIOURS); do for r in $(RESOURCES); do log=$(TESTPATH)/$$b-$$r.log; \
		echo "== $$b, $$r ($$log)"; grep "^t=60 " $$log; grep "^t=" $$log | tail -1 | grep -v "^t=60 "; grep "^  \(bien\|MAL\)" $$log; \
		grep -q "^salida 0" $$log && ! grep -q "runtime error\|AddressSanitizer" $$log || { echo "FALLO"; grep -m 5 "error\|salida" $$log; bad=1; }; \
	done; done; exit $$bad

-include $(TEST_OBJ:.o=.d) $(TESTPATH)/ia.test.d
