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

#include "common/formats/json.h"
#include "common/system.h"

#include "visionnaire/soundengine/audio_bus_manager.h"
#include "visionnaire/soundengine/bus_settings.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

namespace {

/** How long the busses of a scene take to fade in and out. */
const int kSceneFadeMs = 400;
/** The kind of bus (kAudioBusType) that is a mixer. */
const int kMixerBusKind = 1;

/** A general volume as its mixer gets it: ln(percent / 100) * 10 decibels. */
float gainOfPercent(int percent) {
	return percent <= 0 ? 0.0f : gainOfDecibels(logf(percent / 100.0f) * 10.0f);
}

/** The volume of ScummVM that applies to a bus of the mixer. */
Audio::Mixer::SoundType soundTypeOf(const BusMixer *mixer) {
	while (mixer && mixer->master == -1)
		mixer = mixer->parent;

	if (mixer && mixer->master == 0)
		return Audio::Mixer::kMusicSoundType;

	if (mixer && mixer->master == 2)
		return Audio::Mixer::kSpeechSoundType;

	return Audio::Mixer::kSFXSoundType;
}

} // End of anonymous namespace

AudioBusBridge::AudioBusBridge(Common::Mutex &mutex, int rate, const TVisObjRef &object, AudioBus *bus,
                               const BusMixer *mixer) : _mutex(mutex), _rate(rate), _object(object), _bus(bus), _mixer(mixer) {
	_bus->_mixer = mixer ? &mixer->values : nullptr;
}

AudioBusBridge::~AudioBusBridge() {
	g_system->getMixer()->stopHandle(_handle);
	delete _bus;
}

void AudioBusBridge::start(Audio::Mixer::SoundType type) {
	g_system->getMixer()->playStream(type, &_handle, this, -1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO);
}

void AudioBusBridge::fade(int curve, int milliseconds, bool out) {
	_fadeCurve = curve;
	_fadeFrames = (int64)MAX(milliseconds, 0) * _rate / 1000;
	_fadeElapsed = 0;
	_fadingOut = out;

	if (out && _fadeFrames == 0)
		_finished = true;
}

float AudioBusBridge::fadeGain() const {
	const float time = _fadeFrames > 0 ? MIN((float)_fadeElapsed / _fadeFrames, 1.0f) : 1.0f;
	float value = time;

	switch (_fadeCurve) {
	case 1:
		value = sqrtf(time);
		break;
	case 2:
		value = time * time;
		break;
	case 3:
		value = time * time * time * time * time * time;
		break;
	default:
		break;
	}

	return _fadingOut ? 1.0f - value : value;
}

void AudioBusBridge::render() {
	_block.clear();
	_block.resize(kBusBlockFrames * 2);
	_made.clear();
	_made.resize(kBusBlockFrames * 2);
	_blockPosition = 0;

	const int frames = _bus->process(_made.data(), kBusBlockFrames);
	float gain = _bus->_volume * fadeGain() * _listenerGain;
	float pan = _bus->_pan;

	if (_mixer) {
		gain *= _mixer->values.gain;
		pan = CLIP(pan + _mixer->values.pan, -1.0f, 1.0f);
	}

	mixBusFrames(_block.data(), _made.data(), frames, gain, pan, _previousGain);

	_fadeElapsed += kBusBlockFrames;

	// (a bus that made next to nothing is over, and so is one that has faded out)
	if (frames <= 1 || (_fadingOut && _fadeElapsed >= _fadeFrames + kBusBlockFrames))
		_finished = true;
}

int AudioBusBridge::readBuffer(int16 *buffer, const int numSamples) {
	Common::StackLock lock(_mutex);

	if (_paused) {
		memset(buffer, 0, numSamples * sizeof(int16));
		return numSamples;
	}

	int done = 0;

	while (done + 1 < numSamples) {
		if (_blockPosition >= kBusBlockFrames) {
			if (_finished)
				break;

			render();
		}

		const int count = MIN((numSamples - done) / 2, kBusBlockFrames - _blockPosition);

		for (int i = 0; i < count * 2; i++)
			buffer[done + i] = (int16)(CLIP(_block[_blockPosition * 2 + i], -1.0f, 1.0f) * 32767.0f);

		done += count * 2;
		_blockPosition += count;
	}

	return done;
}

bool AudioBusBridge::endOfData() const {
	Common::StackLock lock(_mutex);

	return _finished && _blockPosition >= kBusBlockFrames;
}

AudioBusManager::AudioBusManager() : _random("VisionnaireBusses") {
	_context.rate = g_system->getMixer()->getOutputRate();
	_context.random = &_random;
	_context.histories = &_histories;
}

