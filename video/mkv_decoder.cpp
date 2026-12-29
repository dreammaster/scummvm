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

#include "video/mkv_decoder.h"

#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "common/debug.h"
#include "common/ptr.h"
#include "common/queue.h"
#include "common/stream.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "graphics/surface.h"
#include "graphics/yuv_to_rgb.h"
#include "image/codecs/codec.h"

#include "video/mkv/mkvparser.h"

#ifdef USE_TREMOR
#include <tremor/ivorbiscodec.h>
#else
#include <vorbis/codec.h>
#endif

#include <vpx/vpx_decoder.h>
#include <vpx/vp8dx.h>

#ifdef USE_THEORADEC
#include <theora/theoradec.h>
#endif

namespace mkvparser  {

class MkvReader : public mkvparser::IMkvReader {
public:
	MkvReader() { _stream = nullptr; }
	MkvReader(Common::SeekableReadStream *stream);
	virtual ~MkvReader() { Close(); }

	int Open(Common::SeekableReadStream *stream);
	void Close();

	virtual int Read(long long position, long length, unsigned char *buffer);
	virtual int Length(long long *total, long long *available);

private:
	Common::SeekableReadStream *_stream;
};

MkvReader::MkvReader(Common::SeekableReadStream *stream) {
	_stream = stream;
}

int MkvReader::Open(Common::SeekableReadStream *stream) {
	_stream = stream;

	return 0;
}

void MkvReader::Close() {
	_stream = nullptr;
}

int MkvReader::Read(long long position, long length, unsigned char *buffer) {
	if (!_stream)
		return -1;

	if (position > _stream->size() || position < 0)
		return -1;

	if (length <= 0)
		return -1;

	_stream->seek(position);
	if (_stream->read(buffer, length) < (uint32)length)
		return -1;

	return 0;
}

int MkvReader::Length(long long *total, long long *available) {
	if (!_stream)
		return -1;

	if (total)
		*total = _stream->size();

	if (available)
		*available = _stream->size();

	return 0;
}

} // end of namespace mkvparser

namespace Video {

// How far the sound is queued ahead of the next picture
static const uint32 kAudioLeadMs = 1000;

namespace {

/**
 * The three headers in the codec private data of Vorbis and Theora: the number
 * of packets less one, the sizes of the first two, each a run of 255s and a
 * last byte, then the packets.
 */
bool splitXiphHeaders(const byte *data, size_t size, const byte *packets[3], size_t sizes[3]) {
	if (!data || size < 1 || data[0] != 2)
		return false;

	size_t at = 1;

	for (int i = 0; i < 2; i++) {
		byte part;

		sizes[i] = 0;

		do {
			if (at >= size)
				return false;

			part = data[at++];
			sizes[i] += part;
		} while (part == 255);
	}

	if (at + sizes[0] + sizes[1] > size)
		return false;

	sizes[2] = size - at - sizes[0] - sizes[1];
	packets[0] = data + at;
	packets[1] = packets[0] + sizes[0];
	packets[2] = packets[1] + sizes[1];
	return true;
}

void makeOggPacket(ogg_packet &packet, const byte *data, size_t size, int number) {
	memset(&packet, 0, sizeof(packet));
	packet.packet = const_cast<byte *>(data);
	packet.bytes = size;
	packet.b_o_s = number == 0;
	packet.packetno = number;
	packet.granulepos = -1;
}

class PictureDecoder {
public:
	virtual ~PictureDecoder() {}
	virtual bool open(const byte *header, size_t headerSize) = 0;
	/** Decodes a packet. Without a surface the picture is not converted. */
	virtual void decode(const byte *data, uint32 size, Graphics::Surface *surface, const Graphics::PixelFormat &format) = 0;
	virtual void reset() {}
};

/** Converts planes of Y, Cb and Cr; the shifts are those of the chroma planes. */
void convertPlanes(Graphics::Surface &surface, const Graphics::PixelFormat &format, const byte *y, const byte *u, const byte *v,
		int width, int height, int yPitch, int uvPitch, int xShift, int yShift) {
	width &= ~xShift;
	height &= ~yShift;

	if (surface.w != width || surface.h != height || surface.format != format) {
		surface.free();
		surface.create(width, height, format);
	}

	if (xShift && yShift)
		YUVToRGBMan.convert420(&surface, Graphics::YUVToRGBManager::kScaleITU, y, u, v, width, height, yPitch, uvPitch);
	else if (xShift)
		YUVToRGBMan.convert422(&surface, Graphics::YUVToRGBManager::kScaleITU, y, u, v, width, height, yPitch, uvPitch);
	else
		YUVToRGBMan.convert444(&surface, Graphics::YUVToRGBManager::kScaleITU, y, u, v, width, height, yPitch, uvPitch);
}

class VP8Decoder : public PictureDecoder {
public:
	~VP8Decoder() override {
		stop();
	}

