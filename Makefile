# Kernel k-means: build
#   make            release (-O3)        -> bin/main_serial
#   make debug      ASan + UBSan (-O1)   -> bin/main_serial_dbg
#   make clean      remove build/ and bin/
#
# Release and debug objects live in different folders (build/release, build/debug):


CC       = gcc
CPPFLAGS = -Iinclude
STD      = -std=c11 -D_POSIX_C_SOURCE=200809L
WARN     = -Wall -Wextra -Wpedantic
DEPS     = -MMD -MP
LDLIBS   = -lm

CFLAGS_REL = -O3 -g $(STD) $(WARN)
CFLAGS_DBG = -O1 -g -fno-omit-frame-pointer $(STD) $(WARN) -fsanitize=address,undefined
LDFLAGS_DBG = -fsanitize=address,undefined

COMMON = args kkm_io kkm_utils kkm_core kernel
SERIAL = main_serial $(COMMON)

OBJ_REL = $(SERIAL:%=build/release/%.o)
OBJ_DBG = $(SERIAL:%=build/debug/%.o)

.PHONY: all debug clean

all: bin/main_serial

debug: bin/main_serial_dbg

# ---- link ---------------------------------------------------------------
bin/main_serial: $(OBJ_REL)
	@mkdir -p $(@D)
	$(CC) $^ -o $@ $(LDLIBS)

bin/main_serial_dbg: $(OBJ_DBG)
	@mkdir -p $(@D)
	$(CC) $(LDFLAGS_DBG) $^ -o $@ $(LDLIBS)

# ---- compile: one pattern rule per configuration ------------------------
build/release/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS_REL) $(DEPS) -c $< -o $@

build/debug/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS_DBG) $(DEPS) -c $< -o $@

clean:
	rm -rf build bin

-include $(OBJ_REL:.o=.d) $(OBJ_DBG:.o=.d)
