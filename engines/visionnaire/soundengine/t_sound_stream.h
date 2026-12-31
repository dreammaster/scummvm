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

#ifndef VISIONNAIRE_SOUNDENGINE_T_SOUND_STREAM_H
#define VISIONNAIRE_SOUNDENGINE_T_SOUND_STREAM_H

// What the sound engines of both versions (v501/, v503/) need of the stream of a sound.

#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Audio {
class SeekableAudioStream;
}

namespace Common {
class SeekableReadStream;
}

namespace Visionnaire {

/** What the engine needs of the stream of a sound (the OpenAL source and its buffers in the original). */
class TSoundStream {
public:
	virtual ~TSoundStream() {}

	/** The stream plays (from the place it is at). */
	virtual void Play() = 0;
	virtual void Pause() = 0;
	virtual void Stop() = 0;
	/** Whether it plays now (not paused or stopped). */
	virtual bool IsPlaying() const = 0;
	/** Whether the sound is over: it has been played to its end (and does not loop). */
	virtual bool HasEnded() const = 0;
	/** The volume (0 to 1) and the place of the sound between the speakers (-1 to 1). */
	virtual void SetGain(float gain) = 0;
	virtual void SetPan(float pan) = 0;
	virtual bool IsLoop() const = 0;
	virtual void SetLoop(bool loop) = 0;
	/** Milliseconds. */
	virtual int GetOffset() const = 0;
	virtual void SetOffset(int milliseconds) = 0;
	virtual int GetDuration() const = 0;
	/** The average volume of the samples that play now. */
	virtual float GetSampleAverage() const = 0;
};

/** The decoder of an Ogg (Opus or Vorbis) or wave file, which takes over `stream`; null for anything else. */
Audio::SeekableAudioStream *makeSoundSource(Common::SeekableReadStream *stream);

/** The stream that decodes a file of the game's data and mixes it (t_sound_streams.cpp); null: the file cannot be played. */
TSoundStream *createFileSoundStream(const wxFileName &file, bool loop, TSoundTypeEnum type);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_SOUNDENGINE_T_SOUND_STREAM_H
