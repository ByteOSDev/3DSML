.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment")
endif
ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

TARGET := 3DSML
BUILD := build
SOURCES := source source/quirc source/miniz
DATA :=
INCLUDES :=

APP_TITLE := 3DSML
APP_DESCRIPTION := Dual-screen utility suite for Original Nintendo 3DS
APP_AUTHOR := ByteOSDev
PROJECT_VERSION := $(shell cat "$(TOPDIR)/../VERSION" 2>/dev/null || echo 0.0.0)
VERSION_CORE := $(shell printf '%s' "$(PROJECT_VERSION)" | sed 's/^[vV]//; s/[-+].*//')
VERSION_MAJOR := $(word 1,$(subst ., ,$(VERSION_CORE)))
VERSION_MINOR := $(word 2,$(subst ., ,$(VERSION_CORE)))
VERSION_MICRO := $(word 3,$(subst ., ,$(VERSION_CORE)))

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := -g -Wall -O2 -DQUIRC_FLOAT_TYPE=float -DQUIRC_USE_TGMATH -mword-relocations -ffunction-sections $(ARCH) -D__3DS__ -I$(DEVKITPRO)/libctru/include -I$(DEVKITPRO)/citro2d/include -I$(DEVKITPRO)/citro3d/include -I$(DEVKITPRO)/portlibs/3ds/include
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17
CXXFLAGS += -DTHREEDSML_VERSION=\"$(PROJECT_VERSION)\"
ASFLAGS := -g $(ARCH)
LDFLAGS = -specs=3dsx.specs -g $(ARCH)
LIBS := -lopendsp -lcitro2d -lcitro3d -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -larchive -llz4 -lzstd -lbz2 -llzma -lz -ljpeg -lctru -lm

# JPEG covers use devkitPro's libjpeg-turbo port.\n# OpenDSP builds its bundled MP3 and Ogg/Vorbis decoders as part of the pinned
# library build. No separately installed compressed-audio decoder ports are needed.

# Use explicit devkitPro library paths instead of relying on CTRULIB.
OPENDSP_DIR := $(TOPDIR)/opendsp
OPENDSP_COMMIT := 7302b7a75719ccf7ef915547a0d2a41a9becc17b
CXXFLAGS += -I$(OPENDSP_DIR)/library/include
CFLAGS += -I$(OPENDSP_DIR)/library/include
LIBDIRS := $(OPENDSP_DIR)/library $(DEVKITPRO)/libctru $(DEVKITPRO)/citro2d $(DEVKITPRO)/citro3d $(DEVKITPRO)/portlibs/3ds

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT := $(CURDIR)/$(TARGET)
export TOPDIR := $(CURDIR)
export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
PICAFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.v.pica)))
OFILES_BIN := $(PICAFILES:.v.pica=.shbin.o)
HFILES := $(PICAFILES:.v.pica=_shbin.h)

ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif

export OFILES := $(OFILES_BIN) $(CPPFILES:.cpp=.o) $(CFILES:.c=.o)
export OFILES_SOURCES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o)
export HFILES := $(HFILES)
export INCLUDE := -I$(CURDIR) -I$(TOPDIR) -I$(TOPDIR)/$(BUILD) -I$(TOPDIR)/$(SOURCES) \
                  $(foreach dir,$(INCLUDES),-I$(TOPDIR)/$(dir)) \
                  $(foreach dir,$(LIBDIRS),-I$(dir)/include)
export CFLAGS += $(INCLUDE)
export CXXFLAGS += $(INCLUDE)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: all cia clean curl-deps

all:
	@mkdir -p $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

cia:
	@mkdir -p $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile cia

clean:
	@rm -rf $(BUILD) $(TARGET).3dsx $(TARGET).elf $(TARGET).smdh $(TARGET).cia

else

.PHONY: all cia opendsp curl-deps
all: curl-deps $(OUTPUT).3dsx

# OpenDSP is pinned to a reviewed commit. It replaces the dumped Nintendo DSP
# firmware in-process; 3DSML never writes or replaces sdmc:/3ds/dspfirm.cdc.
curl-deps:
	@if [ ! -f "$(DEVKITPRO)/portlibs/3ds/include/curl/curl.h" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libcurl.a" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libmbedtls.a" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libmbedx509.a" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libmbedcrypto.a" ]; then echo "error: 3DS HTTPS development files are incomplete."; echo "Install/repair them with: sudo dkp-pacman -S --needed 3ds-curl 3ds-mbedtls 3ds-zlib"; echo "Expected header: $(DEVKITPRO)/portlibs/3ds/include/curl/curl.h"; exit 1; fi
	@if [ ! -f "$(DEVKITPRO)/portlibs/3ds/include/archive.h" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libarchive.a" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/include/lz4.h" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/liblz4.a" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/include/zstd.h" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libzstd.a" ]; then echo "error: UniStore archive extraction requires libarchive, LZ4, and Zstandard."; echo "Install them with: sudo dkp-pacman -S --needed 3ds-libarchive 3ds-lz4"; echo "Expected headers: archive.h, lz4.h, zstd.h"; exit 1; fi
	@if [ ! -f "$(DEVKITPRO)/portlibs/3ds/include/jpeglib.h" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libjpeg.a" ]; then echo "error: JPEG cover-art support requires devkitPro libjpeg-turbo."; echo "Install it with: sudo dkp-pacman -S --needed 3ds-libjpeg-turbo"; echo "Expected header: $(DEVKITPRO)/portlibs/3ds/include/jpeglib.h"; exit 1; fi

opendsp:
	@if [ ! -d "$(OPENDSP_DIR)/.git" ]; then git clone https://github.com/Cellenseres/OpenDSP.git "$(OPENDSP_DIR)"; fi
	@git -C "$(OPENDSP_DIR)" fetch --depth 1 origin "$(OPENDSP_COMMIT)"
	@git -C "$(OPENDSP_DIR)" checkout --detach "$(OPENDSP_COMMIT)"
	@mkdir -p "$(OPENDSP_DIR)/library/build/aac" "$(OPENDSP_DIR)/library/build/audio" "$(OPENDSP_DIR)/library/build/third_party"
	@$(MAKE) --no-print-directory -C "$(OPENDSP_DIR)/library"

cia: curl-deps $(OUTPUT).cia

$(TOPDIR)/icon.png: $(TOPDIR)/tools/generate_icon.py
	python3 $< $@

$(OUTPUT).smdh: $(TOPDIR)/icon.png
	smdhtool --create "$(APP_TITLE)" "$(APP_DESCRIPTION)" "$(APP_AUTHOR)" "$<" "$@"

$(OUTPUT).cia: $(OUTPUT).elf $(OUTPUT).smdh $(TOPDIR)/cia.rsf
	makerom -f cia -o "$@" -rsf "$(TOPDIR)/cia.rsf" -target t -elf "$(OUTPUT).elf" -icon "$(OUTPUT).smdh" -desc app:4 -major $(VERSION_MAJOR) -minor $(VERSION_MINOR) -micro $(VERSION_MICRO)

$(OUTPUT).3dsx: $(OUTPUT).elf

$(OFILES): opendsp

$(OUTPUT).elf: $(OFILES) opendsp

$(OFILES_SOURCES): $(HFILES)

%.shbin: %.v.pica
	picasso -o "$@" "$<"

%.shbin.o %_shbin.h: %.shbin
	$(bin2o)

-include $(DEPSDIR)/*.d

endif
