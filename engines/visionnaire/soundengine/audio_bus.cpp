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
#include "common/memstream.h"
#include "audio/audiostream.h"

#include "visionnaire/baselib/file.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/soundengine/audio_bus.h"
#include "visionnaire/soundengine/bus_settings.h"
#include "visionnaire/soundengine/t_sound_stream.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

namespace {

/** The frames over which a new gain takes over from the one before. */
const int kRampFrames = 64;
/** The quietest a bus goes, in decibels: it is silent there. */
const float kSilentDb = -100.0f;
const float kSilentGain = 0.00001f;
/** The corner of the two shelf filters, in Hz. */
const float kShelfFrequency = 500.0f;
/** The most busses one inside the other (the data has no loops; this ends one that has). */
const int kMaxBusDepth = 16;

float decibelsOfGain(float gain) {
	return gain > kSilentGain ? 20.0f * log10f(gain) : kSilentDb;
}

int idOf(const TVisObjRef &object) {
	return READ_LE_INT32(object.GetId());
}

/** The value that "sx" (an index into the values of the bus) or "sid" (the id of one of them) names. */
BusValueRef valueOf(const Common::JSONValue *entry, const BusValues &values) {
	if (jsonMember(entry, "sid")) {
		const int id = jsonInt(entry, "sid", -1);

		for (const BusValueRef &value : values) {
			// (the low part of the id of an object is its number in the table)
			if ((idOf(value->object) & 0xFFFFFF) == id)
				return value;
		}

		return BusValueRef();
	}

	const int index = jsonInt(entry, "sx", -1);

	if (index < 0 || index >= (int)values.size())
		return BusValueRef();

	return values[index];
}

} // End of anonymous namespace

float gainOfDecibels(float decibels) {
	return decibels <= kSilentDb ? 0.0f : powf(10.0f, decibels / 20.0f);
}

float BusContext::randomFloat(float limit) const {
	return random->getRandomNumber(0xFFFFFF) / (float)0x1000000 * limit;
}

void BusValue::refresh() {
	value = object.GetFloat(kValueFloat);
	intValue = object.GetInt(kValueInt);
	minimum = (float)object.GetInt(kValueRandomMin);
	maximum = (float)object.GetInt(kValueRandomMax);
}

void BusAutomation::load(const Common::JSONValue *entry, const BusValues &values) {
	value = valueOf(entry, values);
	target = jsonInt(entry, "tid", -1);
	parameter = jsonInt(entry, "t");
	mode = jsonInt(entry, "m", 2);

	const Common::JSONValue *times = jsonMember(entry, "c");
	const Common::JSONValue *points = jsonMember(entry, "cv");

	// (a curve has a value for each of its times)
	const uint count = MIN(jsonSize(times), jsonSize(points));

	for (uint i = 0; i < count; i++) {
		curve._times.push_back((float)jsonValueNumber(times->asArray()[i]));
		curve._values.push_back((float)jsonValueNumber(points->asArray()[i]));
	}
}

float BusAutomation::evaluate() const {
	const float input = value ? value->value : 0.0f;

	switch (mode) {
	case 0:
		return curve.eval(input);
	case 1:
		return powf(10.0f, input / 20.0f);
	case 3:
		return sqrtf(MAX(input, 0.0f));
	case 4:
		return input * 0.01f;
	case 5:
		return input * 100.0f;
	default:
		return input;
	}
}

void BusAutomation::apply(AudioBus &bus) const {
	float result = evaluate();

	switch (parameter) {
	case 0:
		result = MIN(result, 2.0f);
		bus._volume = result;
		bus._volumeDb = decibelsOfGain(result);
		break;
	case 1:
		bus._pan = CLIP(result, -1.0f, 1.0f);
		break;
	case 2:
		bus._pitch = CLIP(result, -24.0f, 24.0f);
		break;
	case 3:
		bus._lpf = CLIP(result, 0.0f, 100.0f);
		break;
	case 4:
		bus._hpf = CLIP(result, 0.0f, 100.0f);
		break;
	case 5:
	case 6:
		bus.setCycleDelay(CLIP(result, 0.001f, 100000.0f));
		break;
	default:
		break;
	}
}

