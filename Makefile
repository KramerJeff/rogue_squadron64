PYTHON := python3

# provisional.ld is the hand-maintained linker script. roguesquadron.ld is regenerated
# by splat on every split and loses the hand-added overlay symbols (e.g. *_BASEROM_START).
LDSCRIPT := provisional.ld

TOOLSDIR := ./tools

CROSS   := mips-linux-gnu-
AS      := $(CROSS)as
LD      := $(CROSS)ld
CPP     := $(CROSS)cpp
OBJCOPY := $(CROSS)objcopy

WIBO := ./tools/wibo-x86_64
WIBO_VERSION := 1.2.0
MODERNASN := $(PYTHON) $(TOOLSDIR)/modern-asn64.py $(AS)

INCLUDE_DIRS := -I ./include/ -I ./ultralib/include/
DEFINES      := -DINCLUDE_ASM_USE_MACRO_INC -D_LANGUAGE_C
CPPFLAGS     := -E -lang-c
OPTFLAGS     = -O2
CFLAGS       = -quiet $(OPTFLAGS) -G0 -mips3 -mhard-float
ASFLAGS      := -EB -mabi=32 -mfp32 -mgp32 -mtune=vr4300 -march=vr4300 -mips3 -G0 -I./include

COMPILERSPATH := $(TOOLSDIR)/compilers
GCC281SN      := $(COMPILERSPATH)/gcc281sn/cc1n64.exe
GCC272SN0001  := $(COMPILERSPATH)/gcc272sn0001/cc1n64.exe

N64CC = $(GCC281SN)