	bool open(const byte *, size_t) override {
		_started = vpx_codec_dec_init(&_codec, &vpx_codec_vp8_dx_algo, nullptr, 0) == VPX_CODEC_OK;
		return _started;
	}

	void reset() override {
		stop();
		open(nullptr, 0);
	}

	void decode(const byte *data, uint32 size, Graphics::Surface *surface, const Graphics::PixelFormat &format) override {
		if (!_started || vpx_codec_decode(&_codec, data, size, nullptr, 0) != VPX_CODEC_OK) {
			warning("MKVDecoder: Failed to decode a VP8 frame");
			return;
		}

		vpx_codec_iter_t iter = nullptr;
		vpx_image_t *img;

		while ((img = vpx_codec_get_frame(&_codec, &iter))) {
			if (surface && img->fmt == VPX_IMG_FMT_I420)
				convertPlanes(*surface, format, img->planes[0], img->planes[1], img->planes[2], img->d_w, img->d_h,
				              img->stride[0], img->stride[1], 1, 1);
		}
	}

private:
	void stop() {
		if (_started)
			vpx_codec_destroy(&_codec);

		_started = false;
	}

	vpx_codec_ctx_t _codec;
	bool _started = false;
};

#ifdef USE_THEORADEC
class TheoraPictureDecoder : public PictureDecoder {
public:
	~TheoraPictureDecoder() override {
		if (_context)
			th_decode_free(_context);

		th_comment_clear(&_comment);
		th_info_clear(&_info);
	}

	TheoraPictureDecoder() {
		th_info_init(&_info);
		th_comment_init(&_comment);
	}

	bool open(const byte *header, size_t headerSize) override {
		const byte *packets[3];
		size_t sizes[3];

		if (!splitXiphHeaders(header, headerSize, packets, sizes))
			return false;

		th_setup_info *setup = nullptr;

		for (int i = 0; i < 3; i++) {
			ogg_packet packet;

			makeOggPacket(packet, packets[i], sizes[i], i);

			if (th_decode_headerin(&_info, &_comment, &setup, &packet) < 0) {
				th_setup_free(setup);
				return false;
			}
		}

		_context = th_decode_alloc(&_info, setup);
		th_setup_free(setup);
		return _context != nullptr;
	}

	void decode(const byte *data, uint32 size, Graphics::Surface *surface, const Graphics::PixelFormat &format) override {
		ogg_packet packet;

		makeOggPacket(packet, data, size, ++_packetNumber + 2);

		// A duplicate of the last frame leaves the picture as it is
		if (th_decode_packetin(_context, &packet, nullptr) != 0 || !surface)
			return;

		th_ycbcr_buffer planes;

		if (th_decode_ycbcr_out(_context, planes) != 0)
			return;

		const int xShift = _info.pixel_fmt == TH_PF_444 ? 0 : 1;
		const int yShift = _info.pixel_fmt == TH_PF_420 ? 1 : 0;
		const int x = _info.pic_x & ~xShift;
		const int y = _info.pic_y & ~yShift;

		convertPlanes(*surface, format,
		              planes[0].data + y * planes[0].stride + x,
		              planes[1].data + (y >> yShift) * planes[1].stride + (x >> xShift),
		              planes[2].data + (y >> yShift) * planes[2].stride + (x >> xShift),
		              _info.pic_width, _info.pic_height, planes[0].stride, planes[1].stride, xShift, yShift);
	}

private:
	th_info _info;
	th_comment _comment;
	th_dec_ctx *_context = nullptr;
	int _packetNumber = 0;
};
#endif // USE_THEORADEC

PictureDecoder *createPictureDecoder(const char *codec) {
	if (!codec)
		return nullptr;
	if (!strcmp(codec, "V_VP8"))
		return new VP8Decoder();
#ifdef USE_THEORADEC
	if (!strcmp(codec, "V_THEORA"))
		return new TheoraPictureDecoder();
#endif
	return nullptr;
}

bool isWanted(const mkvparser::Track *track, const Common::StringArray &languages) {
	// The default language of a track is English
	const char *language = track->GetLanguage() ? track->GetLanguage() : "eng";

	for (const Common::String &wanted : languages) {
		if (wanted.equalsIgnoreCase(language))
			return true;
	}

	return false;
}

} // End of anonymous namespace

class MKVDecoder::MKVVideoTrack : public VideoDecoder::VideoTrack {
public:
	MKVVideoTrack(PictureDecoder *decoder, uint16 width, uint16 height, const bool &finished) :
			_decoder(decoder), _width(width), _height(height), _finished(finished),
			_pixelFormat(Image::Codec::getDefaultYUVFormat()), _curFrame(-1), _time(0), _lastTime(0) {}