void mixBusFrames(float *out, const float *in, int frames, float gain, float pan, float &previousGain) {
	const float left = CLIP(1.0f - pan, 0.0f, 1.0f);
	const float right = CLIP(1.0f + pan, 0.0f, 1.0f);
	const float step = (gain - previousGain) / kRampFrames;
	float now = previousGain;

	for (int i = 0; i < frames; i++) {
		if (i < kRampFrames)
			now += step;
		else
			now = gain;

		out[i * 2] += in[i * 2] * left * now;
		out[i * 2 + 1] += in[i * 2 + 1] * right * now;
	}

	previousGain = gain;
}

AudioBus::~AudioBus() {
	for (AudioBus *child : _children)
		delete child;
}

void AudioBus::updateValues() {
	float pitch = _pitch;

	_lpfNow = _lpf;
	_hpfNow = _hpf;

	if (_mixer) {
		pitch += _mixer->pitch;
		_lpfNow = MAX(_lpfNow, _mixer->lpf);
		_hpfNow = MAX(_hpfNow, _mixer->hpf);
	}

	// (a semitone is the twelfth root of two)
	_pitchRatio = powf(2.0f, pitch / 12.0f);

	if (_parent) {
		_lpfNow = MAX(_lpfNow, _parent->_lpfNow);
		_hpfNow = MAX(_hpfNow, _parent->_hpfNow);
		_pitchRatio *= _parent->_pitchRatio;
	}

	_volume = gainOfDecibels(_volumeDb);
}

void AudioBus::addChild(AudioBus *child) {
	child->_parent = this;
	_children.push_back(child);
}

void AudioBus::update() {
	for (AudioBus *child : _children)
		child->update();
}

void AudioBus::load(const Common::JSONValue *settings, const BusValues &/*values*/) {
	if (!jsonMember(settings, "volume"))
		return;

	_volumeDb = jsonFloat(settings, "volume");
	_pan = jsonFloat(settings, "pan");
	_pitch = jsonFloat(settings, "pitch");
	_hpf = jsonFloat(settings, "hpf");
	_lpf = jsonFloat(settings, "lpf");

	if (jsonMember(settings, "loops")) {
		_loops = jsonInt(settings, "loops");
		_looping = jsonInt(settings, "looping") != 0;
	}
}

void AudioBus::cloneFrom(const AudioBus &other) {
	_id = other._id;
	_pitch = other._pitch;
	_volumeDb = other._volumeDb;
	_pan = other._pan;
	_lpf = other._lpf;
	_hpf = other._hpf;
	_loops = other._loops;
	_looping = other._looping;
	_volume = gainOfDecibels(_volumeDb);

	for (AudioBus *child : other._children)
		addChild(child->clone());
}

float *AudioBus::scratch(int frames) {
	_scratch.clear();
	_scratch.resize(frames * 2);
	return _scratch.data();
}

// The shelf filters of OpenAL Soft, with the slope 0.75.
void BusFilter::setShelf(bool high, float gain, int rate) {
	gain = MAX(gain, kSilentGain);

	const float w0 = 6.28318530718f * kShelfFrequency / rate;
	const float cosine = cosf(w0);
	const float alpha = sinf(w0) / 2.0f * sqrtf((gain + 1.0f / gain) * (1.0f / 0.75f - 1.0f) + 2.0f);
	const float beta = 2.0f * sqrtf(gain) * alpha;
	const float sign = high ? 1.0f : -1.0f;
	const float a0 = (gain + 1.0f) - sign * (gain - 1.0f) * cosine + beta;

	b0 = gain * ((gain + 1.0f) + sign * (gain - 1.0f) * cosine + beta) / a0;
	b1 = -sign * 2.0f * gain * ((gain - 1.0f) + sign * (gain + 1.0f) * cosine) / a0;
	b2 = gain * ((gain + 1.0f) + sign * (gain - 1.0f) * cosine - beta) / a0;
	a1 = sign * 2.0f * ((gain - 1.0f) - sign * (gain + 1.0f) * cosine) / a0;
	a2 = ((gain + 1.0f) - sign * (gain - 1.0f) * cosine - beta) / a0;
}

float BusFilter::process(float sample, int channel) {
	const float result = b0 * sample + b1 * x1[channel] + b2 * x2[channel] - a1 * y1[channel] - a2 * y2[channel];

	x2[channel] = x1[channel];
	x1[channel] = sample;
	y2[channel] = y1[channel];
	y1[channel] = result;
	return result;
}

AudioSourceBus::~AudioSourceBus() {
	delete _source;
}

AudioBus *AudioSourceBus::clone() const {
	AudioSourceBus *copy = new AudioSourceBus(_context);

	copy->cloneFrom(*this);
	copy->_data = _data;
	return copy;
}

