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

#include "visionnaire/mmedialib/t_movie.h"

#include <algorithm>

#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vsplayer/main/app_globals.h"

namespace Visionnaire {

// The key of the scrambled headers of the movies.
static const wchar_t *const kMovieKey = L"VIS4MOVPWS";

std::vector<TMovie *> TMovie::s_openMovies;

TMoviePlayer *(*g_createMoviePlayer)() = CreateMatroskaMoviePlayer;

// Without a player (a platform that sets `g_createMoviePlayer` to null) the movies cannot be shown; the movie ends at once.
TMoviePlayer *CreateMoviePlayer() {
	return g_createMoviePlayer ? g_createMoviePlayer() : nullptr;
}

TMovie::TMovie() {
	s_openMovies.push_back(this);
}

// The strings and the functions go; the player is not looked at (Finish() has let it go).
TMovie::~TMovie() {
	delete _player;
}

// The original makes the VideoState (and answers whether that worked).
bool TMovie::Initialize(bool preview) {
	delete _player;
	_player = CreateMoviePlayer();

	if (!_player)
		return false;

	if (preview)
		_preview = true;

	return true;
}

bool TMovie::PlayCutScene(const wxFileName &file, const TMovieSettings &settings, bool encrypted, bool showBlackScreenAfter) {
	if (!_player)
		return false;

	_deleteFile = false;
	_scrambleAgain = false;
	_blackScreenAfter = showBlackScreenAfter;

	TMovieSettings movieSettings = settings;

	if (settings.soundManager)
		movieSettings.volume = std::min(settings.soundManager->GetMovieVolume(), settings.soundManager->GetGlobalVolume());

	wxFileName normalized = file;

	normalized.NormalizePath();

	bool decrypted = false;

	// WORKAROUND: the movies of the 2009 release use another key and are unscrambled in memory;
	// DecryptComposedFile() would damage the file.
	const bool scrambledInFile = (g_engineVersion != EngineVersion::k2009);

	if (encrypted && scrambledInFile) {
		// the header of a movie in a container is scrambled: unscramble it for the time of the movie
		wxFileName unscrambled;

		if (TComposedFileManager::DecryptComposedFile(normalized, unscrambled, wxString(kMovieKey))) {
			_path = unscrambled.GetFullPath();
			_scrambleAgain = true;
			decrypted = true;
		}
	}

	if (!decrypted) {
		wxFileName container;

		if (TComposedFileManager::GetComposedMovieFileName(normalized, container))
			_path = container.GetFullPath();
		else
			_path = normalized.GetFullPath();
	}

	bool opened = _player->Open(_path, movieSettings);

	if (!opened && scrambledInFile) {
		// maybe the header of the movie is scrambled after all: unscrambled (for good) and tried again
		wxFileName unscrambled;

		if (TComposedFileManager::DecryptComposedFile(file, unscrambled, wxString(kMovieKey))) {
			_path = unscrambled.GetFullPath();
			opened = _player->Open(_path, movieSettings);

			if (!opened) {
				// it was not that: scrambled again
				TComposedFileManager::DecryptComposedFile(file, unscrambled, wxString(kMovieKey));
			}
		}
	}

	_file = file;
	return opened;
}

bool TMovie::OneFrame() {
	if (!_player)
		return false;

	if (_player->Frame(_eventFunction))
		return true;

	Finish();
	return false;
}

void TMovie::Finish() {
	auto it = std::find(s_openMovies.begin(), s_openMovies.end(), this);

	if (it != s_openMovies.end())
		s_openMovies.erase(it);

	if (_deleteFile)
		wxRemoveFile(_path);

	if (_scrambleAgain)
		TComposedFileManager::EncryptComposedFile(_file, wxString(kMovieKey));

	if (_player) {
		_player->Close();
		delete _player;
		_player = nullptr;
	}

	if (_blackScreenAfter) {
		wxCriticalSectionLocker lock(g_loadingScreenLock);

		graphics->AfterDrawScene(true, false);
		graphics->BeforeDrawScene(true, 1);
	}
}

// Both toggle the pause of the stream (the original asks whether it is paused first)
void TMovie::Pause() {
	if (_player)
		_player->Pause();
}

void TMovie::Resume() {
	if (_player)
		_player->Resume();
}

void TMovie::Seek(float seconds) {
	if (_player)
		_player->Seek(seconds);
}

// Not a number when there is no movie
float TMovie::GetTime() {
	return _player ? _player->GetTime() : 0.0f;
}

float TMovie::GetDuration() {
	return _player ? _player->GetDuration() : 0.0f;
}

float TMovie::GetCompletition() {
	return _player ? _player->GetCompletition() : 0.0f;
}

// 0 without a movie
int TMovie::GetWidth() {
	return _player ? _player->GetWidth() : 0;
}

int TMovie::GetHeight() {
	return _player ? _player->GetHeight() : 0;
}

void TMovie::SetBlend(int blend) {
	if (_player)
		_player->SetBlend(blend);
}

void TMovie::SetColour(const wxColour &colour) {
	if (_player)
		_player->SetColour(colour);
}

void TMovie::SetLoop(bool loop) {
	if (_player)
		_player->SetLoop(loop);
}

bool TMovie::NowaitDraw(float x, float y, float width, float height) {
	return _player ? _player->Draw(x, y, width, height) : false;
}

} // End of namespace Visionnaire
