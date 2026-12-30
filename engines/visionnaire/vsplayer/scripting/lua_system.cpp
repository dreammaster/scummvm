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

// The global `system` of the scripts.

#include "visionnaire/vsplayer/scripting/lua_system.h"

#include "common/system.h"

#include "visionnaire/baselib/sha1.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/sub_sys.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/vscommon/c_animation.h"
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/vscommon/scripting/lua_conversion.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vscommon/scripting/vis_lua_objects.h"
#include "visionnaire/vsplayer/actions/tg_action.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/control/master_control.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/tg_dialog.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

/** The functions of `system`. */
static const luaL_Reg *systemFunctions();

int graphics_gc(lua_State *) {
	return 0;
}

// TODO: add the sizes of the textures.
unsigned long getGPUMem() {
	return 0x1172680;
}

unsigned long getProcessMem() {
	return 0;
}

// `system.pauseEngineUpdate`, `pauseMainLoops`, `pauseOnFocusLost` and `moviePauseAllowed` take a boolean,
// `selectedSavegame` a number.
static int system_newindex(lua_State *state) {
	const char *name = lua_tolstring(state, 2, nullptr);
	int type = lua_type(state, 3);

	if (!name)
		return 0;

	if (type == LUA_TNUMBER) {
		if (strcmp(name, "selectedSavegame") != 0)
			return 0;

		gameControl()->GetScene()->SetSelectedSavegame(static_cast<int>(lua_tointeger(state, 3)));
		return 1;
	}

	if (type == LUA_TSTRING) {
		// The names of three script functions.
		const char *value = lua_tolstring(state, 3, nullptr);

		if (strcmp(name, "protectedEngineEventHandler") == 0)
			*protectedEngineEventHandler = value;
		else if (strcmp(name, "subtitleHook") == 0)
			*subtitleHook = value;
		else if (strcmp(name, "waysystemHook") == 0)
			TGCharacter::RegisterHookFunctionCalcWay(wxString(value));
		return 0;
	}

	if (type != LUA_TBOOLEAN)
		return 0;

	if (strcmp(name, "moviePauseAllowed") == 0) {
		g_bMoviePauseAllowed = lua_toboolean(state, 3) != 0;
	} else if (strcmp(name, "pauseOnFocusLost") == 0) {
		CanLoseFocus = lua_toboolean(state, 3) != 0;
	} else if (strcmp(name, "pauseMainLoops") == 0) {
		MainLoopsPaused = lua_toboolean(state, 3) != 0;
	} else if (strcmp(name, "pauseEngineUpdate") == 0) {
		// (the object under the mouse is let go)
		TVisObjRef game = gameControl()->GetVisionaire()->GetGame();

		game.ClearLink(kGameCurrentObject, true);
		EngineUpdatePaused = lua_toboolean(state, 3) != 0;
	}

	return 0;
}

// The sounds of all kinds but the music: sound, speech, the second kind of sound and the global ones.
static const TSoundTypeEnum kSoundKinds[] = {TSoundTypeEnum::kSound, TSoundTypeEnum::kSpeech, TSoundTypeEnum::kSound2,
                                             TSoundTypeEnum::kGlobal
                                            };

static int system_resumeAllSounds(lua_State *) {
	for (TSoundTypeEnum kind : kSoundKinds)
		gameControl()->GetSoundManager()->Continue(kind);

	return 0;
}

static int system_resumeBackgroundMusic(lua_State *) {
	gameControl()->GetSoundManager()->Continue(TSoundTypeEnum::kMusic);
	return 0;
}

static int system_pauseAllSounds(lua_State *) {
	for (TSoundTypeEnum kind : kSoundKinds)
		gameControl()->GetSoundManager()->Pause(kind);

	return 0;
}

static int system_pauseBackgroundMusic(lua_State *) {
	gameControl()->GetSoundManager()->Pause(TSoundTypeEnum::kMusic);
	return 0;
}

static int system_resumeAllAnimations(lua_State *) {
	for (TGAnimation *animation : TGAnimation::GetRunningAnimations())
		animation->SetPaused(false);

	return 0;
}

static int system_pauseCurrentAnimations(lua_State *) {
	for (TGAnimation *animation : TGAnimation::GetRunningAnimations())
		animation->SetPaused(true);

	return 0;
}

