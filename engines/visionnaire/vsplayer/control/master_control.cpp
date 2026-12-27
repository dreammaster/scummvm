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

#include "visionnaire/vsplayer/control/master_control.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vsplayer/control/t_scene_control.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vscommon/scripting/lua_api.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/v501/t_sound_ffmpeg.h"
#include "visionnaire/v503/t_sound_ffmpeg.h"
#include "visionnaire/vscommon/obj_access.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/control/game_controller.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

TMasterControl::TMasterControl() {
	_cursorControl = new TCursorControl();
	_gameController = new TGameController();
	_loadingControl = new TLoadingControl();
	// the sound of the engine up to 5.0.1 (a fade for all sounds) and that from 5.0.3 on (fades per sound and buses)
	if (g_engineVersion >= EngineVersion::k503)
		_soundManager = new V503::TSoundFFMPEG();
	else
		_soundManager = new V501::TSoundFFMPEG();
	_fontManager = new TFontManager();
	_gameClientSDK = new TGameClientSDK();
	// TGameControl embeds an actual TSceneControl by value and points this at it - a previous version of this
	// constructor also heap-allocated one here as a filler guess, which caused ~TMasterControl() to `delete`
	// TGameControl's non-heap member and corrupt the heap.
	_moviesEnabled = true;
}

TMasterControl::~TMasterControl() {
	delete _cursorControl;
	delete _gameController;
	delete _loadingControl;
	delete _soundManager;
	delete _fontManager;
	delete _gameClientSDK;
}

void TMasterControl::QuitGame() {
	_quitGame = true;
}

bool TMasterControl::GetQuitGame() const {
	return _quitGame;
}

void TMasterControl::SetClearMessage() {
	_clearMessage = true;
}

bool TMasterControl::GetClearMessage() {
	bool result = _clearMessage;
	_clearMessage = false;
	return result;
}

TPaintControl *TMasterControl::GetMainControl() {
	return _sceneControl->GetScene();
}

TCursorControl *TMasterControl::GetCursorControl() {
	return _cursorControl;
}

TGameController *TMasterControl::GetGameController() {
	return _gameController;
}

TSoundManager *TMasterControl::GetSoundManager() const {
	return _soundManager;
}

TFontManager *TMasterControl::GetFontManager() {
	return _fontManager;
}

TGameClientSDK *TMasterControl::GetGameClientSDK() const {
	return _gameClientSDK;
}

// The two pictures, whether the bar fills (the status cover is not set), the sound and the place of the bar.
void FillLoadingScreen(SLoadingScreen &screen, const TVisObjRef &source) {
	screen.status = source.GetSprite(kLoadingStatusSprite);
	screen.statusPosition = screen.status.GetPosition();
	screen.background = source.GetSprite(kLoadingSprite);
	screen.fillForward = !source.GetBool(kLoadingStatusCover);
	screen.music = source.GetPath(kLoadingMusic).GetFullPath().ToStdWstring();
}

void TMasterControl::SetLoadingScreen(SLoadingScreen &screen) {
	_loadingScreen = screen;
}

void TMasterControl::ShowLoadingScreen() {
	if (!_loadingControl)
		return;
	// The window's size is put in the screen.
	_loadingScreenCachedWidth = _windowWidth;
	_loadingScreenCachedHeight = _windowHeight;
	_loadingScreen.windowWidth = _windowWidth;
	_loadingScreen.windowHeight = _windowHeight;
	_loadingControl->Init(_loadingScreen, _soundManager);
}

void TMasterControl::CleanUp() {
	// Empty in the original (a single `retn`).
}

void TMasterControl::EnableMovies(bool enable) {
	_moviesEnabled = enable;
}