void AudioSourceBus::load(const Common::JSONValue *settings, const BusValues &values) {
	AudioBus::load(settings, values);

	const Common::String name = jsonString(settings, "src");

	if (name.empty())
		return;

	TFile input;
	TMemoryBuffer buffer;

	if (!TComposedFileManager::Open(input, wxFileName(wxString(name)))) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("The sound '%s' of an audio bus cannot be opened.", name.c_str());

		return;
	}

	input.ReadToBuf(buffer, 0);

	_data = Common::SharedPtr<Common::Array<byte> >(new Common::Array<byte>(buffer.GetData(), buffer.GetLen()));
}

bool AudioSourceBus::open() {
	if (_source)
		return true;

	if (!_data || _data->empty())
		return false;

	_source = makeSoundSource(new Common::MemoryReadStream(_data->data(), _data->size(), DisposeAfterUse::NO));

	if (!_source)
		_data.reset();

	return _source != nullptr;
}

bool AudioSourceBus::readFrame() {
	const uint channels = _source->isStereo() ? 2 : 1;

	if (_decodedPosition + channels > _decodedCount) {
		_decoded.resize(2048 * channels);
		_decodedPosition = 0;

		int count = _source->readBuffer(_decoded.data(), _decoded.size());

		if (count <= 0 && _looping && (_loops == 0 || _loopsDone < _loops)) {
			_source->rewind();
			_loopsDone++;
			count = _source->readBuffer(_decoded.data(), _decoded.size());
		}

		_decodedCount = MAX(count, 0);

		if (_decodedCount < channels)
			return false;
	}

	_next[0] = _decoded[_decodedPosition] / 32768.0f;
	_next[1] = channels > 1 ? _decoded[_decodedPosition + 1] / 32768.0f : _next[0];
	_decodedPosition += channels;
	return true;
}

int AudioSourceBus::process(float *out, int frames) {
	updateValues();

	if (_ended || !open())
		return 0;

	const double step = (double)_source->getRate() * MAX(_pitchRatio, 0.01f) / _context->rate;
	int made = 0;

	if (!_primed) {
		if (!readFrame()) {
			_ended = true;
			return 0;
		}

		_current[0] = _next[0];
		_current[1] = _next[1];
		_primed = true;
		_fraction = 0.0;

		if (!readFrame())
			_ended = true;
	}

	for (; made < frames; made++) {
		while (_fraction >= 1.0 && !_ended) {
			_current[0] = _next[0];
			_current[1] = _next[1];
			_fraction -= 1.0;

			if (!readFrame())
				_ended = true;
		}

		if (_ended)
			break;

		const float fraction = (float)_fraction;

		out[made * 2] = _current[0] + (_next[0] - _current[0]) * fraction;
		out[made * 2 + 1] = _current[1] + (_next[1] - _current[1]) * fraction;
		_fraction += step;
	}

	// (the volume of the sound itself is applied by the bus it is in)
	const float highGain = 1.0f - sqrtf(_lpfNow / 101.0f);
	const float lowGain = 1.0f - sqrtf(_hpfNow / 101.0f);

	if (highGain < 1.0f) {
		_lowPass.setShelf(true, highGain, _context->rate);

		for (int i = 0; i < made * 2; i++)
			out[i] = _lowPass.process(out[i], i & 1);
	}

	if (lowGain < 1.0f) {
		_highPass.setShelf(false, lowGain, _context->rate);

		for (int i = 0; i < made * 2; i++)
			out[i] = _highPass.process(out[i], i & 1);
	}

	return made;
}

void AudioSourceBus::seek(double seconds) {
	if (!open())
		return;

	_source->seek((uint32)(MAX(seconds, 0.0) * 1000.0));
	_decodedCount = 0;
	_decodedPosition = 0;
	_primed = false;
	_ended = false;
}

AudioBus *MixBus::clone() const {
	MixBus *copy = new MixBus(_context);

	copy->cloneFrom(*this);
	copy->_tracks = _tracks;
	copy->_automations = _automations;
	return copy;
}

