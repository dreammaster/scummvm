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

#include "common/config-manager.h"
#include "common/system.h"
#include "common/util.h"

#include "visionnaire/baselib/composed_file.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/baselib/t_standard_paths.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/graphics_backend.h"
#include "visionnaire/graphicslib/preloaded_pic_manager.h"
#include "visionnaire/graphicslib/shader.h"
#include "visionnaire/graphicslib/sub_sys.h"
#include "visionnaire/graphicslib/sub_sys.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vscommon/c_font.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vscommon/scripting/command.h"
#include "visionnaire/vsplayer/actions/tg_action.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/control/th_game_control.h"
#include "visionnaire/vsplayer/main/app_functions.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/managed/tm_savegame.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vsplayer/tg_text.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/tt_text.h"

namespace Visionnaire {

// The volumes that the game itself sets; ScummVM's own are applied to them by the mixer
static const char *const kVolumeKeys[] = {
	"game_music_volume", "game_sound_volume", "game_speech_volume", "game_movie_volume", "game_global_volume"
};

static TTimer *leftClickStarted = nullptr;
static TTimer *lastClicked = nullptr;

static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

static void saveVolumes(const TSoundManager &sound) {
	const int volumes[] = {
		sound.GetMusicVolume(), sound.GetSoundVolume(), sound.GetSpeechVolume(), sound.GetMovieVolume(), sound.GetGlobalVolume()
	};

	bool changed = false;

	for (int i = 0; i < ARRAYSIZE(volumes); i++) {
		if (volumes[i] != ConfMan.getInt(kVolumeKeys[i])) {
			ConfMan.setInt(kVolumeKeys[i], volumes[i]);
			changed = true;
		}
	}

	if (changed)
		ConfMan.flushToDisk();
}

/** Works out where the game is drawn, and fits the aspect ratio. */
static void windowResized() {
	const wxPoint *resolution = gameControl()->GetVisionaire()->GetGame().GetPoint(kGameWindowResolution);

	renderSize.Set(resolution->x, resolution->y);
	graphics->CalculateDisplayedArea(renderSize, renderSize, &g_displayedArea);
	gameControl()->UpdateAspectRatio();
}

bool Init(const char *archive, bool playIntro) {
	TComposedFile::onRetryLoad = [] { TPictureIO::RetryFailedPicturesLoad(); };

	THGameControl *control = new THGameControl();

	g_pGameControl = control;
	TVisionaire::SetVisPlayerMode(true);

	wxString file(archive);
	wxString warning;

	if (!control->PreLoad(file, warning, true)) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("Loading game from file '%s' failed!", archive);

		return false;
	}

	TVisObjRef game = control->GetVisionaire()->GetGame();

	TStandardPaths::InitGameAndCompanyName(game.GetStr(kGameCompanyName), game.GetStr(kGameGameName), wxFileName(file).GetName());
	TMSavegame::InitSaveGamePath();

	const wxPoint *resolution = game.GetPoint(kGameWindowResolution);

	renderSize.Set(resolution->x, resolution->y);

	TGraphicsStartup startup;

	startup.picBufferSize = game.GetInt(kGamePicBufferSize);
	startup.preloadPicThreads = game.GetInt(kGamePreloadPicThreads);
	startup.preloadedPicBufferSize = game.GetInt(kGamePreloadedPicBufferSize);
	startup.nearestNeighbor = game.GetBool(kGameNearestNeighborInterpolation);
	startup.gameResolution = renderSize;
	startup.windowSize = renderSize;

	if (!CreateGraphicsBackend(startup) || !graphics->InitGraphics(renderSize, renderSize, &g_displayedArea))
		return false;

	int volumes[ARRAYSIZE(kVolumeKeys)];

	for (int i = 0; i < ARRAYSIZE(kVolumeKeys); i++) {
		ConfMan.registerDefault(kVolumeKeys[i], 100);
		volumes[i] = CLIP(ConfMan.getInt(kVolumeKeys[i]), 0, 100);
	}

	control->GetSoundManager()->SetVolume(volumes[0], volumes[1], volumes[2], volumes[3], volumes[4]);

	InitPlayerCommands(control->GetVisionaire(), wxString(standardPaths->GetConfigDir()), standardPaths->GetResourcesDir(true),
	                   wxString(standardPaths->GetLogFileDir()));

	GameMinDownTime = game.GetInt(kGameHoldTime);
	graphics->GetPreloadedPicManager()->Pause();