// Every interface in the list is drawn, from the last to the first (the list is walked backwards), if it is
// shown always, or the game does not hide the interfaces and no movie plays.
void TMasterControl::DrawInterfaces() {
	TVisObjRef game = _visionaire->GetGame();
	TVisObjRef scene = game.GetLink(kGameCurrentScene);
	// (an empty scene reads as no menu)
	const bool draw = !game.GetBool(kGameAutoHideInterfacesInMenu) || _videoPlaying || !scene.GetBool(kSceneIsMenu);

	if (!draw)
		return;

	for (auto it = _activeInterfaces.rbegin(); it != _activeInterfaces.rend(); ++it) {
		TGInterface *interface = *it;

		if (interface->GetRef().GetBool(kInterfaceShowAlways) || (!game.GetBool(kGameHideInterfaces) && !_videoPlaying))
			interface->Draw();
	}
}

// One frame.
void TMasterControl::Draw(bool lock) {
	if (lock)
		g_loadingScreenLock.Enter();

	wxPoint savedScrollPos;

	if (_earthquakeActive) {
		TPaintControl *scene = _sceneControl->GetScene();

		savedScrollPos = scene->GetScrollPos();

		if (_earthquakeTimer.GetTime() > _earthquakeJitterInterval) {
			_earthquakeOffsetX = (_earthquakeAmount != 0) ? std::rand() % (_earthquakeAmount * 2) - _earthquakeAmount : 0;
			_earthquakeOffsetY = (_earthquakeAmount != 0) ? std::rand() % (_earthquakeAmount * 2) - _earthquakeAmount : 0;
			_earthquakeTimer.SetTime();
		}

		scene->SetScrollPos(wxPoint{savedScrollPos.x - _earthquakeOffsetX, savedScrollPos.y - _earthquakeOffsetY});
	}

	matricesActive = true;

	if (lock)
		graphics->BeforeDrawScene(true, 0);

	for (size_t i = 0; i < luaDrawBeforeScene.size(); i++)
		LuaDoString(luaDrawBeforeScene[i], luaDrawBeforeScene[i]);

	_sceneControl->Draw();

	for (size_t i = 0; i < luaDrawAfterScene.size(); i++)
		LuaDoString(luaDrawAfterScene[i], luaDrawAfterScene[i]);

	if (!drawLua.empty()) {
		// (engine 4.2.5's graphics.setDrawFunc: the original loads and runs the text with no error handler and leaves a
		// failure's message on the stack; here the stack is put back)
		int top = lua_gettop(L);

		if (luaL_loadstring(L, drawLua.c_str()) == 0)
			lua_pcall(L, 0, LUA_MULTRET, 0);
		lua_settop(L, top);
	}

	TVisObjRef game = _visionaire->GetGame();
	const int shaderExclude = game.GetInt(kGameShaderExclude);

	if (shaderExclude == 1) {
		graphics->AfterDrawScene(false, true);
		graphics->BeforeDrawScene(false, 0);
		matricesActive = false;
		DrawInterfaces();
	} else {
		DrawInterfaces();

		if (shaderExclude == 2) {
			graphics->AfterDrawScene(false, true);
			graphics->BeforeDrawScene(false, 0);
			matricesActive = false;
		}
	}

	bool cursorDrawn = false;

	if (_sceneControl->GetScene()->IsActive() && !DisplayTexts()) {
		SetCurrent();

		const int actionTextMode = game.GetInt(kGameDrawActionText);

		if (!DisplayDialog() && actionTextMode != 0 && _cursorControl->IsActive()) {
			TVisObjRef font = _visionaire->GetGame().GetLink(kGameActionTextFont);

			_fontManager->SetCurrentFont(font);
			_cursorControl->Draw();

			wxString text = static_cast<TGameControl *>(g_pGameControl)->GetObjectManager()->GetActionText();
			wxPoint size;
			wxPoint position;

			_fontManager->GetTextDimension(text, size);

			if (actionTextMode == 1) {
				// next to the cursor, but inside the window
				position = _cursorControl->GetPositionNextToCursor();

				if (position.x + size.x > _windowWidth)
					position.x = _windowWidth - size.x;

				if (position.y + size.y > _windowHeight)
					position.y = _windowHeight - size.y;
			} else if (actionTextMode == 2) {
				// in the middle of the rectangle of the game, at its top
				const wxRect &rect = *_visionaire->GetGame().GetRect(kGameActionTextRect);

				position.x = rect.GetLeft() + rect.GetWidth() / 2 - size.x / 2;
				position.y = rect.GetTop();
			}

			_fontManager->PrintText(text, TextAlignmentEnum::kLeft, position, 1.0f, nullptr);
			cursorDrawn = true;
		}
	}

	for (size_t i = 0; i < luaDrawAfterInterfaces.size(); i++)
		LuaDoString(luaDrawAfterInterfaces[i], luaDrawAfterInterfaces[i]);

	if (shaderExclude == 3) {
		graphics->AfterDrawScene(false, true);
		graphics->BeforeDrawScene(false, 0);
		matricesActive = false;
	}

	if (!cursorDrawn) {
		SetCurrent();

		if (_cursorControl->IsActive())
			_cursorControl->Draw();
	}

	matricesActive = false;

	// The layer of a color over everything of the game that the action FadeOverlay sets: a box of the size of
	// the window, its visibility (a percent) as the alpha.
	const int overlay = _visionaire->GetGame().GetInt(kGameOverlayVisibility);

	if (overlay != 0) {
		const unsigned int color = static_cast<unsigned int>(_visionaire->GetGame().GetInt(kGameOverlayColor));

		graphics->DrawBox(wxRect{0, 0, graphics->GetWidth(), graphics->GetHeight()}, color, overlay * 0.01f);
	}

	DisplayInSceneConsole();

	if (lock) {
		graphics->AfterDrawScene(false, shaderExclude == 0);
		graphics->SetDirectToScreen();
		DisplayConsole();
		debugger.EndArea(ProfileArea::kValue3, -1);
		graphics->Swap();
	} else {
		graphics->SetDirectToScreen();
		DisplayConsole();
	}

	if (_earthquakeActive)
		_sceneControl->GetScene()->SetScrollPos(savedScrollPos);

	if (lock) {
		lastFrameEnd = SDL_GetTicks();
		g_loadingScreenLock.Leave();
	}
}