void MixBus::load(const Common::JSONValue *settings, const BusValues &values) {
	AudioBus::load(settings, values);

	const Common::JSONValue *automations = jsonMember(settings, "auto");

	for (uint i = 0; i < jsonSize(automations); i++) {
		_automations.push_back(BusAutomation());
		_automations.back().load(automations->asArray()[i], values);
	}

	const Common::JSONValue *tracks = jsonMember(settings, "blendtracks");

	for (uint i = 0; i < jsonSize(tracks); i++) {
		const Common::JSONValue *entry = tracks->asArray()[i];
		const Common::JSONValue *clips = jsonMember(entry, "c");
		BlendTrack track;

		track.value = valueOf(entry, values);

		for (uint j = 0; j < jsonSize(clips); j++) {
			const Common::JSONValue *part = clips->asArray()[j];
			Clip clip;

			clip.child = jsonInt(part, "id", -1);
			clip.start = jsonFloat(part, "s");
			clip.length = jsonFloat(part, "l");
			clip.fadeIn = jsonInt(part, "mi") != 0;
			clip.fadeOut = jsonInt(part, "mo") != 0;
			clip.fadeInEnd = jsonFloat(part, "bi");
			clip.fadeOutStart = jsonFloat(part, "bo", 1.0f);
			track.clips.push_back(clip);
		}

		_tracks.push_back(track);
	}
}

void MixBus::update() {
	for (BlendTrack &track : _tracks) {
		if (track.value)
			track.value->refresh();
	}

	for (BusAutomation &automation : _automations) {
		if (automation.value)
			automation.value->refresh();
	}

	AudioBus::update();
}

int MixBus::process(float *out, int frames) {
	const int count = (int)_children.size();

	for (const BusAutomation &automation : _automations) {
		if (automation.target == -1)
			automation.apply(*this);
		else if (automation.target >= 0 && automation.target < count)
			automation.apply(*_children[automation.target]);
	}

	updateValues();

	Common::Array<float> gains(count);

	for (int i = 0; i < count; i++)
		gains[i] = gainOfDecibels(_children[i]->_volumeDb);

	for (const BlendTrack &track : _tracks) {
		if (!track.value)
			continue;

		const BusValue &value = *track.value;
		const float range = value.maximum - value.minimum;
		const float position = range != 0.0f ? (value.value - value.minimum) / range : 0.0f;

		for (uint i = 0; i < track.clips.size(); i++) {
			const Clip &clip = track.clips[i];

			if (clip.child < 0 || clip.child >= count)
				continue;

			const float end = clip.start + clip.length;

			if (position < clip.start - 0.01f || position > end + 0.01f) {
				gains[clip.child] = 0.0f;
				continue;
			}

			float gain = 1.0f;

			if (clip.fadeIn && position < clip.start + clip.fadeInEnd * clip.length) {
				const float part = (position - clip.start) / (clip.fadeInEnd * clip.length);

				gain = sqrtf(CLIP(part, 0.0f, 1.0f));
			} else if (clip.fadeOut) {
				const float from = clip.start + clip.length * clip.fadeOutStart;

				if (position > from) {
					const float part = (position - from) / (clip.length * (1.0f - clip.fadeOutStart));

					gain = 1.0f - sqrtf(CLIP(part, 0.0f, 1.0f));
				}
			} else if (!clip.fadeIn && i > 0 && track.clips[i - 1].start + track.clips[i - 1].length > position) {
				// (where two clips overlap, one goes over into the other)
				const float overlap = track.clips[i - 1].start + track.clips[i - 1].length - clip.start;

				gain = overlap > 0.0f ? sqrtf(CLIP((position - clip.start) / overlap, 0.0f, 1.0f)) : 1.0f;
			} else if (i + 1 < track.clips.size() && position > track.clips[i + 1].start) {
				const float overlap = end - track.clips[i + 1].start;

				if (overlap > 0.0f)
					gain = 1.0f - sqrtf(CLIP((position - track.clips[i + 1].start) / overlap, 0.0f, 1.0f));
			}

			gains[clip.child] = gainOfDecibels(_children[clip.child]->_volumeDb) * gain;
		}
	}

	for (int i = 0; i < count; i++) {
		AudioBus &child = *_children[i];

		// (a bus that is silent does not go on)
		if (gains[i] < kSilentGain && child._previousGain < kSilentGain)
			continue;

		// (the volume of the mix is in its busses, and again where the mix itself is mixed: as the original has it)
		const float gain = gains[i] * _volume;
		float *buffer = scratch(frames);
		const int made = child.process(buffer, frames);

		mixBusFrames(out, buffer, made, gain, child._pan, child._previousGain);
	}

	return frames;
}

void MixBus::seek(double seconds) {
	for (AudioBus *child : _children)
		child->seek(seconds);
}