C_DIRS    := $(shell find src -type d)
C_FILES   := $(foreach dir,$(C_DIRS),$(wildcard $(dir)/*.c))
# splat still writes asm for libultra (asm/libultra, asm/data/libultra) as a reference, but the build compiles
# libultra from the ultralib submodule instead (below), so those files are not assembled.
ASM_DIRS  := $(shell find asm -type d -not -path "asm/nonmatchings*" -not -path "asm/libultra*" -not -path "asm/data/libultra*")
ASM_FILES := $(foreach dir,$(ASM_DIRS),$(wildcard $(dir)/*.s))
BIN_FILES := $(shell find assets -type f -name "*.bin" -not -path "assets/main*" -not -path "assets/the_data_blob.bin" -not -path "assets/blob/*")
BLOB_DIR   := assets/blob
BLOB_FILES := $(shell $(PYTHON) $(TOOLSDIR)/pack_assets.py --deps $(BLOB_DIR))

# libultra 2.0I, the final-ROM build (libultra_rom), compiled with IDO 5.3 from ultralib/src. The objects are the
# ones the linker script names; their flags follow ultralib's makefiles/ido.mk for version I.
IDO53          := $(COMPILERSPATH)/ido5.3/cc
ULTRA_O_FILES  := $(sort $(shell grep -o 'build/ultralib/[A-Za-z0-9_/]*\.o' $(LDSCRIPT)))
ULTRA_DEFINES  := -D_MIPS_SZLONG=32 -DF3DEX_GBI -DBUILD_VERSION=VERSION_I -DBUILD_VERSION_STRING=\"2.0I\" -DNDEBUG -D_FINALROM
ULTRA_INCLUDES := -I ultralib/include -I ultralib/include/compiler/ido -I ultralib/include/PR -I ultralib/src
ULTRA_WARN     := -woff 516,649,838,712
ULTRA_OPT      := -O1
ULTRA_ASOPT    := -O1
ULTRA_MIPS     := -mips2 -o32

O_FILES   := $(ASM_FILES:%.s=build/%.o) $(BIN_FILES:%.bin=build/%.o) build/assets/the_data_blob.o $(C_FILES:%.c=build/%.o) $(ULTRA_O_FILES)

BUILD_DIRS := $(C_DIRS:%=build/%) $(ASM_DIRS:%=build/%) $(sort $(patsubst %/,build/%,$(dir $(BIN_FILES)))) \
              $(sort $(patsubst %/,%,$(dir $(ULTRA_O_FILES))))

SYMBOL_FILES := undefined_funcs_auto.txt undefined_syms_auto.txt symbol_files/cinematic_overlay.txt symbol_files/libultra.txt symbol_files/main_overlay.txt symbol_files/menu_overlay.txt symbol_files/mission_overlay.txt symbol_files/zlib.txt

.PHONY: clean

build/tyler.z64: build/tyler.elf
	$(OBJCOPY) $< $@ -O binary

build/tyler.elf: $(O_FILES) $(LDSCRIPT)
	$(LD) -Map=$@.map -EB -T $(LDSCRIPT) -T undefined_funcs_auto.txt -T undefined_syms_auto.txt -G0 -o $@

$(BUILD_DIRS):
	mkdir -p $@

$(GCC281SN):
	mkdir -p "$(@D)"
	wget --no-use-server-timestamps "https://github.com/marijnvdwerf/sn64/releases/download/1%2C0%2C0%2C2/cc1n64.exe" -P "$(@D)"
	chmod +x "$@" 2>/dev/null || test -x "$@"

$(GCC272SN0001):
	mkdir -p "$(@D)"
	wget --no-use-server-timestamps "https://github.com/decompme/compilers/releases/download/compilers/n64_sn272_0001.tar.gz" -P "$(@D)"
	# -m/--no-same-permissions/--no-overwrite-dir: WSL's /mnt/c often refuses utime/chmod
	tar xzf "$(@D)/n64_sn272_0001.tar.gz" -m --no-same-permissions --no-overwrite-dir -C "$(@D)"
	chmod +x "$@" 2>/dev/null || test -x "$@"

$(WIBO):
	wget --no-use-server-timestamps "https://github.com/decompals/wibo/releases/download/$(WIBO_VERSION)/wibo-x86_64" -O "$@"
	chmod +x "$@" 2>/dev/null || test -x "$@"

$(IDO53):
	mkdir -p "$(@D)"
	wget --no-use-server-timestamps "https://github.com/decompals/ido-static-recomp/releases/latest/download/ido-5.3-recomp-linux.tar.gz" -P "$(@D)"
	tar xzf "$(@D)/ido-5.3-recomp-linux.tar.gz" -m --no-same-permissions --no-overwrite-dir -C "$(@D)"
	rm -f "$(@D)/ido-5.3-recomp-linux.tar.gz"
	chmod +x "$(@D)"/* 2>/dev/null || test -x "$@"

# libultra per-directory flags (ultralib makefiles/ido.mk, versions D-I)
build/ultralib/libc/%.o build/ultralib/gu/%.o: ULTRA_OPT := -O3
build/ultralib/libc/%.o: ULTRA_ASOPT := -O2
build/ultralib/libc/ll.o: ULTRA_OPT := -O1
build/ultralib/libc/ll.o build/ultralib/os/exceptasm.o: ULTRA_MIPS := -mips3 -32

# After IDO, the steps ultralib uses for a modern linker (MODERN_LD): set the o32 ABI flag, let strip rewrite the
# symbol table in the order GNU ld expects, and drop the .mdebug debug section.
ULTRA_FIXUP = $(PYTHON) ultralib/tools/set_o32abi_bit.py $@ && $(CROSS)strip $@ -N dummy_symbol_to_rewrite_symtab \
	&& $(OBJCOPY) --remove-section .mdebug $@

build/ultralib/%.o: ultralib/src/%.c | $(BUILD_DIRS) $(IDO53)
	COMPILER_PATH=$(dir $(IDO53)) $(IDO53) -c -Wab,-r4300_mul -G 0 -nostdinc -Xcpluscomm -fullwarn $(ULTRA_WARN) $(ULTRA_OPT) \
		$(ULTRA_MIPS) -non_shared $(ULTRA_DEFINES) $(ULTRA_INCLUDES) -o $@ $<
	$(ULTRA_FIXUP)

# Assembled from the source's own directory, as ultralib does, so its relative includes resolve.
build/ultralib/%.o: ultralib/src/%.s | $(BUILD_DIRS) $(IDO53)
	cd $(<D) && COMPILER_PATH=$(abspath $(dir $(IDO53))) $(abspath $(IDO53)) -c -Wab,-r4300_mul -G 0 -nostdinc $(ULTRA_WARN) \
		$(ULTRA_ASOPT) $(ULTRA_MIPS) -non_shared $(ULTRA_DEFINES) $(addprefix -I $(CURDIR)/,$(filter-out -I,$(ULTRA_INCLUDES))) \
		-o $(CURDIR)/$@ $(<F)
	$(ULTRA_FIXUP)

build/src/main/boot_threads.s: N64CC = $(GCC272SN0001)
build/src/main/main_heap.s: N64CC = $(GCC272SN0001)
build/src/main/fatal_error_halt.s: N64CC = $(GCC272SN0001)
build/src/main/fatal_error_halt.s: OPTFLAGS = -O3
build/src/main/vi_mode_timing.s: N64CC = $(GCC272SN0001)
build/src/main/random_numbers.s: N64CC = $(GCC272SN0001)
build/src/main/random_numbers.s: CFLAGS += -fno-delayed-branch
build/src/main/periodic_callback.s: N64CC = $(GCC272SN0001)
build/src/main/display_list_builder.s: N64CC = $(GCC272SN0001)
build/src/main/display_list_builder.s: OPTFLAGS = -O3
# memcpy is a call, not the builtin: its small copies are not inlined
build/src/main/asset_dma_manifest.s: CFLAGS += -fno-builtin
build/src/main/save_eeprom_pak.s: CFLAGS += -fno-builtin
build/src/main/video_scheduler.s: N64CC = $(GCC272SN0001)
build/src/main/math_vec_trig.s: N64CC = $(GCC272SN0001)
build/src/main/texture_loader.s: N64CC = $(GCC272SN0001)
build/src/main/render_mode_profiler.s: N64CC = $(GCC272SN0001)
build/src/main/debug_text.s: N64CC = $(GCC272SN0001)
build/src/main/debug_text.s: OPTFLAGS = -O3
build/src/main/musyx_synth.s: N64CC = $(GCC272SN0001)
build/src/main/song_sequencer.s: N64CC = $(GCC272SN0001)
build/src/main/model_animation.s: N64CC = $(GCC272SN0001)
build/src/main/snd_file_parsing.s: N64CC = $(GCC272SN0001)
build/src/main/streamed_voices_3d_audio.s: N64CC = $(GCC272SN0001)
build/src/main/voice_pool.s: N64CC = $(GCC272SN0001)
build/src/main/voice_decode.s: N64CC = $(GCC272SN0001)
build/src/main/vec3_matrix_utils.s: N64CC = $(GCC272SN0001)
build/src/zlib/%.s: N64CC = $(GCC272SN0001)
build/src/zlib/%.s: OPTFLAGS = -O3

build/src/%.i: src/%.c | $(BUILD_DIRS)
	$(CPP) $(INCLUDE_DIRS) $(DEFINES) $(CPPFLAGS) $< -o $@

build/src/%.s: build/src/%.i | $(BUILD_DIRS) $(GCC281SN) $(GCC272SN0001) $(WIBO)
	$(WIBO) $(N64CC) $(CFLAGS) $< -o $@

build/src/%.o: build/src/%.s $(TOOLSDIR)/modern-asn64.py | $(BUILD_DIRS)
	$(MODERNASN) $(ASFLAGS) $< -o $@

build/%.o: %.s | $(BUILD_DIRS)
	$(AS) $(ASFLAGS) -o $@ $<

build/%.o: %.bin | $(BUILD_DIRS)
	$(LD) -r -b binary -o $@ $<

$(BLOB_DIR)/layout.json: | $(TOOLSDIR)/extract_assets.py
	$(PYTHON) $(TOOLSDIR)/extract_assets.py rogue_squadron.z64 $(BLOB_DIR)

ifneq ($(BLOB_FILES),)
$(BLOB_FILES):
endif

build/assets/the_data_blob.bin: $(BLOB_DIR)/layout.json $(TOOLSDIR)/pack_assets.py $(BLOB_FILES) | $(BUILD_DIRS)
	$(PYTHON) $(TOOLSDIR)/pack_assets.py $(BLOB_DIR) $@

build/assets/the_data_blob.o: build/assets/the_data_blob.bin
	$(LD) -r -b binary -o $@ $<

clean:
	rm -rf $(BUILD_DIRS)
