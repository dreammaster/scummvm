MODULE := engines/yendor

MODULE_OBJS = \
	console.o \
	metaengine.o \
	yendor23/yendor.o \
	yendor23/gfx/pictures.o \
	yendor23/views/view1.o

# This module can be built as a plugin
ifeq ($(ENABLE_YENDOR), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
