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

#ifndef VISIONNAIRE_SOUNDENGINE_AUDIO_DATA_SOURCE_H
#define VISIONNAIRE_SOUNDENGINE_AUDIO_DATA_SOURCE_H

// The source is made from the bytes of a sound file by AudioDataSource::TestOpen(), which looks at the first
// bytes: "OggS" with an Opus header is an Ogg Opus, other "OggS" an Ogg Vorbis, "RIFF" a wave, anything else
// FFmpeg's.

struct OggOpusFile;
struct OggVorbis_File;

#include "common/scummsys.h"

namespace Visionnaire {

namespace soundengine {

class AudioDataSource {
public:
	virtual ~AudioDataSource() {
	}

	/** Opens the file in memory (`data` stays valid as long as the source lives). */
	virtual bool Open(char *data, size_t size) = 0;
	/** Decodes up to `size` bytes of 16 bit samples into `buffer`: the bytes made, or a negative error of the decoder. */
	virtual int FillBuffer(char *buffer, size_t size) = 0;
	/** The length and the position, in milliseconds. */
	virtual int GetDuration() = 0;
	virtual int GetOffset() = 0;
	/** Goes to a position in milliseconds. */
	virtual int Seek(int milliseconds) = 0;

	int GetChannels() const {
		return _channels;
	}
	int GetSampleRate() const {
		return _sampleRate;
	}
	/** The OpenAL format of the samples (AL_FORMAT_MONO16 0x1101, AL_FORMAT_STEREO16 0x1103, the multichannel ones of the
	 *  extension), -1 for a number of channels that is not supported. */
	int GetFormat() const {
		return _format;
	}
	int GetBytesPerSample() const {
		return _bytesPerSample;
	}

	/** The source for the sound file in `data`. The source is the caller's to delete. */
	static AudioDataSource *TestOpen(char *data, size_t size);

protected:
	int _channels = 0;
	int _sampleRate = 0;
	int _format = 0;
	int _bytesPerSample = 0;
};

/** An Ogg Opus file (always 48000 Hz, 16 bit). */
class AudioDataSourceOggOpus : public AudioDataSource {
public:
	AudioDataSourceOggOpus() = default;
	~AudioDataSourceOggOpus() override;

	bool Open(char *data, size_t size) override;
	int FillBuffer(char *buffer, size_t size) override;
	int GetDuration() override;
	int GetOffset() override;
	int Seek(int milliseconds) override;

private:
	OggOpusFile *_file = nullptr;
};

/** An Ogg Vorbis file (at the rate the file has, 16 bit). */
class AudioDataSourceOggVorbis : public AudioDataSource {
public:
	AudioDataSourceOggVorbis() = default;
	~AudioDataSourceOggVorbis() override;

	bool Open(char *data, size_t size) override;
	int FillBuffer(char *buffer, size_t size) override;
	int GetDuration() override;
	int GetOffset() override;
	int Seek(int milliseconds) override;

	// (the memory the file is read from, for the callbacks of libvorbisfile)
	const char *_data = nullptr;
	size_t _size = 0;
	size_t _position = 0;

private:
	OggVorbis_File *_file = nullptr;
};

} // End of namespace soundengine

} // End of namespace Visionnaire

#endif // VISIONNAIRE_SOUNDENGINE_AUDIO_DATA_SOURCE_H
