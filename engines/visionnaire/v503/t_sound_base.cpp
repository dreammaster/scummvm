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

#include "visionnaire/v503/t_sound_base.h"

#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {
namespace V503 {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/mmedialib/soundBase.cpp";

TSoundBase::TSoundBase() {
}

TSoundBase::~TSoundBase() {
}

// The sounds of a muted engine play with the volume 0.
void TSoundBase::Mute(bool mute) {
	wxCriticalSectionLocker locker(_lock);

	_muted = mute;

	for (TSoundItem *item : _items) {
		if (mute)
			item->ResetVolume();
		else
			item->UpdateVolume();
	}
}

// The paused sounds of the kind go on (a sound that is stopped does not).
void TSoundBase::Continue(TSoundTypeEnum type) {
	wxCriticalSectionLocker locker(_lock);

	for (TSoundItem *item : _items) {
		if (!item->_paused || item->_type != type)
			continue;

		item->_paused = false;

		if (item->_stopped)
			continue;

		if (_muted)
			item->ResetVolume();

		item->Play();
	}
}

void TSoundBase::Pause(TSoundTypeEnum type) {
	wxCriticalSectionLocker locker(_lock);

	for (TSoundItem *item : _items) {
		if (item->_paused || item->_type != type)
			continue;

		item->_paused = true;
		item->Pause();
	}
}

void TSoundBase::ContinueAll() {
	_busses.setPaused(false);

	wxCriticalSectionLocker locker(_lock);

	for (TSoundItem *item : _items) {
		if (!item->_paused)
			continue;

		item->_paused = false;

		if (item->_stopped)
			continue;

		if (_muted)
			item->ResetVolume();

		item->Play();
	}
}

void TSoundBase::PauseAll() {
	_busses.setPaused(true);

	wxCriticalSectionLocker locker(_lock);

	for (TSoundItem *item : _items) {
		if (item->_paused)
			continue;

		item->_paused = true;
		item->Pause();
	}
}

// All the sounds are stopped and let go; the busses stay until the mixers are read again.
void TSoundBase::CleanUp() {
	wxCriticalSectionLocker locker(_lock);

	for (auto it = _items.begin(); it != _items.end();) {
		TSoundItem *item = *it;

		item->Stop();
		it = _items.erase(it);
		delete item;
	}
}

// A sound that is kept (streamed) is only stopped and marked as such, another is let go.
void TSoundBase::Stop(const wxFileName &file) {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(file.GetFullPath());

	if (!item)
		return;

	if (item->_streamed) {
		item->Stop();
		item->_stopped = true;
		return;
	}

	for (auto it = _items.begin(); it != _items.end(); ++it) {
		if (*it == item) {
			item->Stop();
			_items.erase(it);
			delete item;
			return;
		}
	}
}

bool TSoundBase::Stop(int id) {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	if (!item)
		return false;

	if (item->_streamed) {
		item->Stop();
		item->_stopped = true;
		return true;
	}

	for (auto it = _items.begin(); it != _items.end(); ++it) {
		if (*it == item) {
			item->Stop();
			_items.erase(it);
			delete item;
			break;
		}
	}

	return true;
}

// A sound that plays is paused, a paused one goes on (with the volume 0 when the sounds are muted).
bool TSoundBase::TogglePause(int id) {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	if (!item)
		return false;

	if (item->_paused) {
		item->_paused = false;

		if (_muted)
			item->ResetVolume();

		item->Play();
	} else {
		item->_paused = true;
		item->Pause();
	}

	return true;
}

// The id of the sound of the file when it plays, else -1.
int TSoundBase::GetExistingSoundID(const wxFileName &file) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(file.GetFullPath());

	if (item && item->IsPlaying())
		return item->_id;

	return -1;
}

// The file of the sound with the id when it plays or is paused.
wxString TSoundBase::GetExistingSoundFromID(int id) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	if (item && (item->IsPlaying() || item->_paused))
		return item->_name;

	return wxString();
}

void TSoundBase::SetStats(const wxFileName &file, int volume, int balance, TSoundTypeEnum type, bool loop,
                          int offset) {
	wxCriticalSectionLocker locker(_lock);

	SetStats(GetSoundItem(file.GetFullPath()), volume, balance, type, loop, offset);
}

// (the engine is asked also when there is no such sound)
bool TSoundBase::SetStats(int id, int volume, int balance, TSoundTypeEnum type, bool loop, int offset) {
	wxCriticalSectionLocker locker(_lock);

	return SetStats(GetSoundItem(id), volume, balance, type, loop, offset);
}

// A sound that is neither paused nor stopped.
bool TSoundBase::IsPlaying(const wxFileName &file) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(file.GetFullPath());

	return item && !item->_paused && !item->_stopped && item->IsPlaying();
}