	// (without a language the game starts in its standard one)
	if (!control->LoadAndInitGame(file, warning, wxString(), true))
		return false;

	graphics->GetPreloadedPicManager()->Continue();
	control->RegisterEventHandler();
	if (playIntro)
		control->PlayAVI(game.GetPath(kGameIntro), game.GetBool(kGameFullScreenIntro), HandleSoundsEnum::kStop);
	control->InitAfterLoadingScreen();
	control->ExecuteStartingAction();
	return true;
}

void CleanUp() {
	TVisionaireGame *visionaire = nullptr;

	if (g_pGameControl) {
		if (const TSoundManager *sound = g_pGameControl->GetSoundManager())
			saveVolumes(*sound);

		visionaire = gameControl()->GetVisionaire();
		delete g_pGameControl;
		g_pGameControl = nullptr;
	}

	ClosePlayerCommands();
	TGAction::CleanUp();
	TGScene::ClearActionAreas();
	delete visionaire;

	// (the shaders are OpenGL's: before the screen goes)
	for (TShader *shader : *shader_list)
		delete shader;
	shader_list->clear();
	delete g_subSys;
	g_subSys = nullptr;

	if (graphics) {
		graphics->ClearCache();
		delete graphics;
		graphics = nullptr;
	}

	TVisionaire::CleanUp();
	TComposedFileManager::CleanUp();

	// What the scripts and the settings of the game have set
	TGAnimation::RegisterEventHandlerAnimStarted(wxString());
	TGAnimation::RegisterEventHandlerAnimStopped(wxString());
	TGText::RegisterEventHandlerTextStarted(wxString());
	TGText::RegisterEventHandlerTextStopped(wxString());
	TGText::RegisterHookFunctionSetTextPosition(wxString());
	TGText::RegisterHookFunctionRender(wxString());
	TGText::RegisterHookFunctionText(wxString());
	TGCharacter::RegisterHookFunctionGetCharacterAnimationIndex(wxString());
	TGCharacter::RegisterHookFunctionCalcWay(wxString());
	TGScene::LuaLightmapCallback->clear();
	TManagedObject::HookFunctionRender->clear();
	TTText::ResetLanguage();
	TMSavegame::ClearSaveGamePath();
	TStandardPaths::InitGameAndCompanyName(wxString(), wxString(), wxString());
	TPictureIO::s_pPaintControl = nullptr;
	shader_renderpasses->clear();
	shader_buffers = 0;
	shader_transition = -1;
	defaultShader = 0;
	resetGlobals();
}

// ---------------------------------------------------------------------------------------------------------
// Events

/** What a mouse button going down or up makes (the left one with the control key is a right one). */
static void mouseButton(const SDL_MouseButtonEvent &event, bool down) {
	switch (event.button) {
	case 1:
		if (g_system->getEventManager()->getModifierState() & Common::KBD_CTRL) {
			eMouseMessage = down ? 8 : 9;
		} else if (down) {
			bLeftButtonPressed = 1;
			leftClickStarted->SetTime();
			eMouseMessage = 3;
		} else {
			bLeftButtonPressed = 0;
			eMouseMessage = 4;

			if (leftClickStarted->GetTime() < GameMinDownTime) {
				// a short click; two within 449 ms are a double click
				if (lastClicked->GetTime() <= 449)
					eMouseMessage = 2;

				lastClicked->SetTime();
			} else {
				eMouseMessage = 5;
			}
		}

		break;
	case 3:
		eMouseMessage = down ? 8 : 9;
		break;
	case 2:
		eMouseMessage = down ? 10 : 11;
		break;
	default:
		break;
	}
}

static void mouseMoved(const Common::Point &position) {
	const int x = CLIP<int>(position.x - g_displayedArea.x, 0, g_displayedArea.width - 1);
	const int y = CLIP<int>(position.y - g_displayedArea.y, 0, g_displayedArea.height - 1);

	mousePos.x = x * renderSize.width / g_displayedArea.width;
	mousePos.y = y * renderSize.height / g_displayedArea.height;
}

