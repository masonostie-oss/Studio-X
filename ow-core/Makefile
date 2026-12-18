# ow-core on its own:  make -C ow-core   (builds libow.a and runs the ow-core tests)
OW     := ow_arena.c ow_crc.c ow_fx.c ow_log.c ow_replay.c \
          ow_fxmath.c ow_rng.c ow_pad.c ow_kv.c ow_canvas.c ow_ui.c ow_synth.c ow_mix.c ow_song.c
CFLAGS := -std=c99 -Wall -Wextra -O2 -I.

all: test build/libow.a

build/libow.a: $(OW:%.c=build/%.o)
	$(AR) rcs $@ $^

build/%.o: %.c $(wildcard *.h)
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

build/test_ow: $(OW) $(wildcard *.h) kit/ow_powercut.h tests/test_ow.c
	@mkdir -p build
	$(CC) $(CFLAGS) -D_DEFAULT_SOURCE $(OW) tests/test_ow.c -o $@

# the menu kit: 57 frames drawn and hashed (the same pixels as Voxel-X's own menus)
build/test_ui: $(OW) $(wildcard *.h) tests/test_ui.c
	@mkdir -p build
	$(CC) $(CFLAGS) $(OW) tests/test_ui.c -o $@

# sound: effects, mixer and songs hashed (the same samples as Voxel-X 0.9.1's)
build/test_audio: $(OW) $(wildcard *.h) tests/test_audio.c tests/demo_songs.c
	@mkdir -p build
	$(CC) $(CFLAGS) $(OW) tests/test_audio.c tests/demo_songs.c -o $@

# the demo songs as .wav files in build/sounds, to listen to
songs: build/songs_wav
	@mkdir -p build/sounds
	./build/songs_wav 22050 1 build/sounds

build/songs_wav: ow_song.c ow_song.h tools/ow_songs_wav.c tests/demo_songs.c
	@mkdir -p build
	$(CC) $(CFLAGS) ow_song.c tools/ow_songs_wav.c tests/demo_songs.c -o $@

test: build/test_ow build/test_ui build/test_audio float-guard
	./build/test_ow
	./build/test_ui
	./build/test_audio

# ow-core never uses floating point, so every machine computes the same numbers
float-guard:
	@sh kit/float-guard.sh .

clean:
	rm -rf build

.PHONY: all test float-guard songs clean
