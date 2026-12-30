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
#include "common/debug.h"
#include "common/events.h"
#include "common/system.h"
#include "common/translation.h"
#include "engines/util.h"
#include "graphics/framelimiter.h"
#ifdef USE_OPENGL_SHADERS
#include "graphics/opengl/context.h"
#endif

#include "visionnaire/baselib/composed_file.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/baselib/t_standard_paths.h"
#include "visionnaire/baselib/t_temp_file.h"
#include "visionnaire/console.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/detection.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/mmedialib/t_movie.h"
#include "visionnaire/statics.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/visionnaire.h"
#include "visionnaire/vscommon/scripting/command.h"
#include "visionnaire/vsplayer/actions/tg_action.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/control/master_control.h"
#include "visionnaire/vsplayer/main/app_functions.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/managed/t_managed_object.h"
#include "visionnaire/vsplayer/managed/tm_savegame.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vsplayer/tg_text.h"
#include "visionnaire/vstables/tt_action.h"
#include "visionnaire/vstables/tt_text.h"

namespace Visionnaire {

VisionnaireEngine *g_engine;
EngineVersion g_engineVersion = EngineVersion::k501d2019;

// The engine has no global objects with constructors: what the files and classes keep is made here.
static void initStatics() {
	initBinaryProjectReaderStatics();
	TComposedFile::initStatics();
	TComposedFileManager::initStatics();
	TStandardPaths::initStatics();
	TTempFile::initStatics();
	initTXmlNamesStatics();
	TVisionaire::initStatics();
	initXmlProjectReaderStatics();
	initFreetypeFontStatics();
	initParticleHadukenStatics();
	TPictureIO::initStatics();
	initShaderStatics();
	TMovie::initStatics();
	initDiagnosticsStatics();
	initEventHandlerStatics();
	initArgumentStatics();
	TCommand::initStatics();
	initCommandStatics();
	initIdStatics();
	initVisLuaStatics();
	initVisionaireObjectLuaStatics();
	TGAction::initStatics();
	TGAnimation::initStatics();
	TGameControl::initStatics();
	initGameControlStatics();
	TGText::initStatics();
	initAppFunctionsStatics();
	initAppGlobalsStatics();
	TManagedObject::initStatics();
	TMSavegame::initStatics();
	TGCharacter::initStatics();
	TGScene::initStatics();
	initTgWaySystemStatics();
	TTAction::initStatics();
	TTText::initStatics();
}

static void deinitStatics() {
	TTText::deinitStatics();
	TTAction::deinitStatics();
	deinitTgWaySystemStatics();
	TGScene::deinitStatics();
	TGCharacter::deinitStatics();
	TMSavegame::deinitStatics();
	TManagedObject::deinitStatics();
	deinitAppGlobalsStatics();
	deinitAppFunctionsStatics();
	TGText::deinitStatics();
	deinitGameControlStatics();
	TGameControl::deinitStatics();
	TGAnimation::deinitStatics();
	TGAction::deinitStatics();
	deinitVisionaireObjectLuaStatics();
	deinitVisLuaStatics();
	deinitIdStatics();
	deinitCommandStatics();
	TCommand::deinitStatics();
	deinitArgumentStatics();
	deinitEventHandlerStatics();
	deinitDiagnosticsStatics();
	TMovie::deinitStatics();
	deinitShaderStatics();
	TPictureIO::deinitStatics();
	deinitParticleHadukenStatics();
	deinitFreetypeFontStatics();
	deinitXmlProjectReaderStatics();
	TVisionaire::deinitStatics();
	deinitTXmlNamesStatics();
	TTempFile::deinitStatics();
	TStandardPaths::deinitStatics();
	TComposedFileManager::deinitStatics();
	TComposedFile::deinitStatics();
	deinitBinaryProjectReaderStatics();
}

VisionnaireEngine::VisionnaireEngine(OSystem *syst, const VisionnaireGameDescription *gameDesc) : Engine(syst),
	_gameDescription(gameDesc), _randomSource("Visionnaire") {
	g_engine = this;
	g_engineVersion = gameDesc->engineVersion;
	initStatics();
	*passw = wxString(gameDesc->archivePassword);
}

VisionnaireEngine::~VisionnaireEngine() {
	wxDeleteTempFiles();
	delete _picture;
	delete _screen;
	deinitStatics();
}

uint32 VisionnaireEngine::getFeatures() const {
	return _gameDescription->desc.flags;
}

const char *VisionnaireEngine::getMainArchive() const {
	return _gameDescription->desc.filesDescriptions[0].fileName;
}

Common::String VisionnaireEngine::getGameId() const {
	return _gameDescription->desc.gameId;
}

void VisionnaireEngine::initializePath(const Common::FSNode &gamePath) {
	Engine::initializePath(gamePath);
	SearchMan.addSubDirectoryMatching(gamePath, "data/noarch/game", 0, 4);
}

void VisionnaireEngine::initScreen(int width, int height) {
	const Graphics::PixelFormat format = Graphics::PixelFormat::createFormatRGBA32();

	delete _screen;
	_screen = nullptr;

#ifdef USE_OPENGL_SHADERS
	if (_openGL) {
		initGraphics3d(width, height);

		if (OpenGLContext.framebufferObjectSupported)
			return;

		_openGL = false;
	}
#endif

	initGraphics(width, height, &format);
	_screen = new Graphics::Screen();
}

void VisionnaireEngine::showFrame(const Graphics::ManagedSurface &frame) {
	if (_screen->w != frame.w || _screen->h != frame.h)
		initScreen(frame.w, frame.h);

	_screen->simpleBlitFrom(frame);
	_screen->update();
}

void VisionnaireEngine::showPicture(TPictureMEM *picture) {
	delete _picture;
	_picture = picture;
}

void VisionnaireEngine::drawPicture() {
	const int kBackground = 64;
	const int width = _picture->GetMemWidth();
	const int height = _picture->GetMemHeight();

	Graphics::ManagedSurface surface(MAX(width, 640), MAX(height, 480), Graphics::PixelFormat::createFormatRGBA32());

	surface.clear(surface.format.RGBToColor(kBackground, kBackground, kBackground));

	const int left = (surface.w - width) / 2;
	const int top = (surface.h - height) / 2;

	// The colours are already multiplied by the alpha
	for (int y = 0; y < height; y++) {
		const char *pixel = _picture->GetLine(y);

		for (int x = 0; x < width; x++, pixel += 4) {
			byte r, g, b, a = 255;

			_picture->GetPixel(pixel, r, g, b, a);

			const int back = kBackground * (255 - a) / 255;

			surface.setPixel(left + x, top + y, surface.format.RGBToColor(r + back, g + back, b + back));
		}
	}

	graphics->ShowSurface(surface);
}

bool VisionnaireEngine::handleEvents() {
	const bool showing = _picture || _console->isShowing();
	Common::Event event;

	while (g_system->getEventManager()->pollEvent(event)) {
		if (!showing) {
			HandleEvent(event);
		} else if (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_LBUTTONDOWN) {
			// Back to the game
			showPicture(nullptr);
			_console->clearFrame();
		}
	}

	return !shouldQuit() && !g_pGameControl->GetQuitGame();
}

void VisionnaireEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	EnginePause(pause);
}

