/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "visionnaire/visionnaire.h"
#include "graphics/framelimiter.h"
#include "visionnaire/detection.h"
#include "visionnaire/console.h"
#include "visionnaire/stubs/wx_stub.h"
#include "common/scummsys.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/events.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/paletteman.h"

// Temporary: headers that no compiled file includes yet
#include "visionnaire/baselib/base64.h"
#include "visionnaire/baselib/build_progress_event.h"
#include "visionnaire/baselib/composed_file.h"
#include "visionnaire/baselib/file.h"
#include "visionnaire/baselib/matroska.h"
#include "visionnaire/baselib/mem_file.h"
#include "visionnaire/baselib/sha1.h"
#include "visionnaire/baselib/sort.h"
#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/baselib/t_field_value.h"
#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/baselib/t_polygon_list.h"
#include "visionnaire/baselib/t_standard_paths.h"
#include "visionnaire/baselib/t_temp_file.h"
#include "visionnaire/baselib/t_text_language.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/baselib/t_xml_names.h"
#include "visionnaire/baselib/xml_common.h"
#include "visionnaire/baselib/xml_dom.h"
#include "visionnaire/baselib/xml_writer.h"
#include "visionnaire/datastruct/binary_project_reader.h"
#include "visionnaire/datastruct/compare_info.h"
#include "visionnaire/datastruct/data.h"
#include "visionnaire/datastruct/data_grp.h"
#include "visionnaire/datastruct/event_handler.h"
#include "visionnaire/datastruct/link.h"
#include "visionnaire/datastruct/load_save_progress_event.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/datastruct/table.h"
#include "visionnaire/datastruct/type.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/ved_file.h"
#include "visionnaire/datastruct/vis_enums.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/datastruct/xml_project_reader.h"
#include "visionnaire/graphicslib/builtin_shaders.h"
#include "visionnaire/graphicslib/freetype_font.h"
#include "visionnaire/graphicslib/gl_backend.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/graphics_backend.h"
#include "visionnaire/graphicslib/max_rects_bin_pack.h"
#include "visionnaire/graphicslib/noise1234.h"
#include "visionnaire/graphicslib/particle_haduken.h"
#include "visionnaire/graphicslib/particle_system.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/graphicslib/preloaded_pic_manager.h"
#include "visionnaire/graphicslib/shader.h"
#include "visionnaire/graphicslib/software_graphics.h"
#include "visionnaire/graphicslib/sprite_cache.h"
#include "visionnaire/graphicslib/sub_sys.h"
#include "visionnaire/graphicslib/t_framebuffer.h"
#include "visionnaire/graphicslib/t_picture_format.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/graphicslib/t_picture_preloader.h"
#include "visionnaire/graphicslib/t_sprite_handle.h"
#include "visionnaire/graphicslib/vector3d.h"
#include "visionnaire/mmedialib/t_movie.h"
#include "visionnaire/mmedialib/t_movie_codecs.h"
#include "visionnaire/p2t/p2t.h"
#include "visionnaire/player.h"
#include "visionnaire/soundengine/audio_data_source.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/soundengine/t_sound_stream.h"
#include "visionnaire/stubs/glm_stub.h"
#include "visionnaire/stubs/sdl_stub.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/utils/easing.h"
#include "visionnaire/utils/event.h"
#include "visionnaire/utils/event_handler.h"
#include "visionnaire/utils/t_signal_data.h"
#include "visionnaire/utils/t_signal_slot.h"
#include "visionnaire/utils/tween.h"
#include "visionnaire/v501/t_sound_base.h"
#include "visionnaire/v501/t_sound_ffmpeg.h"
#include "visionnaire/v501/t_sound_interface.h"
#include "visionnaire/v501/t_sound_item.h"
#include "visionnaire/v503/t_sound_base.h"
#include "visionnaire/v503/t_sound_ffmpeg.h"
#include "visionnaire/v503/t_sound_interface.h"
#include "visionnaire/v503/t_sound_item.h"
#include "visionnaire/vscommon/c_animation.h"
#include "visionnaire/vscommon/c_font.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vscommon/obj_access.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/argument_parser.h"
#include "visionnaire/vscommon/scripting/argument_syntax.h"
#include "visionnaire/vscommon/scripting/command.h"
#include "visionnaire/vscommon/scripting/id.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/vscommon/scripting/lua_conversion.h"
#include "visionnaire/vscommon/scripting/lua_std_libs.h"
#include "visionnaire/vscommon/scripting/particles.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vscommon/scripting/vis_lua_objects.h"
#include "visionnaire/vscommon/t_point_size.h"
#include "visionnaire/vsplayer/actions/tg_action.h"
#include "visionnaire/vsplayer/actions/tg_action_executor.h"
#include "visionnaire/vsplayer/actions/tg_action_info.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/cursor_control.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/control/game_controller.h"
#include "visionnaire/vsplayer/control/loading_control.h"
#include "visionnaire/vsplayer/control/master_control.h"
#include "visionnaire/vsplayer/control/s_cursor.h"
#include "visionnaire/vsplayer/control/t_scene_control.h"
#include "visionnaire/vsplayer/control/th_game_control.h"
#include "visionnaire/vsplayer/handlers/condition_listener.h"
#include "visionnaire/vsplayer/handlers/th_action.h"
#include "visionnaire/vsplayer/handlers/th_animation.h"
#include "visionnaire/vsplayer/handlers/th_button.h"
#include "visionnaire/vsplayer/handlers/th_character.h"
#include "visionnaire/vsplayer/handlers/th_interface.h"
#include "visionnaire/vsplayer/handlers/th_item.h"
#include "visionnaire/vsplayer/handlers/th_object.h"
#include "visionnaire/vsplayer/handlers/th_scene.h"
#include "visionnaire/vsplayer/handlers/th_text.h"
#include "visionnaire/vsplayer/main/app_config.h"
#include "visionnaire/vsplayer/main/app_functions.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/managed/t_animation_owner.h"
#include "visionnaire/vsplayer/managed/t_managed_object.h"
#include "visionnaire/vsplayer/managed/tm_button.h"
#include "visionnaire/vsplayer/managed/tm_character.h"
#include "visionnaire/vsplayer/managed/tm_object.h"
#include "visionnaire/vsplayer/managed/tm_savegame.h"
#include "visionnaire/vsplayer/managed/tm_savegame_area.h"
#include "visionnaire/vsplayer/particles_game.h"
#include "visionnaire/vsplayer/scripting/lua_system.h"
#include "visionnaire/vsplayer/scripting/player_commands.h"
#include "visionnaire/vsplayer/t_console.h"
#include "visionnaire/vsplayer/t_game_client_sdk.h"
#include "visionnaire/vsplayer/t_paint_control.h"
#include "visionnaire/vsplayer/t_scene_action_area.h"
#include "visionnaire/vsplayer/tg_action_area.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/tg_command.h"
#include "visionnaire/vsplayer/tg_detect_info.h"
#include "visionnaire/vsplayer/tg_dialog.h"
#include "visionnaire/vsplayer/tg_event_info.h"
#include "visionnaire/vsplayer/tg_interface.h"
#include "visionnaire/vsplayer/tg_item.h"
#include "visionnaire/vsplayer/tg_object.h"
#include "visionnaire/vsplayer/tg_object_manager.h"
#include "visionnaire/vsplayer/tg_place_holder.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vsplayer/tg_scroll_button.h"
#include "visionnaire/vsplayer/tg_text.h"
#include "visionnaire/vsplayer/tg_way_system.h"
#include "visionnaire/vstables/e_command.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"
#include "visionnaire/vstables/ts_text.h"
#include "visionnaire/vstables/tt_action.h"
#include "visionnaire/vstables/tt_button.h"
#include "visionnaire/vstables/tt_scene.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/vstables/visionaire_game.h"
#include "visionnaire/vstables/visionaire_game_upgrade.h"
#include "visionnaire/vstables/xml_names_data.h"