// The scroll of the scene towards the edge of the window that the mouse is near
// (kGameCursorHorizontalScrollDistance/VerticalScrollDistance pixels from it).
void TMasterControl::ScrollUpdate() {
	if (_quitGame)
		return;

	TVisObjRef game = _visionaire->GetGame();

	_smoothScrolling = game.GetBool(kGameSmoothScrolling);
	_isScrolling = false;

	TPaintControl *scene = _sceneControl->GetScene();

	if (scene->IsScrollable()) {
		const int worktopWidth = scene->GetWorktopWidth();
		const int worktopHeight = scene->GetWorktopHeight();
		const FloatPoint scroll = scene->GetFloatScrollPos();
		const int distanceX = game.GetInt(kGameCursorHorizontalScrollDistance);
		const int distanceY = game.GetInt(kGameCursorVerticalScrollDistance);
		const bool smooth = _smoothScrolling;

		if (distanceX >= _mousePos.x || _mousePos.x >= _windowWidth - distanceX || distanceY >= _mousePos.y ||
		    _mousePos.y >= _windowHeight - distanceY)
			_isScrolling = true;

		float step = 1.0f;

		if (_scrollTimer.GetTime() <= 500)
			step = (float)_scrollTimer.GetTime() * _timingValueSeconds;

		const double start = startspeed;
		const double rest = 1.0 - start;

		if (_mousePos.x >= _windowWidth - distanceX && (float)worktopWidth > (float)_windowWidth + scroll.x) {
			xspeed = (float)(rest * xspeed + start);

			if (!smooth)
				xspeed = 1.0f;

			scene->AdjustWindowHorizontal(xspeed * step + scroll.x);
		} else if (distanceX >= _mousePos.x && scroll.x > 0.0f) {
			xspeed = (float)(rest * xspeed - start);

			if (!smooth)
				xspeed = -1.0f;

			scene->AdjustWindowHorizontal(xspeed * step + scroll.x);
		} else {
			xspeed = (float)(0.0 * start + (double)xspeed * rest);

			if (!smooth)
				xspeed = 0.0f;
			else if (xspeed > 0.0f)
				scene->AdjustWindowHorizontal(xspeed * step + scroll.x);
		}

		if (_mousePos.y >= _windowHeight - distanceY && (float)worktopHeight > (float)_windowHeight + scroll.y) {
			if (smooth)
				yspeed = (float)((double)yspeed * rest + start);
			else
				yspeed = 1.0f;

			scene->AdjustWindowVertical(yspeed * step + scroll.y);
		} else if (distanceY >= _mousePos.y && scroll.y > 0.0f) {
			if (smooth)
				yspeed = (float)((double)yspeed * rest - start);
			else
				yspeed = -1.0f;

			scene->AdjustWindowVertical(scroll.y + yspeed * step);
		} else {
			const double decay = start * 0.0;

			yspeed = (float)((double)yspeed * rest + decay);

			if (!smooth)
				xspeed = 0.0f;

			if (yspeed > 0.0f)
				yspeed = (float)((double)yspeed * rest + decay);
		}
	}

	_scrollTimer.SetTime();
}