bool VisionnaireEngine::canLoadGameStateCurrently(Common::U32String *) {
	return g_pGameControl && static_cast<TGameControl *>(g_pGameControl)->CanLoadSlot();
}

bool VisionnaireEngine::canSaveGameStateCurrently(Common::U32String *) {
	return g_pGameControl && static_cast<TGameControl *>(g_pGameControl)->CanSaveSlot();
}

Common::Error VisionnaireEngine::loadGameState(int slot) {
	const bool loaded = g_pGameControl && static_cast<TGameControl *>(g_pGameControl)->LoadSlot(slot);

	return loaded ? Common::kNoError : Common::kReadingFailed;
}

Common::Error VisionnaireEngine::saveGameState(int slot, const Common::String &desc, bool) {
	const wxString name(desc.decode(Common::kUtf8));
	const bool saved = g_pGameControl && static_cast<TGameControl *>(g_pGameControl)->SaveSlot(slot, name);

	return saved ? Common::kNoError : Common::kWritingFailed;
}

Common::Error VisionnaireEngine::run() {
#ifdef USE_OPENGL_SHADERS
	// (renderer=software in the settings keeps the software renderer)
	_openGL = g_system->hasFeature(OSystem::kFeatureShadersForGame) &&
		ConfMan.get("renderer") != "software";
#endif
	initScreen(640, 480);
	syncSoundSettings();

	// Set the engine's debugger console
	_console = new Console();
	setDebugger(_console);

	// 1 warnings, 2 information, 3 everything
	wxLog::SetLogLevel(CLIP(gDebugLevel + 1, 1, 3));

	// (a save chosen in the launcher is loaded in place of the intro)
	const int saveSlot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	const bool started = Init(getMainArchive(), saveSlot < 0);

	if (started && saveSlot >= 0 && loadGameState(saveSlot).getCode() != Common::kNoError)
		warning("Could not load the save in slot %d", saveSlot);

	if (started) {
		// (without vsync: it does not wait for a frame in which nothing changes)
		Graphics::FrameLimiter limiter(g_system, 60, false);

		while (handleEvents()) {
			limiter.delayBeforeSwap();

			if (_picture)
				drawPicture();
			else if (!_console->drawFrame())
				ShowFrame();

			limiter.startFrame();
		}
	}

	_console->clearFrame();
	CleanUp();

	return started || shouldQuit() ? Common::Error(Common::kNoError) :
		Common::Error(Common::kUnknownError, _s("The game could not be loaded"));
}

} // End of namespace Visionnaire
