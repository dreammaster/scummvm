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

#include "visionnaire/vsplayer/main/app_globals.h"

namespace Visionnaire {

int g_projectVersion = 0;

// 1280 x 720 to begin with.
wxSize renderSize = {0x500, 0x2D0};
bool g_unlockAspect = false;
const char *g_loadingState = "Loading";
wxString passwd("SAVEGAMEPWD30");

TStandardPaths standardPaths;

int eMouseMessage = 0;
bool windowFocused = true;

// Made by Init() (THGameControl) and deleted by CleanUp().
TMasterControl *g_pGameControl = nullptr;
int GameMinDownTime = 0;
int g_traceFlags = 0;

int movex = 0;
int movey = 0;
int charmovex = 0;
int charmovey = 0;
int stopped_char = 0;

float xspeed = 0.0f;
float yspeed = 0.0f;
float speedDownX = 0.0f;
float speedDownY = 0.0f;
float startspeed = 0.1f;

bool matricesActive = false;

Std::vector<float> matrix1;
Std::vector<float> matrix2;
Std::vector<float> textMatrix;
Std::vector<float> invMatrix1;
Std::vector<int> fontShaderIndizes;
int fontShader = 0;
Std::vector<Common::String> luaDrawBeforeScene;
Std::vector<Common::String> luaDrawAfterScene;
Std::vector<Common::String> luaDrawAfterInterfaces;
Common::String drawLua;
float b2xoffset = 0.0f;
float b2yoffset = 0.0f;
float windowBrightness = 1.0f;
Common::Queue<SDL_Event> pushedEvents;

wxString passw("AGAME4VISPL4");

bool EngineUpdatePaused = false;

bool MainLoopsPaused = false;
wxPoint mousePos;
int numFingers = 0;
int bLeftButtonPressed = 0;
bool CanLoseFocus = true;
bool g_bMoviePauseAllowed = true;
Common::String protectedEngineEventHandler;
Common::String subtitleHook;
wxCriticalSection g_loadingScreenLock;
unsigned int lastFrameEnd = 0;
float fps = 0.0f;
int lastFrameTime = 0;

wxRect g_displayedArea;

void resetGlobals() {
	g_projectVersion = 0;
	renderSize = {0x500, 0x2D0};
	g_unlockAspect = false;
	eMouseMessage = 0;
	windowFocused = true;
	GameMinDownTime = 0;
	g_traceFlags = 0;

	movex = movey = 0;
	charmovex = charmovey = 0;
	stopped_char = 0;
	xspeed = yspeed = 0.0f;
	speedDownX = speedDownY = 0.0f;
	startspeed = 0.1f;

	matricesActive = false;
	matrix1.clear();
	matrix2.clear();
	textMatrix.clear();
	invMatrix1.clear();
	fontShaderIndizes.clear();
	fontShader = 0;
	luaDrawBeforeScene.clear();
	luaDrawAfterScene.clear();
	luaDrawAfterInterfaces.clear();
	drawLua.clear();
	b2xoffset = b2yoffset = 0.0f;
	windowBrightness = 1.0f;
	pushedEvents.clear();

	EngineUpdatePaused = false;
	MainLoopsPaused = false;
	mousePos = wxPoint();
	numFingers = 0;
	bLeftButtonPressed = 0;
	CanLoseFocus = true;
	g_bMoviePauseAllowed = true;
	protectedEngineEventHandler.clear();
	subtitleHook.clear();
	lastFrameEnd = 0;
	fps = 0.0f;
	lastFrameTime = 0;
	g_displayedArea = wxRect();
}

bool hasInverseMatrix() {
	return invMatrix1.size() == 9;
}

static idVec3 transformThrough(const Std::vector<float> &numbers, const wxPoint &point) {
	idMat3 matrix;

	for (int i = 0; i < 9; i++)
		matrix._m[i] = numbers[i];

	idVec3 vector;
	vector.x = (float)point.x;
	vector.y = (float)point.y;
	vector.z = 1.0f;

	return matrix * vector;
}

wxPoint transformByInverseMatrix(const wxPoint &point) {
	idVec3 result = transformThrough(invMatrix1, point);
	wxPoint transformed;

	transformed.x = (int)result.x;
	transformed.y = (int)result.y;
	return transformed;
}

bool hasMatrix() {
	return matrix1.size() == 9;
}

idVec3 transformByMatrix(const wxPoint &point) {
	return transformThrough(matrix1, point);
}

} // End of namespace Visionnaire
