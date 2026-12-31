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
	graphicslib/freetype_font.o \
	graphicslib/graphics.o \
	graphicslib/graphics_backend.o \
	graphicslib/max_rects_bin_pack.o \
	graphicslib/noise1234.o \
	graphicslib/particle_haduken.o \
	graphicslib/particle_system.o \
	graphicslib/picture.o \
	graphicslib/preloaded_pic_manager.o \
	graphicslib/shader.o \
	graphicslib/software_graphics.o \
	graphicslib/sprite_cache.o \
	graphicslib/t_picture_mem.o \
	graphicslib/t_picture_png.o \
	graphicslib/t_sprite_handle.o \
	graphicslib/vector3d.o \
	mmedialib/t_movie.o \
	mmedialib/t_movie_player.o \
	p2t/p2t.o \
	soundengine/audio_bus.o \
	soundengine/audio_bus_manager.o \
	soundengine/bus_settings.o \
	soundengine/t_sound_streams.o \
	stubs/sdl_stub.o \
	stubs/wx_file_config.o \
	stubs/wx_stub.o \
	thirdparty/lua51.o \
	thirdparty/lua54.o \
	thirdparty/lua_backend51.o \
	thirdparty/lua_backend54.o \
	utils/diagnostics.o \
	utils/easing.o \
	utils/event.o \
	utils/event_handler.o \
	utils/tween.o \
	v501/t_sound_base.o \
	v501/t_sound_ffmpeg.o \
	v501/t_sound_interface.o \
	v503/t_sound_base.o \
	v503/t_sound_ffmpeg.o \
	v503/t_sound_interface.o \
	vscommon/c_animation.o \
	vscommon/c_font.o \
	vscommon/font_manager.o \
	vscommon/obj_access.o \
	vscommon/t_point_size.o \
	vscommon/scripting/argument.o \
	vscommon/scripting/argument_parser.o \
	vscommon/scripting/argument_syntax.o \
	vscommon/scripting/command.o \
	vscommon/scripting/common_commands.o \
	vscommon/scripting/id.o \
	vscommon/scripting/lua.o \
	vscommon/scripting/lua_api.o \
	vscommon/scripting/lua_conversion.o \
	vscommon/scripting/lua_globals.o \
	vscommon/scripting/lua_sprite.o \
	vscommon/scripting/lua_std_libs.o \
	vscommon/scripting/particles.o \
	vscommon/scripting/vis_lua.o \
	vscommon/scripting/vis_lua_debug.o \
	vscommon/scripting/visionaire_object_lua.o \
	vsplayer/animation_game.o \
	vsplayer/particles_game.o \
	vsplayer/t_console.o \
	vsplayer/t_game_client_sdk.o \
	vsplayer/t_paint_control.o \
	vsplayer/t_scene_action_area.o \
	vsplayer/tg_character.o \
	vsplayer/tg_command.o \
	vsplayer/tg_dialog.o \
	vsplayer/tg_interface.o \
	vsplayer/tg_item.o \
	vsplayer/tg_object.o \
	vsplayer/tg_object_manager.o \
	vsplayer/tg_scene.o \
	vsplayer/tg_scroll_button.o \
	vsplayer/tg_text.o \
	vsplayer/tg_way_system.o \
	vsplayer/actions/tg_action.o \
	vsplayer/actions/tg_action_commands.o \
	vsplayer/actions/tg_action_commands2.o \
	vsplayer/actions/tg_action_execute.o \
	vsplayer/control/cursor_control.o \
	vsplayer/control/game_control.o \
	vsplayer/control/game_controller.o \
	vsplayer/control/loading_control.o \
	vsplayer/control/master_control.o \
	vsplayer/control/t_scene_control.o \
	vsplayer/control/th_game_control.o \
	vsplayer/handlers/condition_listener.o \
	vsplayer/handlers/th_action.o \
	vsplayer/handlers/th_animation.o \
	vsplayer/handlers/th_button.o \
	vsplayer/handlers/th_character.o \
	vsplayer/handlers/th_interface.o \
	vsplayer/handlers/th_item.o \
	vsplayer/handlers/th_object.o \
	vsplayer/handlers/th_scene.o \
	vsplayer/handlers/th_text.o \
	vsplayer/main/app_functions.o \
	vsplayer/main/app_globals.o \
	vsplayer/managed/t_managed_object.o \
	vsplayer/managed/tm_button.o \
	vsplayer/managed/tm_character.o \
	vsplayer/managed/tm_object.o \
	vsplayer/managed/tm_savegame.o \
	vsplayer/scripting/lua_graphics.o \
	vsplayer/scripting/lua_system.o \
	vsplayer/scripting/player_commands.o \
	vsplayer/scripting/scripting_utils.o \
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

ifdef USE_OPENGL_SHADERS
MODULE_OBJS += \
	graphicslib/opengl_effects.o \
	graphicslib/opengl_graphics.o \
	graphicslib/opengl_shader.o
endif

ifdef USE_WEBP
MODULE_OBJS += \
	graphicslib/t_picture_webp.o
endif

# This module can be built as a plugin
ifeq ($(ENABLE_VISIONNAIRE), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o