// Starts a movie. It is played by the main loop (VideoFrame(), once for each frame while IsVideoPlaying()).
int TMasterControl::PlayAVI(const wxFileName &file, bool skippable, HandleSoundsEnum handleSounds) {
	if (!_moviesEnabled)
		return 0;

	if (!file.IsOk())
		return 0;

	_movie.Initialize(false);
	graphics->AfterDrawScene(true, false);
	_sceneControl->Draw();
	DrawInterfaces();
	SetCurrent();

	TVisObjRef game = _visionaire->GetGame();
	TVisObjRef subtitleFont = game.GetLink(kGameVideoSubtitleFont);

	if (subtitleFont.IsEmpty())
		subtitleFont = _visionaire->GetGame().GetLink(kGameActionTextFont);

	TMovieSettings settings;

	settings.subtitlePosition = *game.GetPoint(kGameVideoSubtitlePosition);
	settings.subtitleLanguage = game.GetStr(kGameVideoSubtitleLanguage);
	settings.audioLanguage = game.GetStr(kGameVideoAudioLanguage);

	switch (static_cast<int>(handleSounds)) {
	case 2:
		break;

	case 3:
		_soundManager->CleanUp();
		break;

	default:
		if (static_cast<unsigned int>(handleSounds) <= 1)
			_soundManager->PauseAll();

		break;
	}

	bool encrypted = game.GetBool(kGameVideosEncrypted);

	settings.videoResolution = *game.GetPoint(kGameWindowResolution);

	// the picture of the pause screen (the file is the game's own; a game without one has no name for it)
	wxFileName pauseFile = game.GetPath(kGameVideoPauseScreen);

	if (!pauseFile.GetName().IsEmpty()) {
		_pauseScreen = new TPictureIO();

		pauseFile.NormalizePath();
		_pauseScreen->LoadPicture(pauseFile, TPictureIO::eLoadSetting::Normal);
	}

	bool showBlackScreenAfter = game.GetBool(kGameShowBlackScreenAfterVideo);

	settings.skippable = skippable;
	settings.pauseScreen = _pauseScreen;
	settings.fontManager = _fontManager;
	settings.fontId = PackVisId(subtitleFont.GetId());
	settings.soundManager = _soundManager;

	bool started = _movie.PlayCutScene(file, settings, encrypted, showBlackScreenAfter);

	_movie._drawFunction = [this] { DrawInterfaces(); };
	_movie._eventFunction = [this](void *event) { MovieEvent(event); };
	_videoPlaying = true;
	_handleSounds = static_cast<int>(handleSounds);
	return started ? 1 : 0;
}

