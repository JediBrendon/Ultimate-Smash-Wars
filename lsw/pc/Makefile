# Desktop builds.  `make lsw_headless` needs only gcc + libm.  `make lsw` needs SDL2 development files
# (Linux: libsdl2-dev; Windows: MSYS2 MinGW64 `pacman -S mingw-w64-x86_64-SDL2 mingw-w64-x86_64-gcc make`; macOS: brew install sdl2).
SRC = ../source/game.c ../source/ai.c ../source/data_gen.c ../source/soft.c ../source/synth.c ../source/ui.c ../source/render.c ../source/model.c ../source/app.c
CFLAGS = -std=c11 -O2 -Wall -Wno-misleading-indentation -Wno-unused-function -Wno-format-truncation
ASSETS = ../pc_assets/assets.pak

all: lsw
$(ASSETS):
	cd .. && ([ -d gfx ] || tar xf gfx_pngs.tar) && python3 tools/pack_assets.py
lsw: $(SRC) ../source/main_sdl.c $(ASSETS)
	gcc $(CFLAGS) $(SRC) ../source/main_sdl.c `sdl2-config --cflags --libs` -lm -o lsw
	cp $(ASSETS) assets.pak
lsw_headless: $(SRC) ../source/main_headless.c $(ASSETS)
	gcc $(CFLAGS) $(SRC) ../source/main_headless.c -lm -o lsw_headless
tests: $(SRC) test_sim.c test_ai.c
	gcc -std=c11 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -Wno-misleading-indentation ../source/game.c ../source/ai.c ../source/data_gen.c test_sim.c -lm -o test_sim
	gcc -std=c11 -O2 -Wno-misleading-indentation ../source/game.c ../source/ai.c ../source/data_gen.c test_ai.c -lm -o test_ai
	gcc -std=c11 -O2 -Wno-misleading-indentation -I../source ../source/synth.c test_audio.c -lm -o test_audio
	./test_sim 3000 && ./test_ai && ./test_audio
clean:
	rm -f lsw lsw.exe lsw_headless test_sim test_ai test_audio assets.pak
