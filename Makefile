LIBRARYREPO := simulator_libraries

ifeq ($(OS),Windows_NT) 
    SHELL := CMD
endif

.PHONY: all clean # Always run these targets when requested, even if files named "all" or "clean" exist

all:
ifeq ($(OS),Windows_NT) 
	@cd $(LIBRARYREPO) && mingw32-make
	@if not exist bin mkdir bin
	@move /Y game.exe bin\game.exe
else
	@cd $(LIBRARYREPO) && make
	@mkdir -p bin
	@mv -f game.out bin/game.out
endif


clean:
ifeq ($(OS),Windows_NT) 
	@cd $(LIBRARYREPO) && mingw32-make clean
	@if exist bin\game.exe del bin\game.exe
else
	@cd $(LIBRARYREPO) && make clean
	@rm -f bin/game.out
endif