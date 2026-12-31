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

#ifndef VISIONNAIRE_SOUNDENGINE_AUDIO_BUS_H
#define VISIONNAIRE_SOUNDENGINE_AUDIO_BUS_H

// The audio busses of engine 5.0.3 and later. A bus is an object of the game (table 37): its settings are JSON
// text, its kind says what it does, its links are the busses it plays.
//
//   sound   plays a sound file (volume, balance, pitch, filters, loops)
//   mix     plays its busses together; clips on a blend track follow a value, automations turn a value into a parameter
//   random  plays one of its busses at a time, by chance or in turn, with pauses between
//   switch  plays the bus that a value picks, crossfading to another when the value changes
//   sync    plays its busses at set times on a timeline, with jumps on it
//
// Busses render on the mixer's thread: they are made (and the sound files read) on the engine's thread, and the
// values of the game that they follow are copied there once a frame (Update()). The generator bus (a script),
// effects and bus events are not used by any of the games and are not here.

#include "common/array.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/random.h"
#include "common/str.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/graphicslib/particle_haduken.h"

namespace Audio {
class SeekableAudioStream;
}

namespace Common {
class JSONValue;
}

namespace Visionnaire {

/** The most frames a bus is asked for at once. */
const int kBusBlockFrames = 1024;

/** What all the busses of a manager share. */
struct BusContext {
	int rate = 44100;                        ///< the rate the busses render at
	Common::RandomSource *random = nullptr;
	/** The sounds the random busses have played lately, by the id of the bus; they outlast the busses. */
	Common::HashMap<int, Common::Array<int> > *histories = nullptr;

	/** From 0 up to `limit`. */
	float randomFloat(float limit) const;
};

/** A value of the game (table 20) that a bus follows, as it was at the last Update(). */
struct BusValue {
	TVisObjRef object;
	float value = 0.0f;
	int intValue = 0;
	float minimum = 0.0f;
	float maximum = 0.0f;

	void refresh();
};

typedef Common::SharedPtr<BusValue> BusValueRef;
typedef Common::Array<BusValueRef> BusValues;

/** The general parameters of a mixer bus, with those of the mixers above it. */
struct BusMixerValues {
	float gain = 1.0f;
	float pitch = 0.0f;
	float pan = 0.0f;
	float lpf = 0.0f;
	float hpf = 0.0f;
};

class AudioBus;

/** A value that changes a parameter of a bus, or of one of its busses, along a curve. */
struct BusAutomation {
	BusValueRef value;
	int target = -1;    ///< the bus it changes, -1: the bus of the automation
	int parameter = 0;  ///< 0 volume, 1 balance, 2 pitch, 3 low-pass, 4 high-pass, 5 and 6 the pause of a random bus
	int mode = 2;       ///< how the value becomes the parameter
	FloatCurveEvaluater curve;

	void load(const Common::JSONValue *entry, const BusValues &values);
	float evaluate() const;
	void apply(AudioBus &bus) const;
};

class AudioBus {
public:
	explicit AudioBus(const BusContext *context) : _context(context) {}
	virtual ~AudioBus();

	/** A bus of the same settings and busses, at its start. */
	virtual AudioBus *clone() const = 0;
	/** Writes up to `frames` frames (stereo, `out` is silent on entry) and returns how many it made; fewer than
	 *  asked for when the bus is over. Called on the mixer's thread. */
	virtual int process(float *out, int frames) = 0;
	/** Goes to a place, in seconds. */
	virtual void seek(double /*seconds*/) {}
	/** The pause of a random bus, which an automation changes. */
	virtual void setCycleDelay(float /*seconds*/) {}
	/** Reads the values the bus follows (on the engine's thread). */
	virtual void update();
	/** The settings, and the values that 'sx' (an index) and 'sid' (an id) in them name. */
	virtual void load(const Common::JSONValue *settings, const BusValues &values);

