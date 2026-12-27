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
CFLAGS := -g -Wall -O2 -DQUIRC_FLOAT_TYPE=float -DQUIRC_USE_TGMATH -mword-relocations -ffunction-sections $(ARCH) -D__3DS__ -I$(DEVKITPRO)/libctru/include -I$(DEVKITPRO)/citro2d/include -I$(DEVKITPRO)/citro3d/include
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17
CXXFLAGS += -DTHREEDSML_VERSION=\"$(PROJECT_VERSION)\"
ASFLAGS := -g $(ARCH)
LDFLAGS = -specs=3dsx.specs -g $(ARCH)
LIBS := -lopendsp -lcitro2d -lcitro3d -lcurl -lmbedtls -lmbedx509 -lmbedcrypto -lz -lctru -lm

# Optional streaming decoder ports. The base build remains usable when the
# packages are not installed; installing 3ds-libvorbisidec and 3ds-mpg123
# enables Ogg Vorbis and MP3 playback respectively.
DECODER_PKG_CONFIG := $(DEVKITPRO)/portlibs/3ds/bin/arm-none-eabi-pkg-config
VORBIS_CFLAGS := $(shell $(DECODER_PKG_CONFIG) --cflags vorbisidec 2>/dev/null)
VORBIS_LIBS := $(shell $(DECODER_PKG_CONFIG) --libs vorbisidec 2>/dev/null)
MPG123_PACKAGE := $(shell $(DECODER_PKG_CONFIG) --exists mpg123 2>/dev/null && echo mpg123 || $(DECODER_PKG_CONFIG) --exists libmpg123 2>/dev/null && echo libmpg123)
MPG123_CFLAGS := $(shell $(DECODER_PKG_CONFIG) --cflags $(MPG123_PACKAGE) 2>/dev/null)
MPG123_LIBS := $(shell $(DECODER_PKG_CONFIG) --libs $(MPG123_PACKAGE) 2>/dev/null)
ifneq ($(strip $(VORBIS_LIBS)),)
CFLAGS += $(VORBIS_CFLAGS) -DTHREEDSML_HAS_VORBIS
CXXFLAGS += $(VORBIS_CFLAGS) -DTHREEDSML_HAS_VORBIS
LIBS += $(VORBIS_LIBS)
endif
ifneq ($(strip $(MPG123_LIBS)),)
CFLAGS += $(MPG123_CFLAGS) -DTHREEDSML_HAS_MPG123
CXXFLAGS += $(MPG123_CFLAGS) -DTHREEDSML_HAS_MPG123
LIBS += $(MPG123_LIBS)
endif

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
	@if [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libcurl.a" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libmbedtls.a" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libmbedx509.a" ] || [ ! -f "$(DEVKITPRO)/portlibs/3ds/lib/libmbedcrypto.a" ]; then echo "error: install 3ds-curl 3ds-mbedtls 3ds-zlib with dkp-pacman"; exit 1; fi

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