AudioBusManager::~AudioBusManager() {
	clear();
	clearMixers();
}

void AudioBusManager::clearMixers() {
	for (BusMixer *mixer : _mixers)
		delete mixer;

	_mixers.clear();
}

void AudioBusManager::loadMixers(const TVisObjRef &game) {
	// (with no bus playing, nothing but this thread uses the mixers)
	clear();
	clearMixers();
	_game = game;

	TVList busses;

	game.GetLinks(kGameAudioMixLinks, TypeOrder::kValue0, busses);

	Common::Array<BusMixer *> found;
	static const char *const kMasterNames[] = { "eMusicVolume", "eSoundVolume", "eSpeechVolume", "eMovieVolume" };

	for (TVisionaireObject *link : busses) {
		BusMixer *mixer = new BusMixer();

		mixer->object.Set(link);

		if (mixer->object.GetInt(kAudioBusType) != kMixerBusKind) {
			delete mixer;
			continue;
		}

		const Common::String name(mixer->object.GetName().mb_str());

		for (int i = 0; i < ARRAYSIZE(kMasterNames); i++) {
			if (name == kMasterNames[i])
				mixer->master = i;
		}

		Common::ScopedPtr<Common::JSONValue> settings(
		    parseBusSettings(mixer->object.GetStrHolder(kAudioBusSettings).mb_str()));

		if (settings && settings->isArray()) {
			for (const Common::JSONValue *entry : settings->asArray()) {
				if (jsonString(entry, "type") != "mixer")
					continue;

				mixer->volumeDb = jsonFloat(entry, "volume");
				mixer->pitch = jsonFloat(entry, "pitch");
				mixer->pan = jsonFloat(entry, "pan");
				mixer->lpf = jsonFloat(entry, "lpf");
				mixer->hpf = jsonFloat(entry, "hpf");
			}
		}

		found.push_back(mixer);
	}

	// the links of a mixer are the mixers in it
	for (BusMixer *mixer : found) {
		TVList children;

		mixer->object.GetLinks(kAudioBusLinks, TypeOrder::kValue0, children);

		for (TVisionaireObject *link : children) {
			for (BusMixer *child : found) {
				if (child->object.GetObjectPointer() == link)
					child->parent = mixer;
			}
		}
	}

	// a mixer after its parent, so that one pass gives each its values
	for (bool moved = true; moved;) {
		moved = false;

		for (BusMixer *&mixer : found) {
			if (!mixer)
				continue;

			bool ready = !mixer->parent;

			for (const BusMixer *other : _mixers)
				ready |= other == mixer->parent;

			if (ready) {
				_mixers.push_back(mixer);
				mixer = nullptr;
				moved = true;
			}
		}
	}

	// (mixers that are in each other keep their own values)
	for (BusMixer *mixer : found) {
		if (mixer) {
			mixer->parent = nullptr;
			_mixers.push_back(mixer);
		}
	}

	updateMixers();
}

void AudioBusManager::updateMixer(BusMixer &mixer) {
	float gain = gainOfDecibels(mixer.volumeDb);
	float settingsGain = gain;

	if (mixer.master != -1)
		gain *= gainOfPercent(_volumes[mixer.master]);

	mixer.values.gain = gain;
	mixer.values.pitch = mixer.pitch;
	mixer.values.pan = mixer.pan;
	mixer.values.lpf = mixer.lpf;
	mixer.values.hpf = mixer.hpf;

	if (mixer.parent) {
		mixer.values.gain *= mixer.parent->values.gain;
		mixer.values.pitch += mixer.parent->values.pitch;
		mixer.values.lpf = MAX(mixer.values.lpf, mixer.parent->values.lpf);
		mixer.values.hpf = MAX(mixer.values.hpf, mixer.parent->values.hpf);
		settingsGain *= mixer.parent->settingsGain;
	}

	mixer.settingsGain = settingsGain;
}

void AudioBusManager::updateMixers() {
	for (BusMixer *mixer : _mixers)
		updateMixer(*mixer);
}

void AudioBusManager::setVolumes(int music, int sound, int speech, int movie, int global, bool muted) {
	Common::StackLock lock(_mutex);

	_volumes[0] = music;
	_volumes[1] = sound;
	_volumes[2] = speech;
	_volumes[3] = movie;
	_volumes[4] = global;
	_muted = muted;
	updateMixers();

	for (AudioBusBridge *bridge : _active)
		bridge->_listenerGain = _muted ? 0.0f : _volumes[4] / 100.0f;
}