bool TMasterControl::IsVideoPlaying() const {
	return _videoPlaying;
}

// One frame of the movie. When it is over the pause screen is let go, and the sounds that were paused go on
// (only when they were paused, 1).
bool TMasterControl::VideoFrame() {
	if (_movie.OneFrame())
		return true;

	_videoPlaying = false;
	delete _pauseScreen;
	_pauseScreen = nullptr;

	if (_handleSounds == 1)
		_soundManager->ContinueAll();

	return false;
}

// Only while a movie plays.
void TMasterControl::MoviePause() {
	if (_videoPlaying)
		_movie.Pause();
}

void TMasterControl::MovieResume() {
	if (_videoPlaying)
		_movie.Resume();
}

void TMasterControl::SkipMovie() {
	if (_videoPlaying)
		_movie.Finish();
}

// An event of the mouse, a touch screen or a controller while a movie plays.
void TMasterControl::MovieEvent(void *sdlEvent) {
	SDL_Event *event = static_cast<SDL_Event *>(sdlEvent);
	TGameControl *control = static_cast<TGameControl *>(g_pGameControl);

	switch (event->type) {
	case SDL_CONTROLLERDEVICEREMOVED: {
		unsigned short id = static_cast<unsigned short>(event->cdevice.which);

		control->HandleKeyEvent(TKeyboardMessageEnum::kControllerRemoved, wxString(), 0, id);
		control->GetGameController()->RemoveGameController(event->cdevice.which);
		return;
	}

	case SDL_CONTROLLERDEVICEREMAPPED:
		control->HandleKeyEvent(TKeyboardMessageEnum::kControllerRemapped, wxString(), 0,
		                        static_cast<unsigned short>(event->cdevice.which));
		return;

	case SDL_CONTROLLERDEVICEADDED: {
		int index = control->GetGameController()->AddGameController(event->cdevice.which);

		control->HandleKeyEvent(TKeyboardMessageEnum::kControllerAdded, wxString(), 0, static_cast<unsigned short>(index));
		return;
	}

	default:
		break;
	}

	lua_getglobal(L, "movieEvent");

	bool exists = lua_type(L, -1) == LUA_TFUNCTION;

	lua_settop(L, -2);

	if (!exists)
		return;

	const char *name = "";

	switch (event->type) {
	case SDL_CONTROLLERBUTTONDOWN:
		name = "controllerDown";
		break;

	case SDL_CONTROLLERBUTTONUP:
		name = "controllerUp";
		break;

	case SDL_MOUSEBUTTONDOWN:
		name = "mouseDown";
		break;

	case SDL_MOUSEBUTTONUP:
		name = "mouseUp";
		break;

	case SDL_FINGERDOWN:
		name = "touchDown";
		break;

	case SDL_FINGERUP:
		name = "touchUp";
		break;

	default:
		break;
	}

	// (the game's script answers every name that it is given with an event of its own and pushes it: a mouse that moves, a window that
	// changes, which have no name, would make it fail each time, so they are not given to it)
	if (name[0] == 0)
		return;

	TArgument nameArgument;
	TArgument secondArgument;
	TArgument thirdArgument;

	nameArgument.Set(wxString(name));

	if (event->type == SDL_MOUSEBUTTONDOWN || event->type == SDL_MOUSEBUTTONUP) {
		wxPoint position;

		position.x = event->button.x;
		position.y = event->button.y;
		secondArgument.Set(position);
	} else if (event->type == SDL_FINGERDOWN || event->type == SDL_FINGERUP) {
		wxPoint position;

		position.x = static_cast<int>(event->tfinger.x);
		position.y = static_cast<int>(event->tfinger.y);
		secondArgument.Set(position);
	} else {
		secondArgument.Set(static_cast<TGameControl *>(this)->ConvertControllerButtonToSymKey(event->cbutton));
	}

	std::vector<TArgument *> arguments;
	std::vector<TArgument *> results;

	arguments.push_back(&nameArgument);
	arguments.push_back(&secondArgument);

	if (event->type == SDL_CONTROLLERBUTTONDOWN || event->type == SDL_CONTROLLERBUTTONUP) {
		thirdArgument.Set(static_cast<int>(event->cbutton.which));
		arguments.push_back(&thirdArgument);
	}

	LuaExecuteFunction(std::string("movieEvent"), arguments, results);
}

