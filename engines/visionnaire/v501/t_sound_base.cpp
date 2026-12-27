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

#include "visionnaire/v501/t_sound_base.h"

#include <algorithm>

#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {
namespace V501 {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/mmedialib/soundBase.cpp";

/** The name of a file as the sounds know it: what is before a '#'. */
static wxString soundName(const wxFileName &file) {
	wxString name = file.GetFullPath();
	int mark = name.Find(wxString(L"#"));

	if (mark != -1)
		name = name.Mid(0, mark);

	return name;
}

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
	wxCriticalSectionLocker locker(_lock);

	for (TSoundItem *item : _items) {
		if (item->_paused)
			continue;

		item->_paused = true;
		item->Pause();
	}
}

// All the sounds are stopped and let go.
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

void TSoundBase::BusActivate(TVList */*busses*/) {
	// TODO: audio busses are not implemented.
}

void TSoundBase::BusValuesUpdate() {
	// TODO: see BusActivate().
}

// The sounds that go with a fade (kOut) are stopped and let go.
void TSoundBase::removeFadeOutSounds() {
	for (auto it = _items.begin(); it != _items.end();) {
		TSoundItem *item = *it;

		if (item->_fade == TFadeEnum::kOut) {
			it = _items.erase(it);
			item->Stop();
			delete item;
		} else {
			++it;
		}
	}
}

// The new sounds of a fade (kIn) begin to play.
void TSoundBase::startNewSounds() {
	for (TSoundItem *item : _items) {
		if (item->_fade != TFadeEnum::kIn)
			continue;

		if (_muted)
			item->ResetVolume();

		item->Play();
	}
}

// The new sounds get their own volume, and the kept ones are like the others again.
void TSoundBase::clearFadeStates() {
	for (TSoundItem *item : _items) {
		if (item->_fade == TFadeEnum::kIn) {
			if (!_muted)
				item->UpdateVolume();

			item->_fade = TFadeEnum::kNone;
		} else if (item->_fade == TFadeEnum::kKeep) {
			item->_fade = TFadeEnum::kNone;
		}
	}
}

// The fade is over at once.
void TSoundBase::FinishSoundFade() {
	wxCriticalSectionLocker locker(_lock);

	if (_soundFade == 0)
		return;

	removeFadeOutSounds();

	if (_soundFade >= static_cast<int>(TFadeEnum::kOut) && _soundFade <= static_cast<int>(TFadeEnum::kToNew))
		startNewSounds();

	clearFadeStates();
	_soundFade = 0;
}

// The volumes of the sounds are scaled by the time that is gone; when the time is over (or `finish`) the fade
// ends - the new sounds begin and the old ones go, in a kInAndOut fade the old ones go first and the fade of the
// new ones begins then.
void TSoundBase::UpdateSoundFade(bool finish) {
	wxCriticalSectionLocker locker(_lock);

	if (_soundFade == 0)
		return;

	float elapsed = static_cast<float>(_timer.GetTime());

	if (_fadeDuration > elapsed && !finish) {
		if (_muted)
			return;

		for (TSoundItem *item : _items) {
			if (item->_fade == TFadeEnum::kOut) {
				if (_soundFade >= static_cast<int>(TFadeEnum::kOut) && _soundFade <= static_cast<int>(TFadeEnum::kToNew))
					item->ScaleVolume(1.0f - elapsed / _fadeDuration);
			} else if (item->_fade == TFadeEnum::kIn) {
				if (_soundFade == static_cast<int>(TFadeEnum::kToNew) || _soundFade == static_cast<int>(TFadeEnum::kIn))
					item->ScaleVolume(elapsed / _fadeDuration);
			}
		}

		return;
	}

	removeFadeOutSounds();

	if (_soundFade == static_cast<int>(TFadeEnum::kInAndOut)) {
		startNewSounds();
		_soundFade = static_cast<int>(TFadeEnum::kIn);
		_timer.SetTime();
		return;
	}

	if (_soundFade == static_cast<int>(TFadeEnum::kOut))
		startNewSounds();

	clearFadeStates();
	_soundFade = 0;
}

