LIBRARYREPO := lib/simulator_libraries

# The simulator_libraries makefile by default attempts to compile all cpp files in the project (why?!)
# We have to override this behavior

# The recursive wildcard function defined in simulator makefile
recursiveWildcard=$(foreach d,$(wildcard $(1:=/*)),$(call recursiveWildcard,$d,$2) $(filter $(subst *,%,$2),$d))

# Get all cpp file in src and add ../../ to each
GAME_SOURCES := $(addprefix ../../,$(call recursiveWildcard,src,*.cpp))

# Include pugixml cpp file in sources
BUILD_SOURCES := $(GAME_SOURCES) ../pugixml/src/pugixml.cpp

# Tell it where to find header files for libraries
BUILD_INCLUDES := -I. -I../pugixml/src

# Use c++23 rather than c++14
CXX_FLAGS := -std=c++23


ifeq ($(OS),Windows_NT) 
    SHELL := CMD
endif

.PHONY: all clean # Always run these targets when requested, even if files named "all" or "clean" exist

all:
ifeq ($(OS),Windows_NT) 
	@cd $(LIBRARYREPO) && mingw32-make STUDENT_CPP_FILES="$(BUILD_SOURCES)" INC_DIRS="$(BUILD_INCLUDES)" CXXFLAGS="$(CXX_FLAGS)"
	@if exist bin rmdir /S /Q bin
	@mkdir bin\assets
	@move /Y lib\game.exe bin\game.exe
	@xcopy level\assets bin\assets /E /I /Y
	@xcopy level\maps bin\maps /E /I /Y
	@xcopy level\sounds bin\sounds /E /I /Y
	@xcopy level\tilesets bin\tilesets /E /I /Y
else
	@cd $(LIBRARYREPO) && $(MAKE) STUDENT_CPP_FILES="$(BUILD_SOURCES)" INC_DIRS="$(BUILD_INCLUDES)" CXXFLAGS="$(CXX_FLAGS)"
	@rm -rf bin
	@mkdir -p bin/assets
	@mv -f lib/game.out bin/game.out
	@cp -rf level/assets bin
	@cp -rf level/sounds bin
	@cp -rf level/maps bin
	@cp -rf level/tilesets bin
endif


clean:
ifeq ($(OS),Windows_NT) 
	@cd $(LIBRARYREPO) && mingw32-make clean
	@if exist bin\game.exe del bin\game.exe
else
	@cd $(LIBRARYREPO) && make clean
	@rm -f bin/game.out
endif