static int system_registerActionPartHook(lua_State *state) {
	int command = static_cast<int>(luaL_checkinteger(state, 1));
	const char *name = luaL_checklstring(state, 2, nullptr);

	if (*name == '\0')
		TGAction::actionPartHook->erase(command);
	else
		(*TGAction::actionPartHook)[command] = name;
	return 0;
}

static int system_resumeAllActions(lua_State *) {
	for (TGAction *action : TGAction::GetRunningActions())
		action->SetPaused(false);

	return 0;
}

static int system_pauseCurrentActions(lua_State *) {
	for (TGAction *action : TGAction::GetRunningActions())
		action->SetPaused(true);

	return 0;
}

// The scripts do not see the game controllers, only their events.
static int system_controllercount(lua_State *state) {
	lua_pushinteger(state, 0);
	return 1;
}

static int system_controllername(lua_State *state) {
	luaL_checkinteger(state, 1);
	return 0;
}

static int system_controllerisgame(lua_State *state) {
	luaL_checkinteger(state, 1);
	lua_pushboolean(state, 0);
	return 1;
}

static int system_controllerguid(lua_State *state) {
	luaL_checkinteger(state, 1);
	return 0;
}

static int system_joystickcount(lua_State *state) {
	lua_pushinteger(state, 0);
	return 1;
}

// A table with the name of the video card and the number of CPU cores.
static int system_systemInfo(lua_State *state) {
	lua_createtable(state, 0, 0);

	lua_pushstring(state, "gpu");
	lua_pushstring(state, g_subSys ? g_subSys->GetGPUName().c_str() : "");
	lua_settable(state, -3);

	lua_pushstring(state, "cpuCores");
	lua_pushinteger(state, 1);
	lua_settable(state, -3);
	return 1;
}

// system.getCondition(condition) is whether the condition is true (an empty object gives whatever the empty
// condition is: true).
static int system_getCondition(lua_State *state) {
	LuaVisionaireObject *self = CheckVisionaireObject(state, 1, false);

	if (!self->object) {
		lua_pushboolean(state, 0);
		return 1;
	}

	TTCondition condition((TVisObjRef(self->object)));

	lua_pushboolean(state, condition.IsTrue());
	return 1;
}

// The size of the screen as "WIDTHxHEIGHT".
static void pushScreenSize(lua_State *state) {
	lua_pushstring(state, Common::String::format("%dx%d", g_system->getWidth(), g_system->getHeight()).c_str());
}

static int system_getDesktopDisplayMode(lua_State *state) {
	pushScreenSize(state);
	return 1;
}

// The movie of the game pauses, goes on, is skipped; the text that is shown is skipped; the cutscene that runs
// is skipped.
static int system_pauseVideo(lua_State *) {
	g_pGameControl->MoviePause();
	return 0;
}

static int system_resumeVideo(lua_State *) {
	g_pGameControl->MovieResume();
	return 0;
}

static int system_skipVideo(lua_State *) {
	g_pGameControl->SkipMovie();
	return 0;
}

static int system_skipText(lua_State *) {
	gameControl()->SkipCurrentText();
	return 0;
}

static int system_skipCutscene(lua_State *) {
	TGAction::SkipCutscene();
	return 0;
}

// The display modes in a list, there is only the one of the screen.
static int system_getDisplayModes(lua_State *state) {
	lua_createtable(state, 0, 0);
	lua_pushinteger(state, 1);
	pushScreenSize(state);
	lua_settable(state, -3);
	return 1;
}