	~MKVVideoTrack() override {
		_surface.free();
		delete _decoder;
	}

	bool endOfTrack() const override { return _finished && _packets.empty(); }
	uint16 getWidth() const override { return _width; }
	uint16 getHeight() const override { return _height; }
	Graphics::PixelFormat getPixelFormat() const override { return _pixelFormat; }
	bool setOutputPixelFormat(const Graphics::PixelFormat &format) override {
		if (format.bytesPerPixel != 2 && format.bytesPerPixel != 4)
			return false;
		_pixelFormat = format;
		return true;
	}

	int getCurFrame() const override { return _curFrame; }
	uint32 getNextFrameStartTime() const override { return _packets.empty() ? _time : _packets.front()->time; }

	const Graphics::Surface *decodeNextFrame() override {
		if (!_packets.empty())
			decodePacket(&_surface);

		return _surface.getPixels() ? &_surface : nullptr;
	}

	void addPacket(uint32 time, const Common::Array<byte> &data) {
		Common::SharedPtr<Packet> packet(new Packet());

		packet->time = time;
		_lastTime = time;
		packet->data = data;
		_packets.push(packet);
	}

	uint getPacketCount() const { return _packets.size(); }

	/** Whether the last queued packet is at or after the time. */
	bool hasPacketAt(uint32 time) const { return !_packets.empty() && _lastTime >= time; }

	/** Drops the queued packets (a later one is a key frame). */
	void clearPackets() {
		_curFrame += _packets.size();
		_packets.clear();
	}

	/** Decodes all queued packets but the last one, without showing them. */
	void skipPackets() {
		while (_packets.size() > 1)
			decodePacket(nullptr);
	}

	void reset() {
		_packets.clear();
		_decoder->reset();
		_curFrame = -1;
		_time = 0;
		_lastTime = 0;
	}

private:
	struct Packet {
		uint32 time;
		Common::Array<byte> data;
	};

	void decodePacket(Graphics::Surface *surface) {
		Common::SharedPtr<Packet> packet = _packets.pop();

		_time = packet->time;
		_curFrame++;

		// An empty packet repeats the last picture
		if (!packet->data.empty())
			_decoder->decode(packet->data.begin(), packet->data.size(), surface, _pixelFormat);
	}

	PictureDecoder *_decoder;
	uint16 _width;
	uint16 _height;
	const bool &_finished;
	Graphics::PixelFormat _pixelFormat;
	Graphics::Surface _surface;
	Common::Queue<Common::SharedPtr<Packet> > _packets;
	int _curFrame;
	uint32 _time;
	uint32 _lastTime;
};

class MKVDecoder::MKVAudioTrack : public VideoDecoder::AudioTrack {
public:
	MKVAudioTrack(Audio::Mixer::SoundType soundType) : AudioTrack(soundType), _stream(nullptr),
			_vorbis(false), _rate(0), _channels(0), _samples(0), _packetNumber(0) {}

	~MKVAudioTrack() override {
		if (_vorbis) {
			vorbis_block_clear(&_block);
			vorbis_dsp_clear(&_dsp);
			vorbis_info_clear(&_info);
		}

		delete _stream;
	}

