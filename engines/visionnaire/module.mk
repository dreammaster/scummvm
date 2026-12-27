MODULE := engines/visionnaire

MODULE_OBJS = \
	visionnaire.o \
	console.o \
	metaengine.o \
	stubs/wx_file_config.o \
	stubs/wx_stub.o

# This module can be built as a plugin
ifeq ($(ENABLE_VISIONNAIRE), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