// A function of `system` by its name, or one of the values.
static int system_index(lua_State *state) {
	int type = lua_type(state, 2);
	const char *name = lua_tolstring(state, 2, nullptr);

	if (type != LUA_TSTRING)
		return 0;

	for (const luaL_Reg *entry = systemFunctions(); entry->name; entry++) {
		if (strcmp(entry->name, name) == 0) {
			lua_pushcclosure(state, entry->func, 0);
			return 1;
		}
	}

	// fingersDown (the fingers on the touch screen), screenResolution (the size the game is drawn at),
	// windowResolution (the window), dialogScrollPosition, isGameCompiled, isVideoPlaying.
	if (strcmp(name, "fingersDown") == 0) {
		lua_pushinteger(state, numFingers);
	} else if (strcmp(name, "screenResolution") == 0) {
		wxPoint size;

		size.x = renderSize.width;
		size.y = renderSize.height;
		ConvertToLua(size);
	} else if (strcmp(name, "windowResolution") == 0) {
		wxPoint size;

		size.x = g_system->getWidth();
		size.y = g_system->getHeight();
		ConvertToLua(size);
	} else if (strcmp(name, "dialogScrollPosition") == 0) {
		lua_pushinteger(state, gameControl()->GetDialog()->GetCurrentScrollPosition());
	} else if (strcmp(name, "isGameCompiled") == 0) {
		lua_pushboolean(state, TComposedFileManager::IsGameCompiled());
	} else if (strcmp(name, "isVideoPlaying") == 0) {
		lua_pushboolean(state, g_pGameControl->IsVideoPlaying());
	} else if (strcmp(name, "vramUsed") == 0) {
		lua_pushinteger(state, static_cast<lua_Integer>(getGPUMem() >> 20));
	} else if (strcmp(name, "memoryUsed") == 0) {
		lua_pushinteger(state, static_cast<lua_Integer>(getProcessMem() >> 20));
	} else if (strcmp(name, "lastFrameTime") == 0) {
		lua_pushinteger(state, lastFrameTime);
	} else if (strcmp(name, "frameTime") == 0) {
		lua_pushinteger(state, static_cast<lua_Integer>(fps));
	} else if (strcmp(name, "cacheContents") == 0) {
		// The sprite cache of the graphics as lines of text, a line each.
		Std::list<wxString> contents;
		wxString text;

		graphics->GetSpriteCache()->PrintCacheContents(contents);

		for (const wxString &line : contents)
			text = text + line + "\n";

		lua_pushstring(state, text.mb_str());
	} else if (strcmp(name, "savegamesCount") == 0) {
		lua_pushinteger(state, gameControl()->GetScene()->GetSavegameCount());
	} else if (strcmp(name, "selectedSavegame") == 0) {
		lua_pushinteger(state, gameControl()->GetScene()->GetSelectedSavegameIndex());
	} else if (strcmp(name, "savegamesScrollPos") == 0) {
		lua_pushinteger(state, gameControl()->GetScene()->GetFirstVisibleSavegame());
	} else {
		return 0;
	}

	return 1;
}

static const luaL_Reg system_meths[] = {
	{"__index", system_index},
	{"__newindex", system_newindex},
	{"__gc", graphics_gc},
	{"getDisplayModes", system_getDisplayModes},
	{"controllerGuid", system_controllerguid},
	{"controllerName", system_controllername},
	{"controllerCount", system_controllercount},
	{"joystickCount", system_joystickcount},
	{"joystickIsController", system_controllerisgame},
	{"pauseCurrentActions", system_pauseCurrentActions},
	{"resumeAllActions", system_resumeAllActions},
	{"registerActionPartHook", system_registerActionPartHook},
	{"pauseCurrentAnimations", system_pauseCurrentAnimations},
	{"resumeAllAnimations", system_resumeAllAnimations},
	{"pauseBackgroundMusic", system_pauseBackgroundMusic},
	{"pauseAllSounds", system_pauseAllSounds},
	{"resumeBackgroundMusic", system_resumeBackgroundMusic},
	{"resumeAllSounds", system_resumeAllSounds},
	{"systemInfo", system_systemInfo},
	{"getCondition", system_getCondition},
	{"getDesktopDisplayMode", system_getDesktopDisplayMode},
	{"pauseVideo", system_pauseVideo},
	{"resumeVideo", system_resumeVideo},
	{"skipVideo", system_skipVideo},
	{"skipText", system_skipText},
	{"skipCutscene", system_skipCutscene},
	{nullptr, nullptr}
};

static const luaL_Reg *systemFunctions() {
	return system_meths;
}

// The `steam` and `galaxy` objects. They answer as they do when the SDK is not running: no licenses and no DLC,
// no controllers, no language.
static int steam_false(lua_State *state) {
	lua_pushboolean(state, 0);
	return 1;
}

static int steam_zero(lua_State *state) {
	lua_pushinteger(state, 0);
	return 1;
}

static int steam_noString(lua_State *state) {
	lua_pushstring(state, "");
	return 1;
}

static int steam_emptyTable(lua_State *state) {
	lua_createtable(state, 0, 0);
	return 1;
}

