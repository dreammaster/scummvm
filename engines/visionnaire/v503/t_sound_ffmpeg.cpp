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

#include "visionnaire/v503/t_sound_ffmpeg.h"

#include <algorithm>
#include <cmath>

#include "visionnaire/soundengine/audioMixer.h"
#include "visionnaire/soundengine/sdlAudio.h"
#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {
namespace V503 {

static int s_uniqueId = 0;

// The factor of the whole engine (the global volume / 100): the listener's gain of the original.
static float s_listenerGain = 1.0f;

// The gain a sound has: its volume as a percent / 100, the factor of its bus and the factor of its fade now, and the listener's.
static float gainOf(const TFFMPEGSoundItem &item) {
	return item._percent * 0.01f * item._busFactor * item._scale * s_listenerGain;
}

// 100 * 10^(dB / 20): the volume in decibels as a percent.
static float percentOf(float decibels) {
	return static_cast<float>(std::pow(10.0, decibels / 20.0) * 100.0);
}

TFFMPEGSoundItem::~TFFMPEGSoundItem() {
	if (_stream) {
		_stream->Stop();
		delete _stream;
		_stream = nullptr;
	}
}

// The sound plays, from where it is.
void TFFMPEGSoundItem::Play() {
	if (_stream)
		_stream->Play();
}

void TFFMPEGSoundItem::Stop() {
	if (_stream)
		_stream->Stop();
}

// The gain is the volume, the factor of the bus and the factor of the fade.
void TFFMPEGSoundItem::UpdateVolume() {
	if (_stream)
		_stream->SetGain(gainOf(*this));
}

void TFFMPEGSoundItem::ResetVolume() {
	if (_stream)
		_stream->SetGain(0.0f);
}

// The factor of the fade is kept.
void TFFMPEGSoundItem::ScaleVolume(float factor) {
	_scale = factor;
	UpdateVolume();
}

// The volume as a percent.
int TFFMPEGSoundItem::GetVolume() const {
	return static_cast<int>(_percent);
}

int TFFMPEGSoundItem::GetPan() const {
	return static_cast<int>(_pan);
}

bool TFFMPEGSoundItem::IsPlaying() const {
	return _stream && _stream->IsPlaying();
}

int TFFMPEGSoundItem::GetOffset() const {
	return _stream ? _stream->GetOffset() : -1;
}

int TFFMPEGSoundItem::GetDuration() const {
	return _stream ? _stream->GetDuration() : -1;
}

float TFFMPEGSoundItem::GetSampleAvg() const {
	return _stream ? _stream->GetSampleAverage() : 0.0f;
}

bool TFFMPEGSoundItem::IsLoop() const {
	return _stream && _stream->IsLoop();
}

void TFFMPEGSoundItem::Pause() {
	if (_stream)
		_stream->Pause();
}

// The volumes of the movies and of all are taken from the engine; the thread of the engine that calls Update()
// is the business of the program.
TSoundFFMPEG::TSoundFFMPEG() {
	_movieBase = _movieVolume;
	_globalBase = _globalVolume;
	_adjustedMovieVolume = static_cast<float>(_movieVolume * _movieBase / 100);
	_adjustedGlobalVolume = static_cast<float>(_globalVolume * _globalBase / 100);

#ifdef USE_REAL_SDL
	soundengine::OpenSdlAudio();
#endif
}

TSoundFFMPEG::~TSoundFFMPEG() {
	CleanUp();
}

int TSoundFFMPEG::GetNextUniqueId() {
	return s_uniqueId++;
}

float TSoundFFMPEG::ConvertVolume(int volume) const {
	return static_cast<float>(volume);
}

float TSoundFFMPEG::ConvertBalance(int balance) const {
	return static_cast<float>(balance) / 100.0f;
}

// There is a sound device when the backend says so.
bool TSoundFFMPEG::IsSoundSystemReady() const {
#ifdef USE_REAL_SDL
	return soundengine::IsSdlAudioOpen();
#else
	return false;
#endif
}

// (CreateStream() is in t_sound_streams.cpp.)

void TSoundFFMPEG::ApplyListenerVolume(float /*volume*/) {
}

// The factor of the bus of a kind of sound: the general volume of the kind / 100.
float TSoundFFMPEG::busFactorOf(TSoundTypeEnum type) const {
	switch (type) {
	case TSoundTypeEnum::kMusic:
		return static_cast<float>(_musicVolume) / 100.0f;
	case TSoundTypeEnum::kSound:
	case TSoundTypeEnum::kSound2:
		return static_cast<float>(_soundVolume) / 100.0f;
	case TSoundTypeEnum::kSpeech:
		return static_cast<float>(_speechVolume) / 100.0f;
	default:
		return 1.0f;
	}
}

// The file is a sound of the engine under its name (without what follows a '#'); a `streamed` sound that was
// stopped for the same file is used again.
int TSoundFFMPEG::PlaySound(const wxFileName &file, const TVisObjRef &/*bus*/, int volume, int balance, bool loop, bool streamed,
                            int fadeInMs, TSoundTypeEnum type, int offset) {
	wxString name = file.GetFullPath();
	int mark = name.Find(wxString(L"#"));

	if (mark != -1)
		name = name.Mid(0, mark);

	TFFMPEGSoundItem *item = nullptr;

	{
		wxCriticalSectionLocker locker(_lock);

		if (streamed)
			item = static_cast<TFFMPEGSoundItem *>(GetFreeSoundItem(name));
	}

	bool isNew = (item == nullptr);

	if (isNew)
		item = new TFFMPEGSoundItem();

	item->_paused = false;
	item->_stopped = false;
	item->_dead = false;
	item->_fading = false;
	item->_streamed = streamed;
	item->_name = name;
	item->_decibels = static_cast<float>(volume);
	item->_percent = percentOf(static_cast<float>(volume));
	item->_busFactor = busFactorOf(type);
	item->_offset = offset;
	item->_type = type;
	item->_pan = static_cast<float>(balance) / 100.0f;

	if (isNew) {
		item->_id = GetNextUniqueId();
		item->_stream = CreateStream(file, loop);
	}

	if (!item->_stream) {
		if (wxLog::loglevel >= 0) {
			wxLog::logexpanded(L"Failed to open soundfile '%s'. Audio format is probably not supported or file is corrupt.",
			                   item->_name.wc_str());
		}

		if (isNew)
			delete item;

		return -1;
	}

	SetStats(item, static_cast<int>(item->_decibels), balance, type, loop, offset);

	if (fadeInMs > 0) {
		item->_fadeKeep = false;
		item->_fadeElapsed = 0;
		item->_fading = true;
		item->_fadeDuration = fadeInMs;
		item->_fadeFrom = 0.0f;
		item->_fadeTo = 1.0f;
		item->_scale = 0.0f;
		item->_stream->SetGain(0.0f);
		item->_stream->Play();
	} else {
		item->_stream->SetGain(_muted ? 0.0f : gainOf(*item));

		if (!isNew)
			item->Play();
	}

	int id = item->_id;

	if (isNew) {
		wxCriticalSectionLocker locker(_lock);

		_items.push_back(item);
	}

	return id;
}

// The volume is clamped to -100..0 dB, the balance to -100..100; the loop flag of the stream is switched on when
// it differs (it is never switched off); an `offset` that is not 0 puts the sound at the place that Play() was
// given (not at `offset`).
bool TSoundFFMPEG::SetStats(TSoundItem *base, int volume, int balance, TSoundTypeEnum /*type*/, bool loop, int offset) {
	TFFMPEGSoundItem *item = static_cast<TFFMPEGSoundItem *>(base);

	if (!item)
		return false;

	item->_decibels = static_cast<float>(std::max(-100, std::min(volume, 0)));
	item->_percent = percentOf(item->_decibels);
	item->_pan = static_cast<float>(std::max(-100, std::min(balance, 100))) / 100.0f;

	if (TSoundStream *stream = item->_stream) {
		if (!_muted) {
			stream->SetGain(gainOf(*item));
			stream->SetPan(item->_pan);
		}

		if (loop != stream->IsLoop())
			stream->SetLoop(true);

		if (offset != 0)
			stream->SetOffset(item->_offset);
	}

	return true;
}

// The sounds with that id start a fade of `milliseconds` to `decibels` (as a percent: 100 * 10^(dB / 20)); the
// volume they have now is the percent of the sound.
void TSoundFFMPEG::FadeSound(int id, int milliseconds, int decibels, bool keep) {
	for (TSoundItem *base : _items) {
		TFFMPEGSoundItem *item = static_cast<TFFMPEGSoundItem *>(base);

		if (item->_id != id)
			continue;

		item->_fading = true;
		item->_fadeElapsed = 0;
		item->_fadeDuration = milliseconds;
		item->_fadeKeep = false;

		const float target = percentOf(static_cast<float>(decibels));
		const float now = static_cast<float>(item->GetVolume());

		if (keep) {
			item->_fadeKeep = true;

			if (target > now) {
				item->_percent = target;
				item->_fadeTo = 1.0f;
				item->_fadeFrom = now / target;
			} else {
				item->_fadeFrom = 1.0f;
				item->_fadeTo = target / now;
			}
		} else {
			item->_fadeTo = target / 100.0f;
			item->_fadeFrom = now / 100.0f;
		}
	}
}

// Only the movies and the global volume are taken here (volume * base / 100); the global one is the gain of the
// whole engine.
void TSoundFFMPEG::AdjustVolume(int /*music*/, int /*sound*/, int /*speech*/, int movie, int global) {
	wxCriticalSectionLocker locker(_lock);

	if (movie != -1)
		_adjustedMovieVolume = static_cast<float>(movie * _movieBase / 100);

	if (global != -1)
		_adjustedGlobalVolume = static_cast<float>(global * _globalBase / 100);

	if (!_muted) {
		_listenerVolume = _adjustedGlobalVolume;
		s_listenerGain = _adjustedGlobalVolume * 0.01f;
		ApplyListenerVolume(s_listenerGain);
	}
}

// The streams that have ended are let go with their sounds.
void TSoundFFMPEG::updateFinishedStreams() {
	for (TSoundStream *stream : _finishedStreams) {
		for (auto it = _items.begin(); it != _items.end(); ++it) {
			TFFMPEGSoundItem *item = static_cast<TFFMPEGSoundItem *>(*it);

			if (item->_stream == stream) {
				_items.erase(it);
				delete item;
				break;
			}
		}
	}

	_finishedStreams.clear();
}

void TSoundFFMPEG::updateStreamEnded() {
	wxCriticalSectionLocker locker(_lock);

	for (TSoundItem *base : _items) {
		TFFMPEGSoundItem *item = static_cast<TFFMPEGSoundItem *>(base);

		if (!item->_stream || !item->_stream->HasEnded() || item->_streamed)
			continue;

		item->_dead = true;
		_finishedStreams.push_back(item->_stream);
	}
}

// The streams that have ended are let go.
void TSoundFFMPEG::Update() {
	// (the mixer renders the time that has gone by: the sounds play on, and their ends are known below)
	soundengine::AudioMixer::Get().Pump();

	wxCriticalSectionLocker locker(_lock);

	updateFinishedStreams();
	updateStreamEnded();

	const int elapsed = static_cast<int>(_timer.GetTime());

	_timer.SetTime();

	for (auto it = _items.begin(); it != _items.end();) {
		TFFMPEGSoundItem *item = static_cast<TFFMPEGSoundItem *>(*it);

		item->_busFactor = busFactorOf(item->_type);

		if (!item->_fading) {
			if (!_muted)
				item->UpdateVolume();

			++it;
			continue;
		}

		item->_fadeElapsed += elapsed;

		if (item->_fadeElapsed < item->_fadeDuration) {
			item->_scale = item->_fadeFrom + (item->_fadeTo - item->_fadeFrom) * static_cast<float>(item->_fadeElapsed) /
			                                     static_cast<float>(item->_fadeDuration);

			if (!_muted)
				item->UpdateVolume();

			++it;
			continue;
		}

		// the fade is over
		item->_scale = item->_fadeTo;

		if (!_muted)
			item->UpdateVolume();

		if (item->_fadeKeep) {
			item->_percent *= item->_fadeTo;
			item->_scale = 1.0f;
		}

		item->_fading = false;

		if (item->_fadeTo <= 0.0001f) {
			it = _items.erase(it);
			item->Stop();
			delete item;
		} else {
			++it;
		}
	}
}

TSoundStream *TSoundFFMPEG::CreateStream(const wxFileName &file, bool loop) {
	return createFileSoundStream(file, loop);
}

} // End of namespace V503
} // End of namespace Visionnaire