	bool open(const mkvparser::AudioTrack *track) {
		const char *codec = track->GetCodecId();

		if (codec && !strcmp(codec, "A_VORBIS")) {
			size_t headerSize = 0;
			const byte *header = track->GetCodecPrivate(headerSize);

			if (!openVorbis(header, headerSize))
				return false;
		} else if (codec && !strcmp(codec, "A_PCM/INT/LIT") && track->GetBitDepth() == 16) {
			_rate = (int)track->GetSamplingRate();
			_channels = (int)track->GetChannels();
		} else {
			return false;
		}

		if (_rate <= 0 || _channels < 1 || _channels > 2)
			return false;

		reset(0);
		return true;
	}

	/** Makes an empty queue that starts at the given time. */
	void reset(uint32 time) {
		delete _stream;
		_stream = Audio::makeQueuingAudioStream(_rate, _channels == 2);
		_samples = (uint64)time * _rate / 1000;

		if (_vorbis)
			vorbis_synthesis_restart(&_dsp);
	}

	/** The time up to which sound is queued. */
	uint32 getQueuedTime() const { return (uint32)(_samples * 1000 / _rate); }

	void finish() { _stream->finish(); }

	void decode(const Common::Array<byte> &data) {
		if (data.empty())
			return;

		if (!_vorbis) {
			const uint32 size = data.size() & ~(2 * _channels - 1);
			byte *buffer = (byte *)malloc(size);

			memcpy(buffer, data.begin(), size);
			queue(buffer, size, Audio::FLAG_16BITS | Audio::FLAG_LITTLE_ENDIAN);
			return;
		}

		ogg_packet packet;

		makeOggPacket(packet, data.begin(), data.size(), _packetNumber++);

		if (vorbis_synthesis(&_block, &packet) != 0 || vorbis_synthesis_blockin(&_dsp, &_block) != 0) {
			warning("MKVDecoder: Vorbis synthesis failed");
			return;
		}

#ifdef USE_TREMOR
		ogg_int32_t **pcm;
#else
		float **pcm;
#endif
		int count;

		while ((count = vorbis_synthesis_pcmout(&_dsp, &pcm)) > 0) {
			const uint32 size = count * _channels * 2;
			int16 *buffer = (int16 *)malloc(size);

			for (int channel = 0; channel < _channels; channel++) {
				for (int i = 0; i < count; i++) {
#ifdef USE_TREMOR
					const int value = pcm[channel][i] >> 9;
#else
					const int value = (int)floor(pcm[channel][i] * 32768.f + 0.5f);
#endif
					buffer[i * _channels + channel] = CLIP(value, -32768, 32767);
				}
			}

			byte flags = Audio::FLAG_16BITS;
#ifdef SCUMM_LITTLE_ENDIAN
			flags |= Audio::FLAG_LITTLE_ENDIAN;
#endif
			queue((byte *)buffer, size, flags);
			vorbis_synthesis_read(&_dsp, count);
		}
	}

protected:
	Audio::AudioStream *getAudioStream() const override { return _stream; }

private:
	bool openVorbis(const byte *header, size_t headerSize) {
		const byte *packets[3];
		size_t sizes[3];

		if (!splitXiphHeaders(header, headerSize, packets, sizes))
			return false;

		vorbis_comment comment;

		vorbis_info_init(&_info);
		vorbis_comment_init(&comment);

		bool valid = true;

		for (int i = 0; i < 3 && valid; i++) {
			ogg_packet packet;

			makeOggPacket(packet, packets[i], sizes[i], i);
			valid = vorbis_synthesis_headerin(&_info, &comment, &packet) == 0;
		}

		vorbis_comment_clear(&comment);

		if (!valid || vorbis_synthesis_init(&_dsp, &_info) != 0) {
			vorbis_info_clear(&_info);
			return false;
		}

		vorbis_block_init(&_dsp, &_block);
		_vorbis = true;
		_rate = _info.rate;
		_channels = _info.channels;
		_packetNumber = 3;
		return true;
	}

	void queue(byte *buffer, uint32 size, byte flags) {
		if (_channels == 2)
			flags |= Audio::FLAG_STEREO;

		_samples += size / (2 * _channels);
		_stream->queueBuffer(buffer, size, DisposeAfterUse::YES, flags);
	}