static int steam_minusOne(lua_State *state) {
	lua_pushinteger(state, -1);
	return 1;
}

static int steam_nothing(lua_State *) {
	return 0;
}

static const luaL_Reg steam_meths[] = {
	{"hasLicenseForApp", steam_false},
	{"dlcInstalled", steam_false},
	{"getCurrentGameLanguage", steam_noString},
	{"getControllers", steam_emptyTable},
	{"getStringForActionOrigin", steam_noString},
	{"getGlyphForActionOrigin", steam_noString},
	{"getDigitalActionOrigins", steam_emptyTable},
	{"getAnalogActionOrigins", steam_emptyTable},
	{"getCurrentActionSet", steam_zero},
	{"getDigitalActionHandle", steam_zero},
	{"getAnalogActionHandle", steam_zero},
	{"getActionSetHandle", steam_zero},
	{"activateActionSet", steam_nothing},
	{"getGamepadIndexForController", steam_minusOne},
	{"getControllerForGamepadIndex", steam_zero},
	{"getAnalogActionData", steam_emptyTable},
	{"getDigitalActionData", steam_emptyTable},
	{"getMotionData", steam_emptyTable},
	{"showBindingPanel", steam_false},
	{nullptr, nullptr}
};

static const luaL_Reg galaxy_meths[] = {
	{"dlcInstalled", steam_false},
	{"getCurrentGameLanguage", steam_noString},
	{nullptr, nullptr}
};

/** What the steam object of the engines from 5.0.3 on has more. */
static const luaL_Reg steam503_meths[] = {
	{"getFormFactor", steam_zero},
	{"isSteamDeck", steam_false},
	{nullptr, nullptr}
};

static void openSdkObject(lua_State *state, const char *name, const luaL_Reg *methods, const luaL_Reg *more = nullptr) {
	lua_createtable(state, 0, 0);
	luaL_setfuncs(state, methods, 0);

	if (more)
		luaL_setfuncs(state, more, 0);

	lua_setglobal(state, name);
}

void lua_open_system(lua_State *state) {
	luaL_newmetatable(state, "Visionaire.TSystem");
	lua_pushlstring(state, "__index", 7);
	lua_pushvalue(state, -2);
	lua_rawset(state, -3);
	luaL_setfuncs(state, system_meths, 0);

	lua_createtable(state, 0, 0);
	lua_getfield(state, LUA_REGISTRYINDEX, "Visionaire.TSystem");
	lua_setmetatable(state, -2);
	lua_setglobal(state, "system");

	openSdkObject(state, "steam", steam_meths, g_engineVersion >= EngineVersion::k503 ? steam503_meths : nullptr);
	openSdkObject(state, "galaxy", galaxy_meths);
}

// sha1("text") is the hash as 40 hex digits.
int lua_sha1(lua_State *state) {
	const char *text = luaL_checklstring(state, 1, nullptr);
	unsigned char hash[20];
	char hex[41];

	sha1::calc(text, static_cast<int>(strlen(text)), hash);
	sha1::toHexString(hash, hex);
	lua_pushstring(state, hex);
	return 1;
}

// setDelay(milliseconds, function or code): runs the function (the Lua function itself, kept by a reference) or
// the piece of Lua code of the text after the time.
int lua_setDelay(lua_State *state) {
	int delay = static_cast<int>(luaL_checkinteger(state, 1));
	int type = lua_type(state, 2);

	if (type == LUA_TSTRING) {
		gameControl()->SetDelay(delay, Common::String(lua_tolstring(state, 2, nullptr)));
	} else if (type == LUA_TFUNCTION) {
		gameControl()->SetDelay(delay, luaL_ref(state, LUA_REGISTRYINDEX));
	} else {
		lua_pushstring(state, "param 2 should be string or function");
		lua_error(state);
	}

	return 0;
}

void InitDrawLua(lua_State *state) {
	lua_settop(state, 0);

	luaopen_Graphics(state);

	lua_pushcclosure(state, lua_sha1, 0);
	lua_setglobal(state, "sha1");

	luaopen_GraphicsObject(state);
	lua_open_system(state);

	lua_pushcclosure(state, lua_setDelay, 0);
	lua_setglobal(state, "setDelay");
}

} // End of namespace Visionnaire