static void handleSDLEvent(const SDL_Event &event) {
	switch (event.type) {
	case SDL_WINDOWEVENT:
		if (event.window.event == SDL_WINDOWEVENT_RESIZED || event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
			windowResized();
		break;
	case SDL_KEYDOWN:
		gameControl()->HandleKeyEvent(TKeyboardMessageEnum::kKeyDown, wxString(), event.key.keysym.sym, event.key.keysym.mod);
		break;
	case SDL_KEYUP:
		gameControl()->HandleKeyEvent(TKeyboardMessageEnum::kKeyUp, wxString(), event.key.keysym.sym, event.key.keysym.mod);
		break;
	case SDL_MOUSEMOTION:
		mouseMoved(Common::Point(event.motion.x, event.motion.y));
		break;
	case SDL_MOUSEBUTTONDOWN:
		mouseButton(event.button, true);
		break;
	case SDL_MOUSEBUTTONUP:
		mouseButton(event.button, false);
		break;
	case SDL_MOUSEWHEEL:
		if (windowFocused) {
			if (event.wheel.y > 0)
				eMouseMessage = 12;
			else if (event.wheel.y != 0)
				eMouseMessage = 13;
		}
		break;
	case SDL_CONTROLLERAXISMOTION:
		if (event.caxis.axis <= 5)
			gameControl()->HandleControllerAxis(static_cast<SDL_GameControllerAxis>(event.caxis.axis), event.caxis.value, event.caxis.which);
		break;
	case SDL_CONTROLLERBUTTONDOWN:
		gameControl()->HandleControllerButtonHit(event.cbutton, event.cbutton.which);
		break;
	case SDL_CONTROLLERBUTTONUP:
		gameControl()->HandleControllerButtonRelease(event.cbutton, event.cbutton.which);
		break;
	default:
		break;
	}
}

static void handleKey(const Common::KeyState &key, bool down) {
	SDL_Event event;

	memset(&event, 0, sizeof(event));
	event.type = down ? SDL_KEYDOWN : SDL_KEYUP;
	event.key.keysym.sym = getSDLKey(key.keycode);
	event.key.keysym.mod = getSDLModifiers(key.flags);
	handleSDLEvent(event);

	// SDL sends what was typed as an event of its own
	if (down && key.ascii >= 32 && key.ascii < 256 && key.ascii != 127 && !(key.flags & (Common::KBD_CTRL | Common::KBD_ALT)))
		gameControl()->HandleKeyEvent(TKeyboardMessageEnum::kText, wxString(Common::U32String((Common::u32char_type_t)key.ascii)), 0, 0);
}

static void handleMouse(const Common::Event &source, Uint32 type, int button) {
	SDL_Event event;

	memset(&event, 0, sizeof(event));
	event.type = type;
	event.button.button = static_cast<Uint8>(button);
	mouseMoved(source.mouse);
	handleSDLEvent(event);
}

static void handleWheel(int direction) {
	SDL_Event event;

	memset(&event, 0, sizeof(event));
	event.type = SDL_MOUSEWHEEL;
	event.wheel.y = direction;
	handleSDLEvent(event);
}

/** While a movie plays, only the movie (and its script) is given keys and clicks. */
static void handleMovieEvent(const Common::Event &source) {
	SDL_Event event;
	int button = 0;
	bool down = false;

	memset(&event, 0, sizeof(event));

	switch (source.type) {
	case Common::EVENT_KEYDOWN:
		event.type = SDL_KEYDOWN;
		break;
	case Common::EVENT_LBUTTONDOWN:
		down = true;
		// fall through
	case Common::EVENT_LBUTTONUP:
		button = 1;
		break;
	case Common::EVENT_MBUTTONDOWN:
		down = true;
		// fall through
	case Common::EVENT_MBUTTONUP:
		button = 2;
		break;
	case Common::EVENT_RBUTTONDOWN:
		down = true;
		// fall through
	case Common::EVENT_RBUTTONUP:
		button = 3;
		break;
	default:
		return;
	}

	if (button) {
		event.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
		event.button.button = static_cast<Uint8>(button);
		event.button.x = source.mouse.x;
		event.button.y = source.mouse.y;
	}

	g_pGameControl->MovieInput(event);
}

void EnginePause(bool pause) {
	if (g_pGameControl)
		g_pGameControl->MovieEnginePause(pause);
}

void HandleEvent(const Common::Event &event) {
	// Nothing is done before the game runs
	if (!g_pGameControl)
		return;

	if (g_pGameControl->IsVideoPlaying()) {
		handleMovieEvent(event);
		return;
	}

	switch (event.type) {
	case Common::EVENT_KEYDOWN:
		handleKey(event.kbd, true);
		break;
	case Common::EVENT_KEYUP:
		handleKey(event.kbd, false);
		break;
	case Common::EVENT_MOUSEMOVE:
		mouseMoved(event.mouse);
		break;
	case Common::EVENT_LBUTTONDOWN:
		handleMouse(event, SDL_MOUSEBUTTONDOWN, 1);
		break;
	case Common::EVENT_LBUTTONUP:
		handleMouse(event, SDL_MOUSEBUTTONUP, 1);
		break;
	case Common::EVENT_MBUTTONDOWN:
		handleMouse(event, SDL_MOUSEBUTTONDOWN, 2);
		break;
	case Common::EVENT_MBUTTONUP:
		handleMouse(event, SDL_MOUSEBUTTONUP, 2);
		break;
	case Common::EVENT_RBUTTONDOWN:
		handleMouse(event, SDL_MOUSEBUTTONDOWN, 3);
		break;
	case Common::EVENT_RBUTTONUP:
		handleMouse(event, SDL_MOUSEBUTTONUP, 3);
		break;
	case Common::EVENT_WHEELUP:
		handleWheel(1);
		break;
	case Common::EVENT_WHEELDOWN:
		handleWheel(-1);
		break;
	case Common::EVENT_FOCUS_GAINED:
		windowFocused = true;
		g_pGameControl->GetSoundManager()->ContinueAll();
		break;
	case Common::EVENT_FOCUS_LOST:
		if (CanLoseFocus) {
			windowFocused = false;
			g_pGameControl->GetSoundManager()->PauseAll();
		}
		break;
	default:
		break;
	}
}

// ---------------------------------------------------------------------------------------------------------
// The main loop

/** Walks the character the way the stick of a controller points. */
static void walkByController() {
	int x = charmovex;
	int y = charmovey;

	if (x == 0 && y == 0 && !stopped_char)
		return;

	const double length = sqrt(static_cast<double>(y) * y + static_cast<double>(x) * x) / 100.0;

	x = (length != 0.0) ? static_cast<int>(charmovex / length) : 0;
	y = (length != 0.0) ? static_cast<int>(charmovey / length) : 0;
	charmovex = x;
	charmovey = y;
	stopped_char = 0;

	TGCharacter *character = gameControl()->GetCurrentCharacter();
	TVisObjRef reference = character->GetRef();
	const wxPoint position = *reference.GetPoint(kCharacterPosition);
	const int speed = reference.GetLink(kCharacterCurrentOutfit).GetInt(kOutfitCharacterSpeed);
	const float size = reference.GetFloat(kCharacterSize);
	wxPoint destination;

	destination.x = static_cast<int>(position.x + speed * x * size * 0.02 / 30.0 / 100.0);
	destination.y = static_cast<int>(position.y + speed * y * size * 0.02 / 30.0 / 100.0);
	character->SetHarmonizeWalk(true);
	character->SetFreeDestination(destination, false, true, true);
}

void ShowFrame() {
	TMasterControl *control = g_pGameControl;

	for (TCFont *font : control->GetFontManager()->GetFonts())
		font->CheckFreetypeFont();

	if (control->IsVideoPlaying()) {
		control->VideoFrame();
		return;
	}

	while (!pushedEvents->empty())
		handleSDLEvent(pushedEvents->pop());

	// The mouse is moved by a controller, but stays in the picture.
	mousePos.x = CLIP(mousePos.x + movex, 0, renderSize.width);
	mousePos.y = CLIP(mousePos.y + movey, 0, renderSize.height);

	// The character is not walked by a controller while a cutscene runs
	if (gameControl()->GetGameSystem()->GetGame().GetLink(kGameCutsceneAction).IsEmpty())
		walkByController();

	control->ProcessMessage(TMouseMessageEnum::kMove, mousePos);

	if (bLeftButtonPressed && leftClickStarted->GetTime() >= GameMinDownTime) {
		// the button is held: a long click begins
		control->ProcessMessage(TMouseMessageEnum::kLeftHold, mousePos);
		bLeftButtonPressed = 0;
	}

	if (control->GetClearMessage()) {
		eMouseMessage = 0;
	} else if (eMouseMessage != 0) {
		control->ProcessMessage(static_cast<TMouseMessageEnum>(eMouseMessage), mousePos);
		eMouseMessage = 0;
	}

	if (windowFocused)
		control->Update();

	control->Draw(true);
	control->GetSoundManager()->BusValuesUpdate();
}

void initAppFunctionsStatics() {
	lastClicked = new TTimer();
	leftClickStarted = new TTimer();
}

void deinitAppFunctionsStatics() {
	delete leftClickStarted;
	leftClickStarted = nullptr;
	delete lastClicked;
	lastClicked = nullptr;
}

} // End of namespace Visionnaire
