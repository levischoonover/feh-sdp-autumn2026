LIBRARYREPO := lib/simulator_libraries

# The simulator_libraries makefile by default attempts to compile all cpp files in the project (why?!)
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
	@if not exist bin\assets mkdir bin\assets
	@move /Y lib\game.exe bin\game.exe
	@for /R level\assets %f in (*.png) do @copy /Y "%f" "bin\assets"
	@xcopy level\maps bin\maps /E /I /Y
	@xcopy level\tilesets bin\tilesets /E /I /Y
	@if exist bin\tilesets\placeholder.tsx del /F /Q bin\tilesets\placeholder.tsx

else
	@cd $(LIBRARYREPO) && $(MAKE) STUDENT_CPP_FILES="$(BUILD_SOURCES)"
	@mkdir -p bin/assets
	@mv -f lib/game.out bin/game.out
	@find level/assets -type f -iname "*.png" -exec cp {} bin/assets \;
	@cp -rf level/maps bin
	@cp -rf level/tilesets bin
	@rm -f bin/tilesets/placeholder.tsx
endif


clean:
ifeq ($(OS),Windows_NT) 
	@cd $(LIBRARYREPO) && mingw32-make clean
	@if exist bin\game.exe del bin\game.exe
else
	@cd $(LIBRARYREPO) && make clean
	@rm -f bin/game.out
endif