	Audio::QueuingAudioStream *_stream;
	bool _vorbis;
	vorbis_info _info;
	vorbis_dsp_state _dsp;
	vorbis_block _block;
	int _rate;
	int _channels;
	uint64 _samples;
	int _packetNumber;
};

MKVDecoder::MKVDecoder() : _fileStream(nullptr), _reader(nullptr), _segment(nullptr), _cluster(nullptr),
		_blockEntry(nullptr), _videoTrack(nullptr), _audioTrack(nullptr), _videoNumber(-1), _audioNumber(-1),
		_finished(false) {
}

MKVDecoder::~MKVDecoder() {
	close();
}

bool MKVDecoder::loadStream(Common::SeekableReadStream *stream) {
	close();

	_fileStream = stream;
	_reader = new mkvparser::MkvReader(stream);

	long long pos = 0;
	mkvparser::EBMLHeader ebmlHeader;

	if (ebmlHeader.Parse(_reader, pos) < 0 || mkvparser::Segment::CreateInstance(_reader, pos, _segment) != 0 ||
	    !_segment || _segment->Load() < 0 || !_segment->GetTracks()) {
		warning("MKVDecoder: Not a Matroska file");
		close();
		return false;
	}

	const mkvparser::Tracks *tracks = _segment->GetTracks();
	const mkvparser::Track *audio = nullptr;
	long subtitles = -1;

	for (unsigned long i = 0; i < tracks->GetTracksCount(); i++) {
		const mkvparser::Track *track = tracks->GetTrackByIndex(i);

		if (!track)
			continue;

		if (track->GetType() == mkvparser::Track::kVideo && !_videoTrack) {
			PictureDecoder *decoder = createPictureDecoder(track->GetCodecId());
			size_t headerSize = 0;
			const byte *header = track->GetCodecPrivate(headerSize);

			if (!decoder || !decoder->open(header, headerSize)) {
				warning("MKVDecoder: Unsupported video codec '%s'", track->GetCodecId());
				delete decoder;
				continue;
			}

			const mkvparser::VideoTrack *video = static_cast<const mkvparser::VideoTrack *>(track);

			_videoNumber = track->GetNumber();
			_videoTrack = new MKVVideoTrack(decoder, video->GetWidth(), video->GetHeight(), _finished);
			addTrack(_videoTrack);
		} else if (track->GetType() == mkvparser::Track::kAudio) {
			if (!audio || (!isWanted(audio, _audioLanguages) && isWanted(track, _audioLanguages)))
				audio = track;
		} else if (track->GetType() == mkvparser::Track::kSubtitle) {
			const char *codec = track->GetCodecId();

			if (subtitles < 0 && codec && !strncmp(codec, "S_TEXT/", 7) && isWanted(track, _subtitleLanguages))
				subtitles = track->GetNumber();
		}
	}

	if (!_videoTrack) {
		warning("MKVDecoder: No video that can be decoded");
		close();
		return false;
	}

	if (audio) {
		MKVAudioTrack *track = new MKVAudioTrack(getSoundType());

		if (track->open(static_cast<const mkvparser::AudioTrack *>(audio))) {
			_audioTrack = track;
			_audioNumber = audio->GetNumber();
			addTrack(_audioTrack);
		} else {
			warning("MKVDecoder: Unsupported audio codec '%s'", audio->GetCodecId());
			delete track;
		}
	}

	if (subtitles >= 0)
		loadSubtitles(subtitles);

	_cluster = _segment->GetFirst();
	_blockEntry = nullptr;
	readNextPacket();
	return true;
}

void MKVDecoder::close() {
	VideoDecoder::close();

	delete _segment;
	_segment = nullptr;
	delete _reader;
	_reader = nullptr;
	delete _fileStream;
	_fileStream = nullptr;

	_cluster = nullptr;
	_blockEntry = nullptr;
	_videoTrack = nullptr;
	_audioTrack = nullptr;
	_videoNumber = _audioNumber = -1;
	_finished = false;
	_subtitles.clear();
}

Audio::Timestamp MKVDecoder::getDuration() const {
	const long long duration = _segment && _segment->GetInfo() ? _segment->GetInfo()->GetDuration() : -1;

	return Audio::Timestamp(duration > 0 ? (uint32)(duration / 1000000) : 0, 1000);
}

const mkvparser::BlockEntry *MKVDecoder::nextBlockEntry() {
	while (_cluster && !_cluster->EOS()) {
		const mkvparser::BlockEntry *entry = nullptr;
		const long result = _blockEntry ? _cluster->GetNext(_blockEntry, entry) : _cluster->GetFirst(entry);

		if (result < 0)
			break;

		if (entry && !entry->EOS()) {
			_blockEntry = entry;
			return entry;
		}

		_cluster = _segment->GetNext(_cluster);
		_blockEntry = nullptr;
	}

	_cluster = nullptr;
	return nullptr;
}

bool MKVDecoder::demuxBlock(uint32 skipTo) {
	const mkvparser::BlockEntry *entry = nextBlockEntry();

	if (!entry) {
		_finished = true;

		if (_audioTrack)
			_audioTrack->finish();

		return false;
	}

	const mkvparser::Block *block = entry->GetBlock();
	const long number = (long)block->GetTrackNumber();

	if (number != _videoNumber && number != _audioNumber)
		return true;

	const uint32 time = (uint32)(MAX<long long>(0, block->GetTime(_cluster)) / 1000000);
	Common::Array<byte> data;

	for (int i = 0; i < block->GetFrameCount(); i++) {
		const mkvparser::Block::Frame &frame = block->GetFrame(i);

		data.resize(frame.len);

		if (frame.len > 0 && frame.Read(_reader, data.begin()) < 0)
			continue;

		if (number == _videoNumber) {
			if (time <= skipTo && block->IsKey())
				_videoTrack->clearPackets();

			_videoTrack->addPacket(time, data);
		} else if (time >= skipTo) {
			_audioTrack->decode(data);
		}
	}

	return true;
}

void MKVDecoder::readNextPacket() {
	if (!_videoTrack)
		return;

	// The start time of the next picture has to be known, and the sound has to
	// be ahead of it, or the clock that follows the sound would stop
	while (!_finished && (_videoTrack->getPacketCount() < 2 ||
	       (_audioTrack && _audioTrack->getQueuedTime() < _videoTrack->getNextFrameStartTime() + kAudioLeadMs))) {
		if (!demuxBlock(0))
			break;
	}
}

bool MKVDecoder::seekIntern(const Audio::Timestamp &time) {
	const uint32 target = time.msecs();

	_cluster = _segment->GetFirst();
	_blockEntry = nullptr;
	_finished = false;
	_videoTrack->reset();

	if (_audioTrack)
		_audioTrack->reset(target);

	// Gather the packets from the last key frame before the time
	while (!_videoTrack->hasPacketAt(target)) {
		if (!demuxBlock(target))
			break;

		if (_videoTrack->getPacketCount() > 1024)
			_videoTrack->skipPackets();
	}

	_videoTrack->skipPackets();
	readNextPacket();
	return true;
}

void MKVDecoder::loadSubtitles(long trackNumber) {
	const long long scale = _segment->GetInfo() ? _segment->GetInfo()->GetTimeCodeScale() : 1000000;

	_cluster = _segment->GetFirst();
	_blockEntry = nullptr;

	const mkvparser::BlockEntry *entry;

	while ((entry = nextBlockEntry())) {
		const mkvparser::Block *block = entry->GetBlock();

		if (block->GetTrackNumber() != trackNumber || entry->GetKind() != mkvparser::BlockEntry::kBlockGroup ||
		    block->GetFrameCount() < 1)
			continue;

		const mkvparser::Block::Frame &frame = block->GetFrame(0);
		Common::Array<byte> data(frame.len);

		if (frame.len <= 0 || frame.Read(_reader, data.begin()) < 0)
			continue;

		const long long duration = static_cast<const mkvparser::BlockGroup *>(entry)->GetDurationTimeCode();
		Subtitle subtitle;

		subtitle.start = (uint32)(block->GetTime(_cluster) / 1000000);
		subtitle.end = subtitle.start + (uint32)(MAX<long long>(0, duration) * scale / 1000000);
		subtitle.text = Common::String((const char *)data.begin(), data.size());
		_subtitles.push_back(subtitle);
	}
}

} // End of namespace Video