BusMixer *AudioBusManager::findMixer(const TVisObjRef &object) const {
	if (object.IsEmpty())
		return nullptr;

	for (BusMixer *mixer : _mixers) {
		if (mixer->object.GetObjectPointer() == object.GetObjectPointer())
			return mixer;
	}

	return nullptr;
}

float AudioBusManager::mixerGain(const TVisObjRef &bus, TSoundTypeEnum type) const {
	const BusMixer *mixer = findMixer(bus);

	if (!mixer && !_game.IsEmpty()) {
		int field = kGameDefaultSoundBus;

		switch (type) {
		case TSoundTypeEnum::kMusic:
			field = kGameDefaultMusicBus;
			break;
		case TSoundTypeEnum::kSpeech:
			field = kGameDefaultSpeechBus;
			break;
		case TSoundTypeEnum::kSound2:
			field = kGameWalksoundBus;
			break;
		case TSoundTypeEnum::kMovie:
			field = kGameDefaultMovieBus;
			break;
		default:
			break;
		}

		TVisObjRef named;

		// (a character has a bus of its own)
		if (!bus.IsEmpty())
			named = bus.GetLink(kCharacterAudioBus);

		mixer = findMixer(named.IsEmpty() ? _game.GetLink(field) : named);
	}

	return mixer ? mixer->settingsGain : 1.0f;
}

AudioBusBridge *AudioBusManager::findBridge(const TVisObjRef &object) {
	for (AudioBusBridge *bridge : _active) {
		if (bridge->object().GetObjectPointer() == object.GetObjectPointer())
			return bridge;
	}

	return nullptr;
}

void AudioBusManager::add(const TVisObjRef &object, bool byScene, int curve, int milliseconds) {
	// (the files are read here, outside the mutex)
	AudioBus *bus = busFromObject(object, &_context);

	if (!bus) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("The audio bus '%s' cannot be made.", object.GetName().mb_str());

		return;
	}

	const BusMixer *mixer = findMixer(object.GetLink(kAudioBusOutputBus));
	AudioBusBridge *bridge = new AudioBusBridge(_mutex, _context.rate, object, bus, mixer);

	{
		Common::StackLock lock(_mutex);

		bridge->_activatedByScene = byScene;
		bridge->_listenerGain = _muted ? 0.0f : _volumes[4] / 100.0f;
		bridge->fade(curve, milliseconds, false);
		_active.push_back(bridge);
	}

	bridge->start(soundTypeOf(mixer));
}

void AudioBusManager::activate(TVList *busses) {
	Common::Array<TVisObjRef> wanted;

	if (busses) {
		for (TVisionaireObject *link : *busses) {
			TVisObjRef object;

			object.Set(link);
			wanted.push_back(object);
		}
	}

	{
		Common::StackLock lock(_mutex);

		for (AudioBusBridge *bridge : _active) {
			bool same = false;

			for (uint i = 0; i < wanted.size(); i++) {
				if (wanted[i].GetObjectPointer() == bridge->object().GetObjectPointer()) {
					wanted.remove_at(i);
					same = true;
					break;
				}
			}

			if (!same && bridge->_activatedByScene && !bridge->_fadingOut)
				bridge->fade(0, kSceneFadeMs, true);
		}
	}

	for (const TVisObjRef &object : wanted)
		add(object, true, 0, kSceneFadeMs);
}

void AudioBusManager::fadeIn(const TVisObjRef &bus, int curve, int milliseconds) {
	if (bus.IsEmpty() || findBridge(bus))
		return;

	add(bus, false, curve, milliseconds);
}

void AudioBusManager::fadeOut(const TVisObjRef &bus, int curve, int milliseconds) {
	Common::StackLock lock(_mutex);

	if (AudioBusBridge *bridge = findBridge(bus))
		bridge->fade(curve, milliseconds, true);
}

void AudioBusManager::update() {
	Common::Array<AudioBusBridge *> finished;

	{
		Common::StackLock lock(_mutex);

		for (uint i = 0; i < _active.size();) {
			if (_active[i]->_finished) {
				finished.push_back(_active[i]);
				_active.remove_at(i);
			} else {
				_active[i]->bus().update();
				i++;
			}
		}
	}

	// (stopping their channels must be done without the mutex)
	for (AudioBusBridge *bridge : finished)
		delete bridge;
}

void AudioBusManager::setPaused(bool paused) {
	Common::StackLock lock(_mutex);

	for (AudioBusBridge *bridge : _active)
		bridge->_paused = paused;
}

void AudioBusManager::clear() {
	Common::Array<AudioBusBridge *> active;

	{
		Common::StackLock lock(_mutex);

		active = _active;
		_active.clear();
	}

	for (AudioBusBridge *bridge : active)
		delete bridge;
}

} // End of namespace Visionnaire
