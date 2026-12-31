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

#ifndef VISIONNAIRE_SOUNDENGINE_AUDIO_BUS_MANAGER_H
#define VISIONNAIRE_SOUNDENGINE_AUDIO_BUS_MANAGER_H

// The audio busses that are playing, each on a channel of the mixer, and the mixer busses.

#include "common/array.h"
#include "common/mutex.h"
#include "common/random.h"
#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/soundengine/audio_bus.h"
#include "visionnaire/soundengine/t_sound_manager.h"

namespace Visionnaire {

/** A mixer bus (the bus kind "mixer"): volume, pitch, balance and filters for every sound that goes through it,
 *  on top of those of the mixer it is in. The four at the top take the general volumes. */
struct BusMixer {
	TVisObjRef object;
	BusMixer *parent = nullptr;
	int master = -1;  ///< which general volume: 0 music, 1 sounds, 2 speech, 3 movies

	// its settings
	float volumeDb = 0.0f;
	float pitch = 0.0f;
	float pan = 0.0f;
	float lpf = 0.0f;
	float hpf = 0.0f;

	/** With the mixers above and the general volume: what a bus goes through. */
	BusMixerValues values;
	/** The volume of the settings alone, without the general volume: for the sounds that have it already. */
	float settingsGain = 1.0f;
};

/**
 * A bus that is active, with its fades. The mixer reads from it in its own thread: what it shares with the engine
 * is guarded by the mutex of the manager, which must not be held while the mixer is called.
 */
class AudioBusBridge : public Audio::AudioStream {
public:
	/** Takes over `bus`. */
	AudioBusBridge(Common::Mutex &mutex, int rate, const TVisObjRef &object, AudioBus *bus, const BusMixer *mixer);
	~AudioBusBridge() override;

	void start(Audio::Mixer::SoundType type);

	// Audio::AudioStream
	int readBuffer(int16 *buffer, const int numSamples) override;
	bool isStereo() const override {
		return true;
	}
	int getRate() const override {
		return _rate;
	}
	bool endOfData() const override;

	// The rest is called with the mutex held

	/** Fades in or out over `milliseconds` (at once for 0) on the curve: 1 square root, 2 square, 3 the sixth power,
	 *  else a line. */
	void fade(int curve, int milliseconds, bool out);

	const TVisObjRef &object() const {
		return _object;
	}
	AudioBus &bus() {
		return *_bus;
	}

	bool _finished = false;
	bool _fadingOut = false;
	bool _paused = false;
	bool _activatedByScene = false;
	float _listenerGain = 1.0f;  ///< the volume of the whole engine

private:
	float fadeGain() const;
	/** Renders the next block. */
	void render();

	Common::Mutex &_mutex;
	const int _rate;
	TVisObjRef _object;
	AudioBus *_bus;
	const BusMixer *_mixer;
	Audio::SoundHandle _handle;

	int _fadeCurve = 0;
	int64 _fadeFrames = 0;
	int64 _fadeElapsed = 0;

	float _previousGain = 0.0f;
	Common::Array<float> _block;
	Common::Array<float> _made;
	int _blockPosition = kBusBlockFrames;  ///< the frames of the block that have gone out
};

class AudioBusManager {
public:
	AudioBusManager();
	~AudioBusManager();

	/** Reads the mixer busses of the game (and stops the busses that play). */
	void loadMixers(const TVisObjRef &game);
	/** The general volumes (percent) and whether all is muted. */
	void setVolumes(int music, int sound, int speech, int movie, int global, bool muted);

	/** The busses of a scene: those that play already go on, those of the scene before fade out, new ones fade in. */
	void activate(TVList *busses);
	void fadeIn(const TVisObjRef &bus, int curve, int milliseconds);
	void fadeOut(const TVisObjRef &bus, int curve, int milliseconds);
	/** Reads the values the busses follow and lets go of those that are over; once a frame. */
	void update();
	void setPaused(bool paused);
	/** Stops and lets go of every bus. */
	void clear();

	/** The volume (a factor) that the mixer busses give an ordinary sound of the kind that is on the bus `bus`
	 *  (a bus, a character, or nothing). */
	float mixerGain(const TVisObjRef &bus, TSoundTypeEnum type) const;

private:
	BusMixer *findMixer(const TVisObjRef &object) const;
	void updateMixer(BusMixer &mixer);
	void updateMixers();
	void clearMixers();
	AudioBusBridge *findBridge(const TVisObjRef &object);
	void add(const TVisObjRef &object, bool byScene, int curve, int milliseconds);

	Common::Mutex _mutex;
	Common::RandomSource _random;
	Common::HashMap<int, Common::Array<int> > _histories;
	BusContext _context;
	Common::Array<BusMixer *> _mixers;  // a mixer comes after its parent
	Common::Array<AudioBusBridge *> _active;
	TVisObjRef _game;

	int _volumes[5] = { 100, 100, 100, 100, 100 };  // music, sounds, speech, movies, the whole engine
	bool _muted = false;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_SOUNDENGINE_AUDIO_BUS_MANAGER_H