// The sounds that are there are marked to go when `markExisting`; the new ones play at once in a fade that takes
// the old ones out and brings them in at the same time (kToNew), or in kIn, or when there is no fade.
void TSoundBase::StartSoundFade(TFadeEnum fade, int milliseconds, bool markExisting) {
	wxCriticalSectionLocker locker(_lock);

	x_assert(_soundFade == 0, "m_eSoundFade == eFadeNo", kSourceFile, 0x1DB);
	_soundFade = static_cast<int>(fade);
	_fadeDuration = (fade == TFadeEnum::kInAndOut) ? static_cast<float>(milliseconds >> 1) : static_cast<float>(milliseconds);

	if (markExisting) {
		for (TSoundItem *item : _items) {
			if (item->_fade == TFadeEnum::kNone)
				item->_fade = TFadeEnum::kOut;
		}
	}

	if (fade == TFadeEnum::kNone || fade == TFadeEnum::kIn)
		removeFadeOutSounds();

	if (fade == TFadeEnum::kToNew || fade == TFadeEnum::kIn || fade == TFadeEnum::kNone)
		startNewSounds();

	if (fade != TFadeEnum::kNone) {
		_timer.SetTime();
		return;
	}

	clearFadeStates();
	_soundFade = 0;
	_timer.SetTime();
}

void TSoundBase::StartFadeInSounds() {
	startNewSounds();
}

void TSoundBase::StopFadeOutSounds() {
	removeFadeOutSounds();
}

void TSoundBase::FinishFadeIn() {
	clearFadeStates();
	_soundFade = 0;
}

// The sound of the file fades out in the next fade.
void TSoundBase::FadeOut(const wxFileName &file) {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(file.GetFullPath());

	if (item && item->_fade == TFadeEnum::kNone)
		item->_fade = TFadeEnum::kOut;
}

// The sound of the file is not touched by the fade.
void TSoundBase::Keep(const wxFileName &file) {
	wxCriticalSectionLocker locker(_lock);
	TSoundItem *item = GetSoundItem(file.GetFullPath());

	if (item)
		item->_fade = TFadeEnum::kKeep;
}

TSoundItem *TSoundBase::GetSoundItem(const wxString &file) const {
	wxString name = file;
	int mark = name.Find(wxString(L"#"));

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

wxString TSoundBase::GetFadeTypeAsString(TFadeEnum fade) const {
	switch (fade) {
	case TFadeEnum::kNone:
		return wxString(L"No Fade");
	case TFadeEnum::kIn:
		return wxString(L"Fade In");
	case TFadeEnum::kOut:
		return wxString(L"Fade Out");
	case TFadeEnum::kInAndOut:
		return wxString(L"Fade InAndOut");
	case TFadeEnum::kToNew:
		return wxString(L"Fade To New");
	case TFadeEnum::kKeep:
		return wxString(L"Keep");
	}

	return wxString();
}

// The lines for the console.
void TSoundBase::PrintSounds(std::list<wxString> &lines) const {
	wxCriticalSectionLocker locker(_lock);

	if (_items.empty()) {
		lines.push_back(wxString(L"No Loaded Sounds"));
		return;
	}

	if (_soundFade != 0) {
		lines.push_back(wxString(L"Current Sound Fade: ") + GetFadeTypeAsString(static_cast<TFadeEnum>(_soundFade)));
		lines.push_back(wxString());
	}

	lines.push_back(wxString(L"Loaded Sounds:"));

	for (TSoundItem *item : _items) {
		if (item->_dead)
			continue;

		wchar_t text[512];

		lines.push_back(wxString(L"Sound File: ") + item->_name);
		std::swprintf(text, sizeof(text) / sizeof(text[0]), L"Volume: %ld, Balance: %ld, Paused: %ls, Stopped: %ls",
		              static_cast<long>(item->GetVolume()), static_cast<long>(item->GetPan()),
		              item->_paused ? L"True" : L"False", item->_stopped ? L"True" : L"False");
		lines.push_back(wxString(text));
		std::swprintf(text, sizeof(text) / sizeof(text[0]), L"Streamed: %ls, Sound Fade: %ls",
		              item->_streamed ? L"True" : L"False", GetFadeTypeAsString(item->_fade).wc_str());
		lines.push_back(wxString(text));
		lines.push_back(wxString());
	}
}

} // End of namespace V501
} // End of namespace Visionnaire
