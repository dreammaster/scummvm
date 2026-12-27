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

// The player: finds the game in the given folder and runs it.
#include "visionnaire/player.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

#include "visionnaire/vsplayer/main/app_functions.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/stubs/sdl_stub.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/baselib/composed_file.h"
#include "visionnaire/detection.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/vsplayer/control/master_control.h"
#include "visionnaire/vsplayer/control/game_controller.h"

namespace Visionnaire {

static int runPlayer(int argc, char **argv) {
	if (VSPlayerWindow != nullptr) {
		CleanUp(false);
	}

	TComposedFile::onRetryLoad = [] { TPictureIO::RetryFailedPicturesLoad(); };

	wxInitialize();

	// Default log file: "<LogFileDir>/messages.log".
	{
		wxFileName fn(standardPaths.GetLogFileDir() + L"/messages.log");
		g_logfile = fn;
	}
	LogFile = std::fopen(static_cast<const char *>(g_logfile.GetFullPath().mb_str()), "w");
	wxLog::SetVerbose(true);
	wxLog::SetActiveTarget(new wxLogStderr(LogFile));

	wxCmdLineParser cmdLineParser;
	if (!ParseCommandLine(argc, argv, cmdLineParser)) {
		return -1;
	}

	if (argc > 1) {
		wxString value;
		if (cmdLineParser.Found(wxString(L"lf"), &value)) {
			// -lf <path>: caller-specified log file overrides the default.
			wxFileName fn(value.ToStdWstring());
			g_logfile = fn;
			LogFile = std::fopen(static_cast<const char *>(g_logfile.GetFullPath().mb_str()), "w");
			wxLog::SetVerbose(true);
			wxLog::SetActiveTarget(new wxLogStderr(LogFile));
		}
	}

	// Both the "-l" and "no -l" paths converge here in the original.
	wxLog::SetVerbose(true);
	wxLog::SetActiveTarget(new wxLogStderr(LogFile));
	if (argc > 0) {
		strAppName = wxConvertMB2WX(argv[0]);
	}

	VSPlayerWindow = nullptr;
	VSPlayerContext = nullptr;

	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0) {
		if (wxLog::loglevel >= 0) {
			wxLog::logexpanded(L"Unable to open SDL: %s", SDL_GetError());
		}
		ShowMessageBox(wxString(L"SDL "), wxString(L"Couldn't init SDL. App will quit now."));
		return -1;
	}

	SDL_ShowCursor(SDL_DISABLE);
	SDL_EventState(SDL_TEXTINPUT, SDL_ENABLE);
	std::atexit(SDL_Quit);

	if (!Init(strAppName, surfaceSize, renderSize, argc, argv, cmdLineParser)) {
		if (wxLog::loglevel >= 0) {
			wxLog::logexpanded(L"Init failed, could not load game");
		}
		ShowMessageBox(wxString(L"Init failed"),
		               wxString(L"Init failed, could not load game.\n"
		                        L"There is no game file or the game file is corrupted.\n"
		                        L"For more info view messages.log."));
		CleanUp(false);
		return -1;
	}

	AppStatus = 1;
	byte_11F8B02 = 1;
	byte_11F8B01 = 1;
	eMouseMessage = 0;
	isProgramLooping = 1;

	std::wstring gcdbPath = standardPaths.GetConfigDir() + L"gamecontrollerdb.txt";
	if (wxFile::Exists(wxString(gcdbPath))) {
		SDL_RWops *rw = SDL_RWFromFile(static_cast<const char *>(wxString(gcdbPath).mb_str()), "rb");
		SDL_GameControllerAddMappingsFromRW(rw, 1);
		if (wxLog::loglevel > 1) {
			wxLog::logexpanded(L"Added Controller mappings from File %s", gcdbPath.c_str());
		}
	}

	for (int i = 0; i < SDL_NumJoysticks(); ++i) {
		g_pGameControl->GetGameController()->AddGameController(i);
	}

	while (isProgramLooping) {
		ShowFrame(nullptr);
	}

	return 0;
}

int runGame(const std::string &programName, const std::string &path) {
	DetectedGame game;

	if (!detectGame(path, game)) {
		std::fprintf(stderr, "No known game was found in '%s'\n", path.c_str());
		ShowMessageBox(wxString(L"Game not found"), wxString(L"No known game was found in the folder."));
		return 1;
	}

	std::printf("%s (%s)\n", game.name, game.file->gameId);

	g_engineVersion = game.file->version;
	passw = wxString(game.file->password);

	// the engine reads the game's files (config.ini, the volumes of the archives) from the directory it runs in
	std::error_code error;

	std::filesystem::current_path(game.directory, error);

	if (error) {
		std::fprintf(stderr, "Cannot change to the directory '%s'\n", game.directory.c_str());
		return 1;
	}

	std::string program = programName;
	std::string file = game.file->fileName;
	std::string windowed = "-w";
	char *arguments[4] = {&program[0], &file[0], nullptr, nullptr};
	int count = 2;

	// (the games' config.ini ask for the full screen; this is for testing in a window)
	if (std::getenv("VISIONNAIRE_WINDOWED")) {
		arguments[1] = &windowed[0];
		arguments[2] = &file[0];
		count = 3;
	}

	return runPlayer(count, arguments);
}

} // End of namespace Visionnaire