SwitchBus::~SwitchBus() {
	delete _currentBus;
	delete _nextBus;
}

AudioBus *SwitchBus::clone() const {
	SwitchBus *copy = new SwitchBus(_context);

	copy->cloneFrom(*this);
	copy->_value = _value;
	copy->_continuous = _continuous;
	copy->_crossFade = _crossFade;
	copy->_crossFadeLength = _crossFadeLength;
	return copy;
}

void SwitchBus::load(const Common::JSONValue *settings, const BusValues &values) {
	AudioBus::load(settings, values);
	_value = valueOf(settings, values);
	_continuous = jsonInt(settings, "cont") != 0;
	_crossFade = jsonInt(settings, "cfade") != 0;
	_crossFadeLength = jsonInt(settings, "cflen");
}

void SwitchBus::update() {
	if (_value)
		_value->refresh();

	AudioBus::update();
}

int SwitchBus::selection() const {
	const int index = _value ? (int)_value->value - 1 : -1;

	return (index >= 0 && index < (int)_children.size()) ? index : -1;
}

AudioBus *SwitchBus::makeChild(int index) {
	AudioBus *bus = _children[index]->clone();

	bus->_parent = this;

	if (_seeked)
		bus->seek(_elapsed);

	return bus;
}

bool SwitchBus::emitBus() {
	const int index = selection();

	delete _currentBus;
	_currentBus = nullptr;

	if (index < 0)
		return false;

	_currentBus = makeChild(index);
	_currentIndex = index;
	return true;
}

int SwitchBus::process(float *out, int frames) {
	updateValues();

	const double seconds = (double)frames / _context->rate;

	if (_first) {
		_first = false;
		emitBus();
	}

	if (!_currentBus && !_fading) {
		if (!_seeked && !_continuous && !_crossFade)
			return 0;

		// (a switch that waits for its value is silent, not over)
		if (!emitBus()) {
			_elapsed += seconds;
			return frames;
		}
	}

	if (_crossFade && !_fading) {
		const int index = selection();

		if (index != _currentIndex) {
			delete _nextBus;
			_nextBus = index >= 0 ? makeChild(index) : nullptr;
			_currentIndex = index;
			_fading = true;
			_fadeStart = _elapsed;
		}
	}

	if (_fading) {
		const double length = MAX(_crossFadeLength, 1) / 1000.0;
		const float part = (float)((_elapsed - _fadeStart) / length);

		if (part >= 1.0f) {
			delete _currentBus;
			_currentBus = _nextBus;
			_nextBus = nullptr;
			_fading = false;

			if (!_currentBus) {
				_elapsed += seconds;
				return frames;
			}
		} else {
			const float in = sqrtf(MAX(part, 0.0f));
			AudioBus *busses[] = { _currentBus, _nextBus };
			const float gains[] = { 1.0f - in, in };

			for (int i = 0; i < 2; i++) {
				if (!busses[i])
					continue;

				float *buffer = scratch(frames);
				const int made = busses[i]->process(buffer, frames);

				mixBusFrames(out, buffer, made, gains[i] * busses[i]->_volume, busses[i]->_pan, busses[i]->_previousGain);
			}

			_elapsed += seconds;
			return frames;
		}
	}

	float *buffer = scratch(frames);
	int made = _currentBus->process(buffer, frames);

	mixBusFrames(out, buffer, made, _currentBus->_volume, 0.0f, _currentBus->_previousGain);
	_elapsed += seconds;

	// (a continuous switch begins its sound again when it is over)
	if (made < frames && _continuous && emitBus()) {
		buffer = scratch(frames - made);
		const int rest = _currentBus->process(buffer, frames - made);

		_currentBus->_previousGain = _currentBus->_volume;
		mixBusFrames(out + made * 2, buffer, rest, _currentBus->_volume, 0.0f, _currentBus->_previousGain);
		made += rest;
	}

	return made;
}

void SwitchBus::seek(double seconds) {
	_elapsed = seconds;
	_seeked = true;

	if (_currentBus)
		_currentBus->seek(seconds);

	if (_nextBus)
		_nextBus->seek(seconds);
}

RandomBus::~RandomBus() {
	clearPlaying();
}

void RandomBus::clearPlaying() {
	for (AudioBus *bus : _playing)
		delete bus;

	_playing.clear();
}

