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

#include "common/memstream.h"
#include "common/mutex.h"
#include "common/ptr.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "audio/audiostream.h"
#include "audio/mixer.h"
#include "audio/decoders/opus.h"
#include "audio/decoders/vorbis.h"
#include "audio/decoders/wave.h"

#include "visionnaire/baselib/file.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/soundengine/t_sound_stream.h"

namespace Visionnaire {

namespace {

/** A sound of the game on a channel of the mixer. The mixer reads from it in its own thread. */
class TMixedSoundStream : public TSoundStream, public Audio::AudioStream {
public:
	TMixedSoundStream(Audio::SeekableAudioStream *source, bool loop, Audio::Mixer::SoundType type) :
			_source(source), _type(type), _loop(loop) {
		Play();
	}

	~TMixedSoundStream() override {
		g_system->getMixer()->stopHandle(_handle);
	}

	// Audio::AudioStream
	int readBuffer(int16 *buffer, const int numSamples) override {
		Common::StackLock lock(_mutex);
		const int channels = isStereo() ? 2 : 1;
		int made = 0;

		while (made < numSamples && !_ended) {
			const int count = _source->readBuffer(buffer + made, numSamples - made);

			if (count > 0) {
				measure(buffer + made, count);
				made += count;
				_position += count / channels;
			} else if (_loop && _position > 0) {
				_source->rewind();
				_position = 0;
			} else {
				_ended = true;
			}
		}

		return made;
	}

	bool isStereo() const override {
		return _source->isStereo();
	}

	int getRate() const override {
		return _source->getRate();
	}

	bool endOfData() const override {
		Common::StackLock lock(_mutex);

		return _ended;
	}

	// TSoundStream
	void Play() override {
		if (!_playing) {
			_playing = true;
			g_system->getMixer()->pauseHandle(_handle, false);
		}

		startChannel();
	}

	void Pause() override {
		if (_playing) {
			_playing = false;
			g_system->getMixer()->pauseHandle(_handle, true);
		}
	}

	void Stop() override {
		_playing = false;
		g_system->getMixer()->stopHandle(_handle);
		seekTo(0);
	}

	bool IsPlaying() const override {
		return _playing && !HasEnded();
	}

	bool HasEnded() const override {
		return endOfData();
	}

	void SetGain(float gain) override {
		_volume = static_cast<byte>(CLIP(gain, 0.0f, 1.0f) * Audio::Mixer::kMaxChannelVolume + 0.5f);
		g_system->getMixer()->setChannelVolume(_handle, _volume);
	}

	void SetPan(float pan) override {
		_balance = static_cast<int8>(CLIP(pan, -1.0f, 1.0f) * 127.0f);
		g_system->getMixer()->setChannelBalance(_handle, _balance);
	}

	bool IsLoop() const override {
		return _loop;
	}

	void SetLoop(bool loop) override {
		Common::StackLock lock(_mutex);

		_loop = loop;
	}

	int GetOffset() const override {
		Common::StackLock lock(_mutex);

		return static_cast<int>(_position * 1000 / getRate());
	}

	void SetOffset(int milliseconds) override {
		seekTo(milliseconds);

		// (the channel of a sound that was over is gone)
		if (_playing)
			startChannel();
	}

	int GetDuration() const override {
		return _source->getLength().msecs();
	}

	float GetSampleAverage() const override {
		Common::StackLock lock(_mutex);

		return _sampleAverage;
	}

private:
	/** Gives the sound a channel, unless it has one or is over. */
	void startChannel() {
		Audio::Mixer *mixer = g_system->getMixer();

		if (!HasEnded() && !mixer->isSoundHandleActive(_handle))
			mixer->playStream(_type, &_handle, this, -1, _volume, _balance, DisposeAfterUse::NO);
	}

	void seekTo(int milliseconds) {
		Common::StackLock lock(_mutex);

		_ended = false;
		_source->seek(MAX(milliseconds, 0));
		_position = static_cast<int64>(MAX(milliseconds, 0)) * getRate() / 1000;
	}

	/** The average volume, of a sixtieth of a second at a time. */
	void measure(const int16 *samples, int count) {
		const int window = getRate() * (isStereo() ? 2 : 1) / 60;

		for (int i = 0; i < count; i++) {
			_sum += ABS<int>(samples[i]);

			if (++_summed >= window) {
				_sampleAverage = _sum / 32768.0f / _summed;
				_sum = 0.0f;
				_summed = 0;
			}
		}
	}

	Common::ScopedPtr<Audio::SeekableAudioStream> _source;
	Common::Mutex _mutex;               // for what the mixer's thread uses too
	Audio::SoundHandle _handle;
	const Audio::Mixer::SoundType _type;
	byte _volume = 0;                   // (silent until it is given a volume)
	int8 _balance = 0;
	bool _playing = false;
	bool _loop;
	bool _ended = false;
	int64 _position = 0;                // frames
	float _sum = 0.0f;
	int _summed = 0;
	float _sampleAverage = 0.0f;
};

Audio::Mixer::SoundType getMixerType(TSoundTypeEnum type) {
	switch (type) {
	case TSoundTypeEnum::kMusic:
		return Audio::Mixer::kMusicSoundType;
	case TSoundTypeEnum::kSpeech:
		return Audio::Mixer::kSpeechSoundType;
	default:
		return Audio::Mixer::kSFXSoundType;
	}
}

} // End of anonymous namespace

Audio::SeekableAudioStream *makeSoundSource(Common::SeekableReadStream *stream) {
	// The first packet of an Ogg file begins with "OpusHead" or with 1 and "vorbis"
	const uint32 kPacket = 0x1C;
	const uint32 tag = stream->readUint32BE();

	stream->seek(kPacket);

	const bool opus = stream->readByte() == 'O';

	stream->seek(0);

	if (tag == MKTAG('R', 'I', 'F', 'F'))
		return Audio::makeWAVStream(stream, DisposeAfterUse::YES);

	if (tag == MKTAG('O', 'g', 'g', 'S')) {
		if (!opus)
			return Audio::makeVorbisStream(stream, DisposeAfterUse::YES);

#ifdef USE_OPUS
		return Audio::makeOpusStream(stream, DisposeAfterUse::YES);
#else
		warning("This build of ScummVM cannot play Opus sounds");
#endif
	}

	delete stream;
	return nullptr;
}

TSoundStream *createFileSoundStream(const wxFileName &file, bool loop, TSoundTypeEnum type) {
	TFile input;
	TMemoryBuffer data;

	if (!TComposedFileManager::Open(input, file))
		return nullptr;

	input.ReadToBuf(data, 0);

	if (!data.GetLen())
		return nullptr;

	byte *copy = static_cast<byte *>(malloc(data.GetLen()));

	memcpy(copy, data.GetData(), data.GetLen());

	Audio::SeekableAudioStream *source = makeSoundSource(new Common::MemoryReadStream(copy, data.GetLen(), DisposeAfterUse::YES));

	return source ? new TMixedSoundStream(source, loop, getMixerType(type)) : nullptr;
}

} // End of namespace Visionnaire
