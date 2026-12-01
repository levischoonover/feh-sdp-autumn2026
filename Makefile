LIBRARYREPO := lib/simulator_libraries

# The simulator_libraries makefile by default attempts to compile all cpp files in the project (bad practice!)
# We have to override this behavior

# The recursive wildcard function defined in simulator makefile
recursiveWildcard=$(foreach d,$(wildcard $(1:=/*)),$(call recursiveWildcard,$d,$2) $(filter $(subst *,%,$2),$d))

# Get all cpp file in src and add ../../ to each
GAME_SOURCES := $(addprefix ../../,$(call recursiveWildcard,src,*.cpp))

# Include pugixml cpp file
BUILD_SOURCES := $(GAME_SOURCES) ../pugixml/src/pugixml.cpp



ifeq ($(OS),Windows_NT) 
    SHELL := CMD
endif

.PHONY: all clean # Always run these targets when requested, even if files named "all" or "clean" exist

all:
ifeq ($(OS),Windows_NT) 
	@cd $(LIBRARYREPO) && mingw32-make STUDENT_CPP_FILES="$(BUILD_SOURCES)"
	@if not exist bin mkdir bin
	@move /Y lib\game.exe bin\game.exe
else
	@cd $(LIBRARYREPO) && $(MAKE) STUDENT_CPP_FILES="$(BUILD_SOURCES)"
	@mkdir -p bin
	@mv -f lib/game.out bin/game.out
endif


clean:
ifeq ($(OS),Windows_NT) 
	@cd $(LIBRARYREPO) && mingw32-make clean
	@if exist bin\game.exe del bin\game.exe
else
	@cd $(LIBRARYREPO) && make clean
	@rm -f bin/game.out
endif