AudioBus *RandomBus::clone() const {
	RandomBus *copy = new RandomBus(_context);

	copy->cloneFrom(*this);
	copy->_random = _random;
	copy->_continuous = _continuous;
	copy->_cycleType = _cycleType;
	copy->_cycleDelay = _cycleDelay;
	copy->_delay = _delay;
	copy->_pitchRange = _pitchRange;
	copy->_volumeRange = _volumeRange;
	copy->_dontRepeat = _dontRepeat;
	return copy;
}

void RandomBus::load(const Common::JSONValue *settings, const BusValues &values) {
	AudioBus::load(settings, values);

	if (!jsonMember(settings, "random"))
		return;

	_random = jsonInt(settings, "random") == 1;
	_continuous = jsonInt(settings, "continuous") == 1;
	_cycleType = jsonInt(settings, "ctype", 1);
	_cycleDelay = jsonFloat(settings, "cdelay", 1.0f);
	_delay = jsonFloat(settings, "delay", 1.0f);

	if (jsonMember(settings, "pitchr")) {
		_pitchRange = jsonFloat(settings, "pitchr");
		_volumeRange = jsonFloat(settings, "volr");
		_dontRepeat = jsonInt(settings, "dontrp");
	}
}

void RandomBus::startOne() {
	const int count = (int)_children.size();

	clearPlaying();

	if (!count)
		return;

	Common::Array<int> &history = _context->histories->getOrCreateVal(_id);
	int index = 0;

	if (_random) {
		const uint keep = CLIP(_dontRepeat, 0, count - 1);

		while (history.size() > keep)
			history.remove_at(0);

		bool repeated;

		do {
			index = _context->random->getRandomNumber(count - 1);
			repeated = false;

			for (int played : history)
				repeated |= played == index;
		} while (repeated);
	} else {
		if (!history.empty())
			index = (history.back() + 1) % count;

		history.clear();
	}

	AudioBus *bus = _children[index]->clone();

	bus->_parent = this;

	if (_pitchRange != 0.0f)
		bus->_pitch = (_context->randomFloat(2.0f) - 1.0f) * _pitchRange;

	if (_volumeRange != 0.0f)
		bus->_volumeDb = -_context->randomFloat(1.0f) * _volumeRange;

	history.push_back(index);
	_playing.push_back(bus);
}

int RandomBus::process(float *out, int frames) {
	updateValues();

	const double seconds = (double)frames / _context->rate;

	if (_first) {
		if (_continuous && _cycleType == 1) {
			_elapsed += seconds;

			if (_elapsed <= _delay)
				return frames;
		}

		_first = false;
		_elapsed = 0.0;
		startOne();
	} else if (_continuous && (_cycleType == 3 || (_cycleType == 1 && _playing.empty()))) {
		_elapsed += seconds;

		if (_elapsed > _cycleDelay) {
			_elapsed = 0.0;
			startOne();
		}
	}

	int produced = 0;
	bool ended = false;

	for (uint i = 0; i < _playing.size();) {
		AudioBus *bus = _playing[i];
		float *buffer = scratch(frames);
		const int made = bus->process(buffer, frames);

		mixBusFrames(out, buffer, made, bus->_volume, bus->_pan, bus->_previousGain);
		produced = MAX(produced, made);

		if (made < frames) {
			delete bus;
			_playing.remove_at(i);
			ended = true;
		} else {
			i++;
		}
	}

	// (sounds that follow each other: the next one begins where this one ends)
	if (ended && _continuous && _cycleType == 2 && produced < frames) {
		startOne();

		if (!_playing.empty()) {
			AudioBus *bus = _playing.back();
			float *buffer = scratch(frames - produced);
			const int made = bus->process(buffer, frames - produced);

			bus->_previousGain = bus->_volume;
			mixBusFrames(out + produced * 2, buffer, made, bus->_volume, bus->_pan, bus->_previousGain);
		}
	}

	return _continuous ? frames : produced;
}

SyncBus::~SyncBus() {
	clearPlaying();
}

void SyncBus::clearPlaying() {
	for (Playing &playing : _playing)
		delete playing.bus;

	_playing.clear();
}

AudioBus *SyncBus::clone() const {
	SyncBus *copy = new SyncBus(_context);

	copy->cloneFrom(*this);
	copy->_tracks = _tracks;
	copy->_markers = _markers;
	copy->_automations = _automations;
	return copy;
}