bool TMasterControl::UnregisterEngineEventHandler(const wxString &name) {
	for (size_t i = 0; i < _engineEventHandlerNames.size(); ++i) {
		wxString converted;
		toUTF(&converted, _engineEventHandlerNames[i].c_str());
		if (converted.ToStdWstring() == name.ToStdWstring()) {
			_engineEventHandlerNames.erase(_engineEventHandlerNames.begin() + static_cast<long>(i));
			return true;
		}
	}
	return false;
}

bool TMasterControl::UnregisterKeyboardEventHandler(const wxString &name) {
	for (size_t i = 0; i < _keyboardEventHandlers.size(); ++i) {
		if (_keyboardEventHandlers[i].name.ToStdWstring() == name.ToStdWstring()) {
			_keyboardEventHandlers.erase(_keyboardEventHandlers.begin() + static_cast<long>(i));
			return true;
		}
	}
	return false;
}

bool TMasterControl::UnregisterMouseEventHandler(const wxString &name) {
	for (size_t i = 0; i < _mouseEventHandlers.size(); ++i) {
		if (_mouseEventHandlers[i].name.ToStdWstring() == name.ToStdWstring()) {
			_mouseEventHandlers.erase(_mouseEventHandlers.begin() + static_cast<long>(i));
			return true;
		}
	}
	return false;
}

void TMasterControl::RegisterEngineEventHandler(const wxString &name) {
	for (const std::string &existing : _engineEventHandlerNames) {
		wxString converted;
		toUTF(&converted, existing.c_str());
		if (converted.ToStdWstring() == name.ToStdWstring())
			return;
	}
	_engineEventHandlerNames.push_back(std::string(static_cast<const char *>(name.mb_str())));
}

void TMasterControl::RegisterMouseEventHandler(const wxString &name, const std::vector<int> &filter) {
	for (const auto &handler : _mouseEventHandlers) {
		if (handler.name.ToStdWstring() == name.ToStdWstring())
			return;
	}
	TMouseEventHandler entry;
	entry.name = name;
	entry.mouseButtonFilter.assign(filter.begin(), filter.end());
	_mouseEventHandlers.push_back(std::move(entry));
}

void TMasterControl::RegisterKeyboardEventHandler(const wxString &name) {
	for (const auto &handler : _keyboardEventHandlers) {
		if (handler.name.ToStdWstring() == name.ToStdWstring())
			return;
	}
	_keyboardEventHandlers.push_back(TKeyboardEventHandler{name});
}

