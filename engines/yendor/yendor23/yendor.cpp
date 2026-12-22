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

#include "common/scummsys.h"
#include "common/config-manager.h"
#include "common/debug-channels.h"
#include "common/events.h"
#include "common/file.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/paletteman.h"
#include "yendor/detection.h"
#include "yendor/console.h"
#include "yendor/yendor23/yendor.h"
#include "yendor/yendor23/views/views.h"

namespace Yendor {
namespace Yendor23 {

YendorEngine *g_engine;

YendorEngine::YendorEngine(OSystem *syst, const YendorGameDescription *gameDesc) :
	Engine(syst), Events("Yendor"), _gameDescription(gameDesc) {
	g_engine = this;
}

YendorEngine::~YendorEngine() {
	Gfx::pictureFileClose(_picturesFile);
	_picturesFile = nullptr;
}

uint32 YendorEngine::getFeatures() const {
	return _gameDescription->desc.flags;
}

Common::String YendorEngine::getGameId() const {
	return _gameDescription->desc.gameId;
}

Common::Error YendorEngine::run() {
	// Initialize 320x200 paletted graphics mode
	initGraphics(320, 200);

	initialize();

	// Set up the view list and run the game
	Views views;
	addView("View1");
	runGame();
	(void)views;		// Suppress any warnings of unused local

	return Common::kNoError;
}

void YendorEngine::initialize() {
	// Set the engine's debugger console
	setDebugger(new Console());

	{
		Common::File f;
		if (!f.open("world.dat"))
			error("Could not open world.dat");
		_worldDat.resize(f.size());
		f.read(&_worldDat[0], f.size());
	}

	_picturesFile = Gfx::pictureFileOpen("pictures.vga", _gameDescription->gameType);
	if (!_picturesFile)
		error("Could not open pictures.vga");
}

Common::Error YendorEngine::syncGame(Common::Serializer &s) {
	// The Serializer has methods isLoading() and isSaving()
	// if you need to specific steps; for example setting
	// an array size after reading it's length, whereas
	// for saving it would write the existing array's length
	int dummy = 0;
	s.syncAsUint32LE(dummy);

	return Common::kNoError;
}

} // namespace Yendor23
} // namespace Yendor