void SyncBus::load(const Common::JSONValue *settings, const BusValues &values) {
	AudioBus::load(settings, values);

	const Common::JSONValue *tracks = jsonMember(settings, "tracks");

	for (uint i = 0; i < jsonSize(tracks); i++) {
		const Common::JSONValue *entry = tracks->asArray()[i];
		Track track;

		track.position = jsonNumber(entry, "p");
		track.length = jsonNumber(entry, "l");
		track.offset = jsonNumber(entry, "s");
		track.child = jsonInt(entry, "i", -1);
		_tracks.push_back(track);
	}

	const Common::JSONValue *markers = jsonMember(settings, "markers");

	for (uint i = 0; i < jsonSize(markers); i++) {
		const Common::JSONValue *entry = markers->asArray()[i];
		Marker marker;

		marker.id = jsonInt(entry, "id", -1);
		marker.position = jsonNumber(entry, "p");
		marker.type = jsonInt(entry, "typ");
		marker.target = jsonInt(entry, "tar", -1);
		marker.comparison = jsonInt(entry, "o");
		marker.wanted = jsonInt(entry, "v");

		if (jsonMember(entry, "sx") || jsonMember(entry, "sid"))
			marker.value = valueOf(entry, values);

		// (the kinds 3, the beats, and 4, a place to change at the next beat, are in no game)
		if (marker.type > 2 && wxLog::loglevel >= 0)
			wxLog::logexpanded("A marker of an audio bus of a kind that is not implemented (%i) is ignored.", marker.type);

		_markers.push_back(marker);
	}

	const Common::JSONValue *automations = jsonMember(settings, "auto");

	for (uint i = 0; i < jsonSize(automations); i++) {
		_automations.push_back(BusAutomation());
		_automations.back().load(automations->asArray()[i], values);
	}
}

void SyncBus::update() {
	for (Marker &marker : _markers) {
		if (marker.value)
			marker.value->refresh();
	}

	for (BusAutomation &automation : _automations) {
		if (automation.value)
			automation.value->refresh();
	}

	AudioBus::update();
}

bool SyncBus::isActive(const Marker &marker) const {
	if (!marker.value)
		return true;

	const int value = marker.value->intValue;

	switch (marker.comparison) {
	case 0:
		return value == marker.wanted;
	case 1:
		return value != marker.wanted;
	case 2:
		return value <= marker.wanted;
	case 3:
		return value < marker.wanted;
	case 4:
		return value >= marker.wanted;
	case 5:
		return value > marker.wanted;
	default:
		return true;
	}
}

bool SyncBus::findJump(double seconds, double &at, double &to) const {
	bool found = false;

	for (const Marker &marker : _markers) {
		if (marker.type != 1 && marker.type != 2)
			continue;

		if (marker.position < _position || marker.position >= _position + seconds)
			continue;

		if ((found && marker.position >= at) || !isActive(marker))
			continue;

		double target = 0.0;

		if (marker.type == 1) {
			bool known = false;

			for (const Marker &other : _markers) {
				if (other.id == marker.target) {
					target = other.position;
					known = true;
					break;
				}
			}

			if (!known)
				continue;
		}

		at = marker.position;
		to = target;
		found = true;
	}

	return found;
}

void SyncBus::start(uint track, double offset, int wait) {
	const int child = _tracks[track].child;

	if (child < 0 || child >= (int)_children.size())
		return;

	Playing playing;

	playing.track = track;
	playing.wait = wait;
	playing.bus = _children[child]->clone();
	playing.bus->_parent = this;

	if (offset > 0.0)
		playing.bus->seek(offset);

	_playing.push_back(playing);
}

void SyncBus::render(float *out, int frames) {
	const double rate = MAX(_pitchRatio, 0.01f);
	const double seconds = (double)frames / _context->rate * rate;

	for (uint i = 0; i < _tracks.size(); i++) {
		const Track &track = _tracks[i];

		if (track.position >= _position && track.position < _position + seconds)
			start(i, track.offset, (int)((track.position - _position) / rate * _context->rate));
	}

	for (const BusAutomation &automation : _automations) {
		if (automation.target == -1)
			automation.apply(*this);

		for (Playing &playing : _playing) {
			if (_tracks[playing.track].child == automation.target)
				automation.apply(*playing.bus);
		}
	}

	for (uint i = 0; i < _playing.size();) {
		Playing &playing = _playing[i];
		const int wait = MIN(playing.wait, frames);
		const int wanted = frames - wait;
		float *buffer = scratch(wanted);
		const int made = playing.bus->process(buffer, wanted);

		mixBusFrames(out + wait * 2, buffer, made, playing.bus->_volume, playing.bus->_pan, playing.bus->_previousGain);
		playing.wait -= wait;

		const Track &track = _tracks[playing.track];

		if (made < wanted || _position + seconds > track.position + track.length) {
			delete playing.bus;
			_playing.remove_at(i);
		} else {
			i++;
		}
	}

	_position += seconds;
}