// The functions registered for the mouse whose list of messages has this one (a handler without a list is never
// called) are called with the message and the position ("MouseMoveHandler").
void TMasterControl::ProcessMessage(TMouseMessageEnum msg, const wxPoint &pos) {
	for (size_t i = 0; i < _mouseEventHandlers.size(); i++) {
		const TMouseEventHandler &handler = _mouseEventHandlers[i];

		if (std::find(handler.mouseButtonFilter.begin(), handler.mouseButtonFilter.end(), static_cast<unsigned int>(msg)) ==
		        handler.mouseButtonFilter.end())
			continue;

		TArgument msgArg;
		msgArg.Set(static_cast<int>(msg));
		TArgument posArg;
		posArg.Set(pos);

		std::vector<TArgument *> arguments = {&msgArg, &posArg};
		std::vector<TArgument *> results;

		LuaDebugName("MouseMoveHandler");
		LuaExecuteFunction(std::string(handler.name.mb_str()), arguments, results);
	}

	// then the game itself: the position is the mouse's, and the message is a move (1), a hold (6) or one of the
	// clicks and wheel turns (2, 4, 5, 9, 11, 12, 13); the others (the button going down ...) are for the scripts only
	_mousePos = pos;

	const unsigned int number = static_cast<unsigned int>(msg);

	if (number <= 0xD) {
		const unsigned int mask = 1u << number;

		if (mask & 0x3A34)
			HandleMouseUp(pos, msg);
		else if (mask & 0x40)
			HandleMouseHolding(pos);
		else if (mask & 0x2)
			HandleMouseMove(pos, false);
	}
}

// The same with the two numbers and the integer of the event (the wheel and the like) after the position
// ("MouseEventHandler").
void TMasterControl::ProcessMessage(TMouseMessageEnum msg, const wxPoint &pos, float a, float b, int c) {
	for (size_t i = 0; i < _mouseEventHandlers.size(); i++) {
		const TMouseEventHandler &handler = _mouseEventHandlers[i];

		if (std::find(handler.mouseButtonFilter.begin(), handler.mouseButtonFilter.end(), static_cast<unsigned int>(msg)) ==
		        handler.mouseButtonFilter.end())
			continue;

		TArgument msgArg;
		msgArg.Set(static_cast<int>(msg));
		TArgument posArg;
		posArg.Set(pos);
		TArgument aArg;
		aArg.Set(static_cast<double>(a));
		TArgument bArg;
		bArg.Set(static_cast<double>(b));
		TArgument cArg;
		cArg.Set(c);

		std::vector<TArgument *> arguments = {&msgArg, &posArg, &aArg, &bArg, &cArg};
		std::vector<TArgument *> results;

		LuaDebugName("MouseEventHandler");
		LuaExecuteFunction(std::string(handler.name.mb_str()), arguments, results);
	}
}

void TMasterControl::GetWindowSize(int *width, int *height) const {
	*width = _windowWidth;
	*height = _windowHeight;
}

const wxPoint &TMasterControl::GetMousePos() const {
	return _mousePos;
}

bool TMasterControl::IsScrolling() const {
	return _isScrolling;
}

void TMasterControl::StartEarthquake(int amount, int jitterInterval) {
	_earthquakeActive = true;
	_earthquakeAmount = amount;
	_earthquakeJitterInterval = jitterInterval <= 0 ? 1 : jitterInterval;
	int range = amount * 2;
	_earthquakeOffsetX = range ? (std::rand() % range - amount) : 0;
	_earthquakeOffsetY = range ? (std::rand() % range - amount) : 0;
	_earthquakeTimer.SetTime();
}

void TMasterControl::StopEarthquake() {
	_earthquakeActive = false;
}

void TMasterControl::Signal(const TSignalData &signal, TSignalData &result) {
	result = TSignalData{};
	switch (signal.type) {
	case kSignalGameEvent:
		Update();
		return;
	case kSignalDrawInterfaces:
		DrawInterfaces();
		return;
	case kSignalDraw:
		Draw(false);
		return;
	case kSignalLoadingProgress:
		if (_loadingControl) {
			_loadingControl->UpdateStatus(signal.loadingCurrent, signal.loadingTotal);
			graphics->BeforeDrawScene(true, 0);
			_loadingControl->Draw();
			graphics->AfterDrawScene(true, true);
		}
		return;
	default:
		x_assert(false, "false", "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/control/masterControl.cpp",
		         118);
		return;
	}
}

} // End of namespace Visionnaire
