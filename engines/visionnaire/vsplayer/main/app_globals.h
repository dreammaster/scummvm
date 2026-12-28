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

#include "common/queue.h"
#include "common/std/vector.h"
#include "visionnaire/detection.h"
#include "visionnaire/baselib/t_standard_paths.h"
#include "visionnaire/graphicslib/vector3d.h"
#include "visionnaire/stubs/sdl_stub.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TMasterControl;

extern SDL_Window *VSPlayerWindow;
extern SDL_GLContext VSPlayerContext;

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
/** The brightness that the scripts have set, 1 is the normal one. */
extern float windowBrightness;

/** The events that the scripts make, for the main loop. */
extern Common::Queue<SDL_Event> pushedEvents;

extern TStandardPaths standardPaths;

// wxFileName, not wxString: main() calls GetFullPath() on it, which is a wxFileName member.
extern wxFileName g_logfile;

// The scripts that draw (luaDrawBeforeScene and the others) are lists of the names of Lua functions that
// TMasterControl::Draw() runs before the scene, after it and after the interfaces.
extern Std::vector<float> matrix1;
extern Std::vector<float> matrix2;
extern Std::vector<float> textMatrix;
extern Std::vector<float> invMatrix1;

/** The point, moved through invMatrix1 (as the row vector x, y, 1 times the matrix; the numbers cut to whole ones). Not
 *  called unless invMatrix1 is set - the callers test hasInverseMatrix(). */
wxPoint transformByInverseMatrix(const wxPoint &point);
/** invMatrix1 is set (it has the 9 numbers). */
bool hasInverseMatrix();
/** matrix1 is set (it has the 9 numbers). */
bool hasMatrix();
/** The point, moved through matrix1 (as transformByInverseMatrix(), for the drawing; the numbers are not cut). */
idVec3 transformByMatrix(const wxPoint &point);
extern Std::vector<int> fontShaderIndizes;
extern int fontShader;
extern Std::vector<Common::String> luaDrawBeforeScene;
extern Std::vector<Common::String> luaDrawAfterScene;
extern Std::vector<Common::String> luaDrawAfterInterfaces;
/**
 * The Lua code that `graphics.setDrawFunc(code)` of engine 4.2.5 (Deponia 2/3, The Whispered World Special
 * Edition) sets; run after every drawn scene (TMasterControl::Draw), "" for none.
 */
extern Common::String drawLua;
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

extern const char *g_loadingState;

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
extern Common::String protectedEngineEventHandler;
extern Common::String subtitleHook;

extern wxCriticalSection g_loadingScreenLock;
extern unsigned int lastFrameEnd;
extern float fps;
extern int lastFrameTime;

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MAIN_APP_GLOBALS_H