int SyncBus::process(float *out, int frames) {
	updateValues();

	double end = 0.0;

	for (const Track &track : _tracks)
		end = MAX(end, track.position + track.length);

	for (const Marker &marker : _markers)
		end = MAX(end, marker.position);

	if (_position > end) {
		if (!_looping || (_loops != 0 && _loopsDone >= _loops))
			return 0;

		_loopsDone++;
		seek(0.0);
	}

	const double rate = MAX(_pitchRatio, 0.01f);
	int done = 0;

	// (a block has a few jumps at most: markers that jump to each other cannot hold the mixer)
	for (int jumps = 0; done < frames && jumps < 8; jumps++) {
		const double seconds = (double)(frames - done) / _context->rate * rate;
		double at = 0.0;
		double to = 0.0;

		if (!findJump(seconds, at, to)) {
			render(out + done * 2, frames - done);
			break;
		}

		const int part = CLIP((int)((at - _position) / rate * _context->rate), 0, frames - done);

		if (part > 0)
			render(out + done * 2, part);

		done += part;
		seek(to);
	}

	return frames;
}

void SyncBus::seek(double seconds) {
	clearPlaying();
	_position = seconds;

	for (uint i = 0; i < _tracks.size(); i++) {
		const Track &track = _tracks[i];

		if (track.position < seconds && seconds < track.position + track.length)
			start(i, MAX(seconds - track.position + track.offset, 0.0), 0);
	}
}

/** The settings an object without any has, for its kind. */
static const char *defaultSettings(int kind) {
	switch (kind) {
	case 0:
		return "[{'type':'mix'}]";
	case 2:
		return "[{'type':'random'}]";
	case 3:
		return "[{'type':'sound'}]";
	case 4:
		return "[{'type':'sync'}]";
	case 5:
		return "[{'type':'switch'}]";
	default:
		return "[]";
	}
}

/** The bus of the kind the settings name, or null. */
static AudioBus *createBus(const Common::String &type, const BusContext *context) {
	if (type == "sound")
		return new AudioSourceBus(context);

	if (type == "mix")
		return new MixBus(context);

	if (type == "random")
		return new RandomBus(context);

	if (type == "switch")
		return new SwitchBus(context);

	if (type == "sync")
		return new SyncBus(context);

	return nullptr;
}

static AudioBus *busFromObject(const TVisObjRef &object, const BusContext *context, int depth) {
	if (object.IsEmpty() || depth > kMaxBusDepth)
		return nullptr;

	Common::String text(object.GetStrHolder(kAudioBusSettings).mb_str());

	if (text.empty())
		text = defaultSettings(object.GetInt(kAudioBusType));

	Common::ScopedPtr<Common::JSONValue> settings(parseBusSettings(text));

	if (!settings || !settings->isArray()) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("The settings of the audio bus '%s' cannot be read.", object.GetName().mb_str());

		return nullptr;
	}

	BusValues values;
	TVList links;

	object.GetLinks(kAudioBusLinkedObjects, TypeOrder::kValue0, links);

	for (TVisionaireObject *link : links) {
		BusValueRef value(new BusValue());

		value->object.Set(link);
		value->refresh();
		values.push_back(value);
	}

	AudioBus *bus = nullptr;

	for (const Common::JSONValue *entry : settings->asArray()) {
		bus = createBus(jsonString(entry, "type"), context);

		if (bus) {
			bus->load(entry, values);
			break;
		}
	}

	if (!bus)
		return nullptr;

	bus->_id = idOf(object);

	TVList children;

	object.GetLinks(kAudioBusLinks, TypeOrder::kValue0, children);

	for (TVisionaireObject *link : children) {
		TVisObjRef child;

		child.Set(link);

		AudioBus *made = busFromObject(child, context, depth + 1);

		// (the settings name the busses by their place: one that cannot be made keeps its place, silent)
		bus->addChild(made ? made : new AudioSourceBus(context));
	}

	return bus;
}

AudioBus *busFromObject(const TVisObjRef &object, const BusContext *context) {
	return busFromObject(object, context, 0);
}

} // End of namespace Visionnaire
