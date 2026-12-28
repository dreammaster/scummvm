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

#ifndef VISIONNAIRE_H
#define VISIONNAIRE_H

#include "common/scummsys.h"
#include "common/system.h"
#include "common/error.h"
#include "common/fs.h"
#include "common/hash-str.h"
#include "common/random.h"
#include "common/serializer.h"
#include "common/util.h"
#include "engines/engine.h"
#include "engines/savestate.h"
#include "graphics/screen.h"

#include "visionnaire/detection.h"

namespace Visionnaire {

class Console;
class TPictureMEM;

class VisionnaireEngine : public Engine {
private:
	const VisionnaireGameDescription *_gameDescription;
	Common::RandomSource _randomSource;
	TPictureMEM *_picture = nullptr;
	Console *_console = nullptr;

	void drawPicture();
protected:
	// Engine APIs
	Common::Error run() override;
	void initializePath(const Common::FSNode &gamePath) override;
public:
	Graphics::Screen *_screen = nullptr;
public:
	VisionnaireEngine(OSystem *syst, const VisionnaireGameDescription *gameDesc);
	~VisionnaireEngine() override;

	uint32 getFeatures() const;

	/**
	 * Returns the game Id
	 */
	Common::String getGameId() const;

	/**
	 * Returns the file name of the archive with the project
	 */
	const char *getMainArchive() const;

	EngineVersion getEngineVersion() const {
		return _gameDescription->engineVersion;
	}

	/**
	 * Returns the password that the game's archives are encrypted with
	 */
	const char *getArchivePassword() const {
		return _gameDescription->archivePassword;
	}

	/**
	 * Sets the size of the screen
	 */
	void initScreen(int width, int height);

	/**
	 * Shows a frame that the graphics have drawn
	 */
	void showFrame(const Graphics::ManagedSurface &frame);

	/**
	 * Shows a picture on its own screen from the next frame on (for the debugger), and deletes it afterwards
	 */
	void showPicture(TPictureMEM *picture);

	/**
	 * Gets a random number
	 */
	uint32 getRandomNumber(uint maxNum) {
		return _randomSource.getRandomNumber(maxNum);
	}

	bool hasFeature(EngineFeature f) const override {
		return
		    (f == kSupportsLoadingDuringRuntime) ||
		    (f == kSupportsSavingDuringRuntime) ||
		    (f == kSupportsReturnToLauncher);
	};

	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override {
		return true;
	}
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override {
		return true;
	}

	/**
	 * Uses a serializer to allow implementing savegame
	 * loading and saving using a single method
	 */
	Common::Error syncGame(Common::Serializer &s);

	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override {
		Common::Serializer s(nullptr, stream);
		return syncGame(s);
	}
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override {
		Common::Serializer s(stream, nullptr);
		return syncGame(s);
	}
};

extern VisionnaireEngine *g_engine;
#define SHOULD_QUIT ::Visionnaire::g_engine->shouldQuit()

} // End of namespace Visionnaire

#endif // VISIONNAIRE_H
