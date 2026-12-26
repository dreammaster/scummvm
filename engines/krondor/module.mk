MODULE := engines/krondor

MODULE_OBJS = \
	krondor.o \
	console.o \
	metaengine.o \
	vars.o \
	src/audio/chan/audcmd07.o \
	src/audio/chan/sfxevent.o \
	src/audio/sfx/sfxstpal.o \
	src/audio/snd/sndbuffr.o \
	src/audio/snd/sfxterm.o \
	src/audio/snd/sndinit.o \
	src/audio/snd/sndstop.o \
	src/ui/menulbl.o \
	views/view1.o

# This module can be built as a plugin
ifeq ($(ENABLE_KRONDOR), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
