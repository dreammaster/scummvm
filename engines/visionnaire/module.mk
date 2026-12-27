MODULE := engines/visionnaire

MODULE_OBJS = \
	visionnaire.o \
	console.o \
	metaengine.o \
	baselib/base64.o \
	baselib/composed_file.o \
	baselib/file.o \
	baselib/mem_file.o \
	baselib/sha1.o \
	baselib/sort.o \
	baselib/t_char_holder.o \
	baselib/t_composed_file_manager.o \
	baselib/t_memory_buffer.o \
	baselib/t_polygon_list.o \
	baselib/t_standard_paths.o \
	baselib/t_temp_file.o \
	baselib/t_timer.o \
	datastruct/t_sprite.o \
	graphicslib/max_rects_bin_pack.o \
	graphicslib/noise1234.o \
	graphicslib/t_picture_mem.o \
	graphicslib/t_picture_png.o \
	graphicslib/vector3d.o \
	p2t/p2t.o \
	stubs/wx_file_config.o \
	stubs/wx_stub.o \
	utils/diagnostics.o \
	utils/easing.o \
	utils/event.o \
	utils/event_handler.o

# This module can be built as a plugin
ifeq ($(ENABLE_VISIONNAIRE), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
