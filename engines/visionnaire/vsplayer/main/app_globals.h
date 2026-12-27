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

#ifndef VISIONNAIRE_VSPLAYER_MAIN_APP_GLOBALS_H
#define VISIONNAIRE_VSPLAYER_MAIN_APP_GLOBALS_H

// Global state referenced by main().

#include <cstdio>

#include "visionnaire/baselib/t_standard_paths.h"
#include "visionnaire/graphicslib/vector3d.h"
#include "visionnaire/stubs/sdl_stub.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TMasterControl;

extern SDL_Window *VSPlayerWindow;
extern SDL_GLContext VSPlayerContext;

/**
 * The engines whose behaviour this one codebase follows, oldest release first. The value of the game that is run
 * comes from the table of known games (detection_tables.h).
 */
enum class EngineVersion {
	k2009,     ///< 20 Jul 2009, MSVC 7.10: The Whispered World. Little endian container directory, keys from the MD5 of the UTF-16 password,
	           ///< XML project with the names T<id> and the ids of 52 and up 48 less than in the later engines
	k425,      ///< 4.2.5 / 1185 (2015): Deponia 2 and 3, The Whispered World Special Edition, Harvey's New Eyes
	k501d2017, ///< 5.0.1 / 1189 built 2017 (-O0): Deponia 4
	k501d2019, ///< 5.0.1 / 1189 built 8 Feb 2019: Deponia 1
	k503,      ///< 5.0.3 / 1192: The Night of the Rabbit, Anna's Quest, Chains of Satinav
	k53        ///< 5.3.x: Not Another Weekend, Nine Noir Lives, Dude, Where Is My Beer?
};

/** The engine whose behaviour is followed. */
extern EngineVersion g_engineVersion;

/** The text path of the 2017 builds of 5.0.1 and of The Whispered World (2009) has no HarfBuzz shaping and no glyphs made ahead. */
inline bool usesShapedText() {
	return g_engineVersion != EngineVersion::k2009 && g_engineVersion != EngineVersion::k501d2017;
}

/** The version of the project that the first read of the data gave (the build of 2009 reads its XML project whole at once, so the second read of
 *  the later builds does not take place and UpdateVersion() is given this one). */
extern int g_projectVersion;

extern wxString strAppName;
extern wxSize surfaceSize;
extern wxSize renderSize;

extern bool g_unlockAspect;

extern TStandardPaths standardPaths;

// wxFileName, not wxString: main() calls GetFullPath() on it, which is a wxFileName member.
extern wxFileName g_logfile;

extern std::FILE *LogFile;

// The scripts that draw (luaDrawBeforeScene and the others) are lists of the names of Lua functions that
// TMasterControl::Draw() runs before the scene, after it and after the interfaces.
extern std::vector<float> matrix1;
extern std::vector<float> matrix2;
extern std::vector<float> textMatrix;
extern std::vector<float> invMatrix1;

/** The point, moved through invMatrix1 (as the row vector x, y, 1 times the matrix; the numbers cut to whole ones). Not
 *  called unless invMatrix1 is set - the callers test hasInverseMatrix(). */
wxPoint transformByInverseMatrix(const wxPoint &point);
/** invMatrix1 is set (it has the 9 numbers). */
bool hasInverseMatrix();
/** matrix1 is set (it has the 9 numbers). */
bool hasMatrix();
/** The point, moved through matrix1 (as transformByInverseMatrix(), for the drawing; the numbers are not cut). */
idVec3 transformByMatrix(const wxPoint &point);
extern std::vector<int> fontShaderIndizes;
extern int fontShader;
extern std::vector<std::string> luaDrawBeforeScene;
extern std::vector<std::string> luaDrawAfterScene;
extern std::vector<std::string> luaDrawAfterInterfaces;
/**
 * The Lua code that `graphics.setDrawFunc(code)` of engine 4.2.5 (Deponia 2/3, The Whispered World Special
 * Edition) sets; run after every drawn scene (TMasterControl::Draw), "" for none.
 */
extern std::string drawLua;
extern float b2xoffset;
extern float b2yoffset;

extern int AppStatus;
extern int isProgramLooping;
extern int eMouseMessage;
extern unsigned char byte_11F8B01;
extern unsigned char byte_11F8B02;

extern wxPoint mousePos;
extern int numFingers;
extern int bLeftButtonPressed;
extern unsigned int lastMultigestureTicks;

extern TMasterControl *g_pGameControl;
extern wxRect g_displayedArea;
extern int GameMinDownTime;
extern int g_traceFlags;

extern const wchar_t *g_loadingState;

extern wxString passwd;

// Set by TGameController::ControllerAxisMouseMove/ControllerAxisCharacterMove
// (game_controller.cpp) for the game loop to consume as per-frame cursor /
// character movement deltas.
extern int movex;
extern int movey;
extern int charmovex;
extern int charmovey;
extern int stopped_char;

extern float xspeed;
extern float yspeed;
extern float speedDownX;
extern float speedDownY;
extern float startspeed;

extern bool matricesActive;

extern wxString passw;

extern unsigned int Vflags;
extern wxString FirstSceneName;
extern wxString VSPlayerTitle;

// The scripts set it with `system.pauseEngineUpdate = true` (see lua_system.cpp).
extern bool EngineUpdatePaused;

// The scripts set it with `system.pauseMainLoops = true` (see lua_system.cpp).
extern bool MainLoopsPaused;

extern bool CanLoseFocus;
extern bool g_bMoviePauseAllowed;
extern std::string protectedEngineEventHandler;
extern std::string subtitleHook;

extern wxCriticalSection g_loadingScreenLock;
extern unsigned int lastFrameEnd;
extern float fps;
extern int lastFrameTime;

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MAIN_APP_GLOBALS_H
