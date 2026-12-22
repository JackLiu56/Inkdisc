# Place this directory at examples/inkdisc in the DISC SDK.
SDK_ROOT ?= ../..
TP := $(SDK_ROOT)/third_party
DRV := $(TP)/lv_drivers
CROSS_COMPILE ?= $(SDK_ROOT)/toolchain/bin/mips-linux-gnu-
CC := $(CROSS_COMPILE)gcc
# GitHub release source archives only include inkdisc/.
VERSION_FILE := $(wildcard ../VERSION)
INK_VERSION := $(if $(VERSION_FILE),$(strip $(file <../VERSION)),$(word 3,$(file <CHANGES.md)))
B := build
APP := $(B)/tfcard/apps/inkdisc
CPPFLAGS := -I$(TP)/tinyalsa/include/tinyalsa -I$(TP)/fiio_decoder/include -I$(SDK_ROOT)/include -I$(TP)/lvgl/include -I$(TP)/lvgl/include/lvgl/src \
  -I$(TP)/freetype/include/freetype2 -I$(DRV) -I$(DRV)/display -I$(DRV)/indev \
  -D_GNU_SOURCE -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE \
  -DMAKE_SCREEN_RESOLUTION=2 -DMAKE_FBIO_WAITFORVSYNC -DLV_MAKE_BY_MIPS
CFLAGS := -std=gnu11 -O2 -Wall -Wextra -MMD -MP
LDFLAGS := -no-pie -Wl,--dynamic-linker=/lib/ld-linux-mipsn8.so.1 -Wl,-rpath,'$$ORIGIN'
CORE := browser button animation reader page_jump text paint storage settings battery screen music player_ui audio engine track_info
MODULES := main disc $(CORE) gain_check
OBJ := $(addprefix $(B)/,$(addsuffix .o,$(MODULES))) $(B)/fbdev.o $(B)/evdev.o
HW := $(SDK_ROOT)/lib/libdisc_hw.so.1
LIBS := $(TP)/lvgl/lib/liblvgl.a $(TP)/freetype/lib/libfreetype.a \
  $(HW) $(TP)/tinyalsa/lib/libtinyalsa.so.1.1.1

.PHONY: all package clean
all: $(B)/inkdisc

$(B):
	mkdir -p $@
$(B)/%.o: %.c $(VERSION_FILE) CHANGES.md Makefile | $(B)
	$(CC) $(CPPFLAGS) $(CFLAGS) -DINK_VERSION='"$(INK_VERSION)"' -c $< -o $@
$(B)/fbdev.o: $(DRV)/display/fbdev.c | $(B)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
$(B)/evdev.o: $(DRV)/indev/evdev.c | $(B)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
$(B)/inkdisc: $(OBJ) $(LIBS) Makefile
	$(CC) $(LDFLAGS) $(OBJ) $(LIBS) -lm -pthread -ldl -o $@
package: $(B)/inkdisc
	mkdir -p $(APP)/licenses $(B)/tfcard/Books $(B)/tfcard/Music
	install -m 0755 $(B)/inkdisc $(HW) $(APP)/
	install -m 0644 assets/app.json assets/icon.png assets/gbk.dat $(APP)/
	install -m 0644 assets/licenses/*.txt $(APP)/licenses/
	install -m 0644 assets/sample.txt $(B)/tfcard/Books/Please-Hold.txt
	install -m 0644 User-Guide.txt $(B)/tfcard/User-Guide.txt
clean:
	rm -rf build
-include $(OBJ:.o=.d)
