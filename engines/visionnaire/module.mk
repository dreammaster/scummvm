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
	baselib/t_field_value.o \
	baselib/t_memory_buffer.o \
	baselib/t_polygon_list.o \
	baselib/t_standard_paths.o \
	baselib/t_temp_file.o \
	baselib/t_timer.o \
	baselib/t_xml_names.o \
	baselib/xml_common.o \
	baselib/xml_dom.o \
	baselib/xml_writer.o \
	datastruct/binary_project_reader.o \
	datastruct/data.o \
	datastruct/data_grp.o \
	datastruct/link.o \
	datastruct/t_sprite.o \
	datastruct/table.o \
	datastruct/type.o \
	datastruct/type_grp.o \
	datastruct/v_list.o \
	datastruct/ved_file.o \
	datastruct/vis_obj_ref.o \
	datastruct/visionaire.o \
	datastruct/visionaire_object.o \
	datastruct/xml_project_reader.o \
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
	utils/event_handler.o \
	vscommon/scripting/id.o \
	vsplayer/main/app_globals.o \
	vstables/record_callbacks.o \
	vstables/record_callbacks_manual.o \
	vstables/record_prints.o \
	vstables/records.o \
	vstables/ts_text.o \
	vstables/tt_action.o \
	vstables/tt_animation.o \
	vstables/tt_button.o \
	vstables/tt_character.o \
	vstables/tt_condition.o \
	vstables/tt_interface.o \
	vstables/tt_object.o \
	vstables/tt_scene.o \
	vstables/tt_sprite.o \
	vstables/tt_text.o \
	vstables/tt_value.o \
	vstables/visionaire_game.o \
	vstables/visionaire_game_upgrade.o

# This module can be built as a plugin
ifeq ($(ENABLE_VISIONNAIRE), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
