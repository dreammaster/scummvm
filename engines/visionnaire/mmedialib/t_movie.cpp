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

#include "common/algorithm.h"
#include "common/util.h"

#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/mmedialib/t_movie.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/stubs/sdl_stub.h"
#include "visionnaire/vsplayer/main/app_globals.h"

namespace Visionnaire {

Std::vector<TMovie *> *TMovie::s_openMovies = nullptr;

TMovie::TMovie() {
	s_openMovies->push_back(this);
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

// TODO: the headers of the Matroska movies in containers are encrypted (`encrypted`), and are to be decrypted in memory
bool TMovie::PlayCutScene(const wxFileName &file, const TMovieSettings &settings, bool /*encrypted*/, bool showBlackScreenAfter) {
	if (!_player)
		return false;

	_blackScreenAfter = showBlackScreenAfter;

	TMovieSettings movieSettings = settings;

	if (settings.soundManager)
		movieSettings.volume = MIN(settings.soundManager->GetMovieVolume(), settings.soundManager->GetGlobalVolume());

	wxFileName normalized = file;
	wxFileName container;

	normalized.NormalizePath();
	_path = TComposedFileManager::GetComposedMovieFileName(normalized, container) ? container.GetFullPath() : normalized.GetFullPath();
	_file = file;
	return _player->Open(_path, movieSettings);
}

bool TMovie::OneFrame() {
	if (!_player)
		return false;

	if (_player->Frame())
		return true;

	Finish();
	return false;
}

void TMovie::HandleEvent(SDL_Event &event) {
	if (!_player)
		return;

	if (event.type == SDL_KEYDOWN || event.type == SDL_MOUSEBUTTONUP)
		_player->Skip();

	if (_eventFunction)
		(*_eventFunction)(&event);
}

void TMovie::Finish() {
	auto it = Common::find(s_openMovies->begin(), s_openMovies->end(), this);

	if (it != s_openMovies->end())
		s_openMovies->erase(it);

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

void TMovie::EnginePause(bool pause) {
	if (_player)
		_player->EnginePause(pause);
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

void TMovie::initStatics() {
	TMovie::s_openMovies = new Std::vector<TMovie *>();
}

void TMovie::deinitStatics() {
	delete TMovie::s_openMovies;
	TMovie::s_openMovies = nullptr;
}

} // End of namespace Visionnaire
