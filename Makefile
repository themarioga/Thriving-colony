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
#C++ compiler
CXX = clang++
#C++ debugger
DBG = lldb

####
# FLAGS
####
# Include paths
# The ones of the engine go first: it has to be used with its own versions of json and aabbtree
CPPFLAGS = -I$(ENGINEPATH)/include -I$(ENGINEPATH)/include/OBDEngine -I/usr/include -I/usr/include/eigen3 -I$(PROJECTROOT)/include -I$(PROJECTROOT)/include/nanovg
# Compiler params
CPPFLAGS += -g -O3 -std=c++11 -m64 -ffast-math -pthread -Wall -Wno-macro-redefined -Wno-unused-value -Wno-delete-non-virtual-dtor -Wno-nan-infinity-disabled -DGL_GLEXT_PROTOTYPES -DUSEVIDEO
# Lib paths
# At run time the libraries of the system go before ./lib, whose libstdc++ is too old for the engine,
# and with --disable-new-dtags the paths are also used for the libraries of the libraries
LDFLAGS = -Wl,--disable-new-dtags -Wl,-rpath,$(ENGINEPATH)/lib -Wl,-rpath,/usr/lib/x86_64-linux-gnu
LDFLAGS += -L$(ENGINEPATH)/lib -L/usr/lib -L/usr/lib/x86_64-linux-gnu -L/usr/lib/X11 -L/usr/local/lib -L$(PROJECTROOT)/lib -Wl,-R -Wl,$(PROJECTROOT)/lib -Wl,--no-as-needed
# Libs
LIBS = -lOBDEngine -lGL -lXxf86vm -lXext -lX11 -lXcursor -lXrandr -lXinerama -lXi -lpthread -ldl -lrt -lglfw -lnanogui -lfmod -lfmodstudio

######## DON'T EDIT ANYTHING BELOW THIS LINE
EXECUTABLE := $(BINPATH)/$(TARGET)

rwildcard = $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2) $(filter $(subst *,%,$2),$d))

SRC_DIRS := $(foreach DIR,$(SOURCEPATHS),$(shell find $(DIR) -type d))
OBJ_DIRS := $(foreach DIR,$(SOURCEPATHS),$(patsubst %, $(BUILDPATH)/%,$(shell find $(DIR) -type d ! -path .)))

SRC_FILES := $(foreach DIR,$(SRC_DIRS),$(wildcard $(DIR)/*.cpp))
OBJ_FILES := $(foreach FILE,$(SRC_FILES),$(patsubst %.cpp, $(BUILDPATH)/%.o, $(FILE)))

INCLUDE_DIRS := $(foreach DIR,$(SOURCEPATHS),$(patsubst %, -I%, $(DIR)))
CPPFLAGS += $(INCLUDE_DIRS)

#MAKE OPTIONS
.PHONY: all game run debug clean cleanfolder engine

# In two steps, so that the game sees which headers of the engine have changed
all: engine
	@$(MAKE) --no-print-directory game

game: $(OBJ_FILES)
	$(info =================================)
	$(info Creando el ejecutable $(TARGET)...)
	$(info =================================)
	@$(CXX) $(CPPFLAGS) $(OBJ_FILES) -o $(EXECUTABLE) $(LDFLAGS) $(LIBS)
    
# Its own Makefile only compiles what has changed
# It is installed first in ENGINETMP, and only what is different is moved: with new dates in all the
# headers, the whole game would be compiled each time
engine: | $(BUILDPATH)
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