bool TSoundBase::IsPlaying(int id) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	return item && !item->_paused && item->IsPlaying();
}

bool TSoundBase::IsPaused(int id) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	return item && item->_paused;
}

// The volume of the sound; -1 for none.
int TSoundBase::GetVolume(int id) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	return item ? item->GetVolume() : -1;
}

int TSoundBase::GetBalance(int id) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	return item ? item->GetPan() : 0;
}

int TSoundBase::GetOffset(int id) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	return item ? item->GetOffset() : -1;
}

int TSoundBase::GetDuration(int id) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	return item ? item->GetDuration() : -1;
}

float TSoundBase::GetSampleAvg(int id) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	return item ? item->GetSampleAvg() : 0.0f;
}

bool TSoundBase::IsLoop(int id) const {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(id);

	return item && item->IsLoop();
}

void TSoundBase::updateBusVolumes() {
	_busses.setVolumes(_musicVolume, _soundVolume, _speechVolume, _movieVolume, _globalVolume, _muted);
}

// The busses of a new scene.
void TSoundBase::BusActivate(TVList *busses) {
	if (_disabled)
		return;

	updateBusVolumes();
	_busses.activate(busses);
}

void TSoundBase::BusValuesUpdate() {
	updateBusVolumes();
	_busses.update();
}

void TSoundBase::LoadMixers(const TVisObjRef &game) {
	updateBusVolumes();
	_busses.loadMixers(game);
}

void TSoundBase::FadeInBus(const TVisObjRef &bus, int curve, int milliseconds) {
	if (_disabled)
		return;

	updateBusVolumes();
	_busses.fadeIn(bus, curve, milliseconds);
}

void TSoundBase::FadeOutBus(const TVisObjRef &bus, int curve, int milliseconds) {
	_busses.fadeOut(bus, curve, milliseconds);
}

// Every sound that is not fading and is not the music (the kind 0) starts a fade from its present volume
// (percent / 100) to `percent` / 100 in `milliseconds`; the volume is not changed at the end (not `keep`).
void TSoundBase::FadeAll(int milliseconds, int percent) {
	for (TSoundItem *item : _items) {
		if (item->_fading || item->_type == TSoundTypeEnum::kMusic)
			continue;

		item->_fading = true;
		item->_fadeKeep = false;
		item->_fadeElapsed = 0;
		item->_fadeDuration = milliseconds;
		item->_fadeFrom = static_cast<float>(item->GetVolume()) / 100.0f;
		item->_fadeTo = static_cast<float>(percent) / 100.0f;
	}
}

TSoundItem *TSoundBase::GetSoundItem(const wxString &file) const {
	wxString name = file;
	int mark = name.Find(wxString("#"));

	if (mark != -1)
		name = name.Mid(0, mark);

	for (TSoundItem *item : _items) {
		if (!item->_dead && !item->_stopped && name.CmpNoCase(item->_name) == 0)
			return item;
	}

	return nullptr;
}

TSoundItem *TSoundBase::GetSoundItem(int id) const {
	for (TSoundItem *item : _items) {
		if (!item->_dead && !item->_stopped && item->_id == id)
			return item;
	}

	return nullptr;
}

// A sound that is stopped (and kept) for the same file.
TSoundItem *TSoundBase::GetFreeSoundItem(const wxString &file) const {
	for (TSoundItem *item : _items) {
		if (!item->_dead && item->_stopped && file.Cmp(item->_name) == 0)
			return item;
	}

	return nullptr;
}

void TSoundBase::DeleteSoundItem(TSoundItem *item) {
	for (auto it = _items.begin(); it != _items.end(); ++it) {
		if (*it == item) {
			item->Stop();
			_items.erase(it);
			delete item;
			return;
		}
	}
}

// The lines for the console.
void TSoundBase::PrintSounds(Std::list<wxString> &lines) const {
	wxCriticalSectionLocker locker(_lock);

	if (_items.empty()) {
		lines.push_back(wxString("No Loaded Sounds"));
		return;
	}

	lines.push_back(wxString("Loaded Sounds:"));

	for (TSoundItem *item : _items) {
		if (item->_dead)
			continue;

		lines.push_back(wxString("Sound File: ") + item->_name);
		lines.push_back(wxString(Common::String::format("Volume: %ld, Balance: %ld, Paused: %s, Stopped: %s",
		              static_cast<long>(item->GetVolume()), static_cast<long>(item->GetPan()),
		              item->_paused ? "True" : "False", item->_stopped ? "True" : "False")));
		// The line has nothing but the streaming (Deponia 1's has the fade too).
		lines.push_back(wxString(Common::String::format("Streamed: %s", item->_streamed ? "True" : "False")));
		lines.push_back(wxString());
	}
}

} // End of namespace V503
} // End of namespace Visionnaire
