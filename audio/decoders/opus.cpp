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

// The headers of opusfile need the C library
#define FORBIDDEN_SYMBOL_ALLOW_ALL

#include "audio/decoders/opus.h"

#ifdef USE_OPUS

#include "common/ptr.h"
#include "common/stream.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "audio/audiostream.h"

#include <opusfile.h>

namespace Audio {

static const int kOpusRate = 48000;

static int opusRead(void *source, unsigned char *ptr, int size) {
	return ((Common::SeekableReadStream *)source)->read(ptr, size);
}

static int opusSeek(void *source, opus_int64 offset, int whence) {
	return ((Common::SeekableReadStream *)source)->seek(offset, whence) ? 0 : -1;
}

static opus_int64 opusTell(void *source) {
	return ((Common::SeekableReadStream *)source)->pos();
}

class OpusStream : public SeekableAudioStream {
public:
	OpusStream(Common::SeekableReadStream *stream, DisposeAfterUse::Flag dispose);
	~OpusStream() override;

	bool isValid() const { return _file != nullptr; }

	int readBuffer(int16 *buffer, const int numSamples) override;
	bool isStereo() const override { return _channels == 2; }
	int getRate() const override { return kOpusRate; }
	bool endOfData() const override { return _ended && _pos >= _count; }
	bool seek(const Timestamp &where) override;
	Timestamp getLength() const override { return _length; }

private:
	void refill();

	Common::DisposablePtr<Common::SeekableReadStream> _stream;
	OggOpusFile *_file;
	Timestamp _length;
	int _channels;
	bool _ended;
	int _pos;
	int _count;
	int16 _buffer[5760 * 2];	// the longest packet, 120 ms
};

OpusStream::OpusStream(Common::SeekableReadStream *stream, DisposeAfterUse::Flag dispose) :
		_stream(stream, dispose), _file(nullptr), _length(0, kOpusRate), _channels(1),
		_ended(false), _pos(0), _count(0) {
	const OpusFileCallbacks callbacks = { opusRead, opusSeek, opusTell, nullptr };
	int error = 0;

	_file = op_open_callbacks(stream, &callbacks, nullptr, 0, &error);

	if (!_file) {
		warning("Could not create Opus stream (%d)", error);
		return;
	}

	// More than two channels are mixed down
	_channels = MIN(op_channel_count(_file, -1), 2);

	const ogg_int64_t total = op_pcm_total(_file, -1);

	if (total > 0)
		_length = Timestamp(0, (int)total, kOpusRate);
}

OpusStream::~OpusStream() {
	if (_file)
		op_free(_file);
}

void OpusStream::refill() {
	int frames;

	_pos = _count = 0;

	// A hole in the data can be read past
	do {
		if (_channels == 2)
			frames = op_read_stereo(_file, _buffer, ARRAYSIZE(_buffer));
		else
			frames = op_read(_file, _buffer, ARRAYSIZE(_buffer), nullptr);
	} while (frames == OP_HOLE);

	if (frames > 0) {
		_count = frames * _channels;
	} else {
		if (frames < 0)
			warning("Error reading from Opus stream (%d)", frames);
		_ended = true;
	}
}

int OpusStream::readBuffer(int16 *buffer, const int numSamples) {
	int samples = 0;

	while (samples < numSamples) {
		if (_pos >= _count) {
			if (_ended)
				break;
			refill();
			continue;
		}

		const int length = MIN(numSamples - samples, _count - _pos);

		memcpy(buffer + samples, _buffer + _pos, length * sizeof(int16));
		samples += length;
		_pos += length;
	}

	return samples;
}

bool OpusStream::seek(const Timestamp &where) {
	const int frame = convertTimeToStreamPos(where, kOpusRate, false).totalNumberOfFrames();

	_pos = _count = 0;
	_ended = op_pcm_seek(_file, frame) != 0;

	return !_ended;
}

SeekableAudioStream *makeOpusStream(
	Common::SeekableReadStream *stream,
	DisposeAfterUse::Flag disposeAfterUse) {
	OpusStream *s = new OpusStream(stream, disposeAfterUse);

	if (!s->isValid()) {
		delete s;
		return nullptr;
	}

	return s;
}

} // End of namespace Audio

#endif // #ifdef USE_OPUS
