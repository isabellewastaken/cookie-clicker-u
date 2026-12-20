TOPDIR      := $(CURDIR)

ifeq ($(strip $(DEVKITPRO)),)
export DEVKITPRO := /opt/devkitpro
endif
ifeq ($(strip $(DEVKITPPC)),)
export DEVKITPPC := $(DEVKITPRO)/devkitPPC
endif
export PATH := $(DEVKITPPC)/bin:$(DEVKITPRO)/tools/bin:$(PATH)

TARGET      := CookieClickerWiiU
BUILD       := build
SOURCES     := src
INCLUDES    := include
ROMFS       := romfs

include $(DEVKITPRO)/wut/share/wut_rules

export CC     := powerpc-eabi-gcc
export CXX    := powerpc-eabi-g++
export LD     := powerpc-eabi-g++
export OUTPUT := $(TOPDIR)/$(TARGET)

LIBDIRS     := $(DEVKITPRO)/portlibs/wiiu $(DEVKITPRO)/portlibs/ppc $(WUT_ROOT)

export INCLUDE  := $(foreach dir,$(INCLUDES),-I$(TOPDIR)/$(dir)) \
                   $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                   -I$(TOPDIR)/$(BUILD)

export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

CFLAGS      += -O2 -Wall $(INCLUDE)
CXXFLAGS    += $(CFLAGS) -std=gnu++17
LDFLAGS     += $(MACHDEP) $(LIBPATHS) -specs=$(WUT_ROOT)/share/wut.specs -Wl,-Map,$(notdir $*.map)

LIBS        += -lSDL2_mixer -lmpg123 -lmodplug -lopusfile -lopus -lvorbisidec -logg -lSDL2_ttf -lharfbuzz -lfreetype -lbrotlidec -lbrotlicommon -lbz2 -lSDL2_image -lpng -ljpeg -lwebp -lz -lSDL2 -lwut -lm

ifneq ($(notdir $(CURDIR)),$(BUILD))

export VPATH    := $(foreach dir,$(SOURCES),$(TOPDIR)/$(dir))
export DEPSDIR  := $(TOPDIR)/$(BUILD)

CFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(TOPDIR)/$(dir)/*.c)))
CPPFILES    := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(TOPDIR)/$(dir)/*.cpp)))

export OFILES   := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o)

ifneq ($(ROMFS),)
export ROMFS_DIR := $(TOPDIR)/$(ROMFS)
endif

.PHONY: $(BUILD) clean all

all: $(BUILD)

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(TOPDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).rpx $(TARGET).elf $(TARGET).wuhb

else

DEPENDS := $(OFILES:.o=.d)

ifeq ($(strip $(ROMFS)),)
$(OUTPUT).rpx: $(OFILES)
else
$(OUTPUT).rpx: $(OFILES) $(ROMFS_DIR)
endif

-include $(DEPENDS)

endif
