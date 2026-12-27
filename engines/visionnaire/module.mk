MODULE := engines/visionnaire

MODULE_OBJS = \
	visionnaire.o \
	console.o \
	metaengine.o \
	baselib/base64.o \
	baselib/sha1.o \
	baselib/sort.o \
	baselib/t_polygon_list.o \
	baselib/t_timer.o \
	graphicslib/max_rects_bin_pack.o \
	graphicslib/noise1234.o \
	graphicslib/vector3d.o \
	p2t/p2t.o \
	stubs/wx_file_config.o \
	stubs/wx_stub.o \
	utils/diagnostics.o \
	utils/easing.o

# This module can be built as a plugin
ifeq ($(ENABLE_VISIONNAIRE), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
