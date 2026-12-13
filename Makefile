# DSA Playground - plain C11, no dependencies beyond libc and libm.
#
#   make            build ./dsa (optimized)
#   make run        build and start the playground
#   make debug      build ./dsa-debug with AddressSanitizer + UBSan
#   make bench      run every benchmark lesson, append to bench_results.csv
#   make clean

CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -pedantic
CPPFLAGS += -Isrc -D_DEFAULT_SOURCE
LDLIBS  += -lm

BUILD   ?= build
BIN     ?= dsa

SRC := $(wildcard src/*.c src/*/*.c)
OBJ := $(SRC:src/%.c=$(BUILD)/%.o)

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(OBJ:.o=.d)

run: $(BIN)
	./$(BIN)

debug:
	$(MAKE) BUILD=build-debug BIN=dsa-debug \
	    CFLAGS="-std=c11 -O1 -g -Wall -Wextra -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer"

bench: $(BIN)
	./$(BIN) --bench-all

clean:
	rm -rf build build-debug $(BIN) dsa-debug

.PHONY: all run debug bench clean