	/** The volume (as a factor), the pitch and the filters of the bus, with those of its parent or its mixer. */
	void updateValues();
	void addChild(AudioBus *child);

	const AudioBus *_parent = nullptr;
	const BusMixerValues *_mixer = nullptr;  ///< only for a bus that is not in another one
	int _id = -1;                            ///< the id of the object the bus was made from
	Common::Array<AudioBus *> _children;     ///< owned

	// the settings
	float _pitch = 0.0f;     ///< semitones
	float _volumeDb = 0.0f;  ///< decibels
	float _pan = 0.0f;       ///< -1 (left) to 1 (right)
	float _lpf = 0.0f;       ///< 0 to 100
	float _hpf = 0.0f;       ///< 0 to 100
	int _loops = 0;          ///< 0: without end
	bool _looping = false;

	// what updateValues() makes of them
	float _volume = 1.0f;
	float _pitchRatio = 1.0f;
	float _lpfNow = 0.0f;
	float _hpfNow = 0.0f;

	/** The gain the bus had in the last block of its parent, to change it without a click. */
	float _previousGain = 0.0f;

protected:
	/** Copies the settings and the busses of `other` into this bus. */
	void cloneFrom(const AudioBus &other);
	/** A silent buffer of `frames` frames for what a bus of this one renders. */
	float *scratch(int frames);

	const BusContext *_context;

private:
	Common::Array<float> _scratch;
};

/** Adds `frames` frames of `in` to `out` with the gain and the balance, going from `previousGain` to `gain` over
 *  the first frames; `previousGain` becomes `gain`. */
void mixBusFrames(float *out, const float *in, int frames, float gain, float pan, float &previousGain);

/** A second order shelf filter. */
struct BusFilter {
	float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
	float x1[2] = {}, x2[2] = {}, y1[2] = {}, y2[2] = {};

	void setShelf(bool high, float gain, int rate);
	float process(float sample, int channel);
};

/** "sound": a sound file. */
class AudioSourceBus : public AudioBus {
public:
	explicit AudioSourceBus(const BusContext *context) : AudioBus(context) {}
	~AudioSourceBus() override;

	AudioBus *clone() const override;
	int process(float *out, int frames) override;
	void seek(double seconds) override;
	void load(const Common::JSONValue *settings, const BusValues &values) override;

private:
	bool open();
	/** The next frame of the file into `_next`; false at the end (after the loops). */
	bool readFrame();

	Common::SharedPtr<Common::Array<byte> > _data;  ///< the file
	Audio::SeekableAudioStream *_source = nullptr;
	Common::Array<int16> _decoded;
	uint _decodedCount = 0;
	uint _decodedPosition = 0;
	int _loopsDone = 0;
	double _fraction = 0.0;  ///< where the output is between `_current` and `_next`
	float _current[2] = {};
	float _next[2] = {};
	bool _primed = false;
	bool _ended = false;
	BusFilter _lowPass;
	BusFilter _highPass;
};

/** "mix": all the busses at once. */
class MixBus : public AudioBus {
public:
	explicit MixBus(const BusContext *context) : AudioBus(context) {}

	AudioBus *clone() const override;
	int process(float *out, int frames) override;
	void seek(double seconds) override;
	void update() override;
	void load(const Common::JSONValue *settings, const BusValues &values) override;

private:
	/** A part of a blend track: the bus `child` is heard while the value is between `start` and `start + length`. */
	struct Clip {
		int child = -1;
		float start = 0.0f;
		float length = 0.0f;
		bool fadeIn = false;
		bool fadeOut = false;
		float fadeInEnd = 0.0f;     ///< the part of the clip over which it fades in
		float fadeOutStart = 1.0f;  ///< the part of the clip after which it fades out
	};

	struct BlendTrack {
		BusValueRef value;
		Common::Array<Clip> clips;
	};