namespace Visionnaire {

VisionnaireEngine *g_engine;

VisionnaireEngine::VisionnaireEngine(OSystem *syst, const VisionnaireGameDescription *gameDesc) : Engine(syst),
	_gameDescription(gameDesc), _randomSource("Visionnaire") {
	g_engine = this;
}

VisionnaireEngine::~VisionnaireEngine() {
	wxDeleteTempFiles();
	delete _screen;
}

uint32 VisionnaireEngine::getFeatures() const {
	return _gameDescription->desc.flags;
}

Common::String VisionnaireEngine::getGameId() const {
	return _gameDescription->desc.gameId;
}

void VisionnaireEngine::initializePath(const Common::FSNode &gamePath) {
	Engine::initializePath(gamePath);
	SearchMan.addSubDirectoryMatching(gamePath, "data/noarch/game", 0, 4);
}

Common::Error VisionnaireEngine::run() {
	// Initialize 320x200 paletted graphics mode
	initGraphics(320, 200);
	_screen = new Graphics::Screen();

	// Set the engine's debugger console
	setDebugger(new Console());

	// If a savegame was selected from the launcher, load it
	int saveSlot = ConfMan.getInt("save_slot");
	if (saveSlot != -1)
		(void)loadGameState(saveSlot);

	// Draw a series of boxes on screen as a sample
	for (int i = 0; i < 100; ++i)
		_screen->frameRect(Common::Rect(i, i, 320 - i, 200 - i), i);
	_screen->update();

	// Simple event handling loop
	byte pal[256 * 3] = { 0 };
	Common::Event e;
	int offset = 0;

	Graphics::FrameLimiter limiter(g_system, 60);
	while (!shouldQuit()) {
		while (g_system->getEventManager()->pollEvent(e)) {
		}

		// Cycle through a simple palette
		++offset;
		for (int i = 0; i < 256; ++i)
			pal[i * 3 + 1] = (i + offset) % 256;
		g_system->getPaletteManager()->setPalette(pal, 0, 256);
		// Delay for a bit. All events loops should have a delay
		// to prevent the system being unduly loaded
		limiter.delayBeforeSwap();
		_screen->update();
		limiter.startFrame();
	}

	return Common::kNoError;
}

Common::Error VisionnaireEngine::syncGame(Common::Serializer &s) {
	// The Serializer has methods isLoading() and isSaving()
	// if you need to specific steps; for example setting
	// an array size after reading it's length, whereas
	// for saving it would write the existing array's length
	int dummy = 0;
	s.syncAsUint32LE(dummy);

	return Common::kNoError;
}

} // End of namespace Visionnaire