	Common::Array<BlendTrack> _tracks;
	Common::Array<BusAutomation> _automations;
};

/** "switch": the bus that a value picks (the value 1 is the first one). */
class SwitchBus : public AudioBus {
public:
	explicit SwitchBus(const BusContext *context) : AudioBus(context) {}
	~SwitchBus() override;

	AudioBus *clone() const override;
	int process(float *out, int frames) override;
	void seek(double seconds) override;
	void update() override;
	void load(const Common::JSONValue *settings, const BusValues &values) override;

private:
	/** The index the value picks now, -1: none. */
	int selection() const;
	AudioBus *makeChild(int index);
	/** Starts the bus of the selection anew; false when there is none. */
	bool emitBus();

	BusValueRef _value;
	bool _continuous = false;
	bool _crossFade = false;
	int _crossFadeLength = 0;  ///< milliseconds

	AudioBus *_currentBus = nullptr;
	AudioBus *_nextBus = nullptr;
	int _currentIndex = -1;
	double _elapsed = 0.0;
	double _fadeStart = 0.0;
	bool _fading = false;
	bool _first = true;
	bool _seeked = false;
};

/** "random": one bus after the other. */
class RandomBus : public AudioBus {
public:
	explicit RandomBus(const BusContext *context) : AudioBus(context) {}
	~RandomBus() override;

	AudioBus *clone() const override;
	int process(float *out, int frames) override;
	void load(const Common::JSONValue *settings, const BusValues &values) override;
	void setCycleDelay(float seconds) override {
		_cycleDelay = seconds;
	}

private:
	void startOne();
	void clearPlaying();

	bool _random = true;
	bool _continuous = false;
	int _cycleType = 1;  ///< 1: the pause follows a sound, 2: sounds follow each other, 3: a sound every `_cycleDelay`
	float _cycleDelay = 1.0f;  ///< seconds
	float _delay = 1.0f;       ///< seconds before the first sound
	float _pitchRange = 0.0f;
	float _volumeRange = 0.0f;
	int _dontRepeat = 0;

	Common::Array<AudioBus *> _playing;
	double _elapsed = 0.0;
	bool _first = true;
};

/** "sync": busses at set places of a timeline. */
class SyncBus : public AudioBus {
public:
	explicit SyncBus(const BusContext *context) : AudioBus(context) {}
	~SyncBus() override;

	AudioBus *clone() const override;
	int process(float *out, int frames) override;
	void seek(double seconds) override;
	void update() override;
	void load(const Common::JSONValue *settings, const BusValues &values) override;

private:
	struct Track {
		double position = 0.0;  ///< seconds
		double length = 0.0;
		double offset = 0.0;    ///< where in the bus the clip begins
		int child = -1;
	};

	struct Marker {
		int id = -1;
		double position = 0.0;
		int type = 0;    ///< 0: a place to jump to, 1: a jump to the marker `target`, 2: a jump to the start
		int target = -1;
		int comparison = 0;
		int wanted = 0;
		BusValueRef value;
	};

	struct Playing {
		uint track = 0;
		int wait = 0;  ///< the frames before it begins
		AudioBus *bus = nullptr;
	};

	/** Whether the condition of the marker holds. */
	bool isActive(const Marker &marker) const;
	/** The first jump at or after the present place that is within `seconds`, and where it goes. */
	bool findJump(double seconds, double &at, double &to) const;
	void start(uint track, double offset, int wait);
	void clearPlaying();
	/** Renders `frames` frames from the present place, starting the tracks that begin in them. */
	void render(float *out, int frames);

	Common::Array<Track> _tracks;
	Common::Array<Marker> _markers;
	Common::Array<BusAutomation> _automations;
	Common::Array<Playing> _playing;
	double _position = 0.0;
	int _loopsDone = 0;
};

/** The bus of an object of the game, with its busses; null when it has none that can be made. Reads the sound files. */
AudioBus *busFromObject(const TVisObjRef &object, const BusContext *context);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_SOUNDENGINE_AUDIO_BUS_H
