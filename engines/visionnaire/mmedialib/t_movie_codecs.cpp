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

#include "visionnaire/mmedialib/t_movie_codecs.h"

#include <algorithm>
#include <cstring>

#include "vpx/vp8dx.h"
#include "vpx/vpx_decoder.h"

#include <theora/theoradec.h>
#include <vorbis/codec.h>

#include <neaacdec.h>

#include "wels/codec_api.h"

namespace Visionnaire {

namespace {

/** The headers in the codec private data of a Vorbis or Theora track have the lacing of Xiph: the number of packets less one, the
 *  sizes of all but the last (each a run of 255s and a last byte), then the packets. Gives the position and the size of each; false
 *  when the data are not three packets. */
bool splitXiphHeaders(const std::vector<uint8_t> &data, size_t offsets[3], size_t sizes[3]) {
	if (data.empty() || data[0] != 2)
		return false;

	size_t at = 1;

	sizes[0] = sizes[1] = sizes[2] = 0;

	for (int i = 0; i < 2; i++) {
		uint8_t part;

		do {
			if (at >= data.size())
				return false;

			part = data[at++];
			sizes[i] += part;
		} while (part == 255);
	}

	if (at + sizes[0] + sizes[1] > data.size())
		return false;

	sizes[2] = data.size() - at - sizes[0] - sizes[1];
	offsets[0] = at;
	offsets[1] = at + sizes[0];
	offsets[2] = at + sizes[0] + sizes[1];
	return true;
}

class TVp8Decoder : public TVideoDecoder {
public:
	~TVp8Decoder() override {
		stop();
	}

	bool Open(const TMatroskaFile::Track &track) override {
		_width = track._width;
		_height = track._height;
		return start();
	}

	int GetWidth() const override {
		return _width;
	}

	int GetHeight() const override {
		return _height;
	}

	bool Decode(const std::vector<uint8_t> &data, long long timeMs) override {
		if (vpx_codec_decode(&_codec, data.data(), static_cast<unsigned int>(data.size()), nullptr, 0) != VPX_CODEC_OK)
			return false;

		_timeMs = timeMs;
		_pending = true;
		return true;
	}

	bool GetImage(TMovieImage &image, bool) override {
		if (!_pending)
			return false;

		_pending = false;

		vpx_codec_iter_t iterator = nullptr;
		const vpx_image_t *picture = vpx_codec_get_frame(&_codec, &iterator);

		if (!picture || picture->fmt != VPX_IMG_FMT_I420)
			return false;

		image._width = static_cast<int>(picture->d_w);
		image._height = static_cast<int>(picture->d_h);

		for (int i = 0; i < 3; i++) {
			image._planes[i] = picture->planes[i];
			image._strides[i] = picture->stride[i];
		}

		image._chromaShiftX = 1;
		image._chromaShiftY = 1;
		image._timeMs = _timeMs;
		return true;
	}

	void Reset() override {
		stop();
		start();
	}

private:
	bool start() {
		std::memset(&_codec, 0, sizeof(_codec));

		if (vpx_codec_dec_init(&_codec, vpx_codec_vp8_dx(), nullptr, 0) != VPX_CODEC_OK)
			return false;

		_started = true;
		_pending = false;
		return true;
	}

	void stop() {
		if (_started)
			vpx_codec_destroy(&_codec);

		_started = false;
	}

	vpx_codec_ctx_t _codec;
	bool _started = false;
	bool _pending = false;
	long long _timeMs = 0;
	int _width = 0;
	int _height = 0;
};

// Theora (libtheora, the decoder only)
class TTheoraDecoder : public TVideoDecoder {
public:
	~TTheoraDecoder() override {
		stop();
	}

	bool Open(const TMatroskaFile::Track &track) override {
		stop();

		size_t offsets[3], sizes[3];

		if (!splitXiphHeaders(track._codecPrivate, offsets, sizes))
			return false;

		th_info_init(&_info);
		th_comment_init(&_comment);
		_started = true;

		for (int i = 0; i < 3; i++) {
			ogg_packet packet;

			std::memset(&packet, 0, sizeof(packet));
			packet.packet = const_cast<unsigned char *>(&track._codecPrivate[offsets[i]]);
			packet.bytes = static_cast<long>(sizes[i]);
			packet.b_o_s = (i == 0);
			packet.packetno = i;

			// (more than 0: a header that is not the last)
			if (th_decode_headerin(&_info, &_comment, &_setup, &packet) < 0) {
				stop();
				return false;
			}
		}

		return makeContext();
	}

	int GetWidth() const override {
		return static_cast<int>(_info.pic_width);
	}

	int GetHeight() const override {
		return static_cast<int>(_info.pic_height);
	}

	bool Decode(const std::vector<uint8_t> &data, long long timeMs) override {
		if (!_context)
			return false;

		ogg_packet packet;
		ogg_int64_t position = 0;

		std::memset(&packet, 0, sizeof(packet));
		packet.packet = const_cast<unsigned char *>(data.data());
		packet.bytes = static_cast<long>(data.size());
		packet.granulepos = -1;
		packet.packetno = _packet++;

		int result = th_decode_packetin(_context, &packet, &position);

		// (a repeated picture, TH_DUPFRAME, is the last one again: it still is a picture of its time)
		if (result != 0 && result != TH_DUPFRAME)
			return false;

		_timeMs = timeMs;
		_pending = true;
		return true;
	}

	bool GetImage(TMovieImage &image, bool) override {
		if (!_pending)
			return false;

		_pending = false;

		th_ycbcr_buffer buffer;

		if (th_decode_ycbcr_out(_context, buffer) != 0)
			return false;

		// (the picture is a part of the frame that the planes hold)
		int shiftX = _info.pixel_fmt == TH_PF_444 ? 0 : 1;
		int shiftY = _info.pixel_fmt == TH_PF_420 ? 1 : 0;
		int x = static_cast<int>(_info.pic_x);
		int y = static_cast<int>(_info.pic_y);

		image._width = static_cast<int>(_info.pic_width);
		image._height = static_cast<int>(_info.pic_height);
		image._planes[0] = buffer[0].data + static_cast<ptrdiff_t>(y) * buffer[0].stride + x;
		image._planes[1] = buffer[1].data + static_cast<ptrdiff_t>(y >> shiftY) * buffer[1].stride + (x >> shiftX);
		image._planes[2] = buffer[2].data + static_cast<ptrdiff_t>(y >> shiftY) * buffer[2].stride + (x >> shiftX);

		for (int i = 0; i < 3; i++)
			image._strides[i] = buffer[i].stride;

		image._chromaShiftX = shiftX;
		image._chromaShiftY = shiftY;
		image._timeMs = _timeMs;
		return true;
	}

	void Reset() override {
		if (_context) {
			th_decode_free(_context);
			_context = nullptr;
		}

		makeContext();
	}

private:
	bool makeContext() {
		_context = th_decode_alloc(&_info, _setup);
		_packet = 3;
		_pending = false;
		return _context != nullptr;
	}

	void stop() {
		if (_context)
			th_decode_free(_context);

		if (_setup)
			th_setup_free(_setup);

		if (_started) {
			th_comment_clear(&_comment);
			th_info_clear(&_info);
		}

		_context = nullptr;
		_setup = nullptr;
		_started = false;
	}

	th_info _info;
	th_comment _comment;
	th_setup_info *_setup = nullptr;
	th_dec_ctx *_context = nullptr;
	bool _started = false;
	bool _pending = false;
	long long _packet = 3;
	long long _timeMs = 0;
};

// H.264
class TH264Decoder : public TVideoDecoder {
public:
	~TH264Decoder() override {
		stop();
	}

	/** The codec private data of H.264 in Matroska is an AVCDecoderConfigurationRecord: the length of the size of a NAL unit in
	 *  each block, the sequence and the picture parameter sets (each with a size of two bytes). */
	bool Open(const TMatroskaFile::Track &track) override {
		stop();

		const std::vector<uint8_t> &data = track._codecPrivate;

		if (data.size() < 7 || data[0] != 1)
			return false;

		_lengthSize = (data[4] & 3) + 1;
		_headers.clear();

		size_t at = 5;

		for (int part = 0; part < 2; part++) {
			if (at >= data.size())
				return false;

			size_t count = data[at++] & (part == 0 ? 0x1F : 0xFF);

			for (size_t i = 0; i < count; i++) {
				if (at + 2 > data.size())
					return false;

				size_t size = (static_cast<size_t>(data[at]) << 8) | data[at + 1];

				at += 2;

				if (at + size > data.size())
					return false;

				addNal(_headers, &data[at], size);
				at += size;
			}
		}

		_width = track._width;
		_height = track._height;
		return start();
	}

	int GetWidth() const override {
		return _width;
	}

	int GetHeight() const override {
		return _height;
	}

	bool Decode(const std::vector<uint8_t> &data, long long timeMs) override {
		if (!_decoder)
			return false;

		// the NAL units of the block, each with a start code in place of its size
		std::vector<uint8_t> stream;
		size_t at = 0;

		while (at + _lengthSize <= data.size()) {
			size_t size = 0;

			for (int i = 0; i < _lengthSize; i++)
				size = (size << 8) | data[at + i];

			at += _lengthSize;

			if (at + size > data.size())
				break;

			addNal(stream, &data[at], size);
			at += size;
		}

		if (stream.empty())
			return false;

		SBufferInfo info;
		uint8_t *planes[3] = {nullptr, nullptr, nullptr};

		_ended = false;
		std::memset(&info, 0, sizeof(info));
		info.uiInBsTimeStamp = static_cast<unsigned long long>(timeMs);

		if (_decoder->DecodeFrame2(stream.data(), static_cast<int>(stream.size()), planes, &info) != 0 && info.iBufferStatus != 1)
			return false;

		if (info.iBufferStatus == 1)
			keep(planes, info);

		return true;
	}

	bool GetImage(TMovieImage &image, bool flush) override {
		if (!_ready && flush && _decoder) {
			// (the end of the stream: the pictures that are held back for the order of display)
			SBufferInfo info;
			uint8_t *planes[3] = {nullptr, nullptr, nullptr};
			int endOfStream = 1;

			std::memset(&info, 0, sizeof(info));
			_decoder->SetOption(DECODER_OPTION_END_OF_STREAM, &endOfStream);

			if (!_ended) {
				// (the decoder holds the last access unit until it is told that there is no more: an empty call ends it)
				_ended = true;
				_decoder->DecodeFrame2(nullptr, 0, planes, &info);

				if (info.iBufferStatus != 1)
					std::memset(&info, 0, sizeof(info));
			}

			if (info.iBufferStatus != 1)
				_decoder->FlushFrame(planes, &info);

			if (info.iBufferStatus == 1)
				keep(planes, info);
		}

		if (!_ready)
			return false;

		_ready = false;
		image._width = _pictureWidth;
		image._height = _pictureHeight;

		for (int i = 0; i < 3; i++) {
			image._planes[i] = _planes[i].data();
			image._strides[i] = _strides[i];
		}

		image._chromaShiftX = 1;
		image._chromaShiftY = 1;
		image._timeMs = _pictureTime;
		return true;
	}

	void Reset() override {
		stop(false);
		start();
	}

private:
	static void addNal(std::vector<uint8_t> &stream, const uint8_t *nal, size_t size) {
		static const uint8_t kStartCode[4] = {0, 0, 0, 1};

		stream.insert(stream.end(), kStartCode, kStartCode + 4);
		stream.insert(stream.end(), nal, nal + size);
	}

	bool start() {
		if (WelsCreateDecoder(&_decoder) != 0 || !_decoder)
			return false;

		SDecodingParam parameters;

		std::memset(&parameters, 0, sizeof(parameters));
		parameters.sVideoProperty.eVideoBsType = VIDEO_BITSTREAM_AVC;
		parameters.eEcActiveIdc = ERROR_CON_SLICE_COPY;

		if (_decoder->Initialize(&parameters) != 0) {
			WelsDestroyDecoder(_decoder);
			_decoder = nullptr;
			return false;
		}

		// the parameter sets first: they make the decoder ready for the blocks
		SBufferInfo info;
		uint8_t *planes[3] = {nullptr, nullptr, nullptr};

		std::memset(&info, 0, sizeof(info));
		_decoder->DecodeFrame2(_headers.data(), static_cast<int>(_headers.size()), planes, &info);
		_ready = false;
		return true;
	}

	void stop(bool all = true) {
		if (_decoder) {
			_decoder->Uninitialize();
			WelsDestroyDecoder(_decoder);
			_decoder = nullptr;
		}

		_ready = false;

		if (all)
			_headers.clear();
	}

	/** Keeps the picture (the decoder's buffer is only good until its next call). */
	void keep(uint8_t *const planes[3], const SBufferInfo &info) {
		const SSysMEMBuffer &buffer = info.UsrData.sSystemBuffer;

		_pictureWidth = buffer.iWidth;
		_pictureHeight = buffer.iHeight;
		_strides[0] = buffer.iStride[0];
		_strides[1] = _strides[2] = buffer.iStride[1];

		for (int i = 0; i < 3; i++) {
			int height = i == 0 ? _pictureHeight : (_pictureHeight + 1) / 2;

			_planes[i].assign(planes[i], planes[i] + static_cast<size_t>(height) * _strides[i]);
		}

		_pictureTime = static_cast<long long>(info.uiOutYuvTimeStamp);
		_width = _pictureWidth;
		_height = _pictureHeight;
		_ready = true;
	}

	ISVCDecoder *_decoder = nullptr;
	std::vector<uint8_t> _headers;       ///< the parameter sets with start codes
	int _lengthSize = 4;
	int _width = 0;
	int _height = 0;
	bool _ready = false;
	bool _ended = false;     ///< the end of the stream has been given to the decoder
	int _pictureWidth = 0;
	int _pictureHeight = 0;
	int _strides[3] = {0, 0, 0};
	std::vector<uint8_t> _planes[3];
	long long _pictureTime = 0;
};

// Vorbis (libvorbis)
class TVorbisDecoder : public TAudioDecoder {
public:
	~TVorbisDecoder() override {
		stop();
	}

	bool Open(const TMatroskaFile::Track &track) override {
		stop();

		size_t offsets[3], sizes[3];

		if (!splitXiphHeaders(track._codecPrivate, offsets, sizes))
			return false;

		vorbis_info_init(&_info);
		vorbis_comment_init(&_comment);
		_started = true;

		for (int i = 0; i < 3; i++) {
			ogg_packet packet;

			std::memset(&packet, 0, sizeof(packet));
			packet.packet = const_cast<unsigned char *>(&track._codecPrivate[offsets[i]]);
			packet.bytes = static_cast<long>(sizes[i]);
			packet.b_o_s = (i == 0);
			packet.packetno = i;

			if (vorbis_synthesis_headerin(&_info, &_comment, &packet) != 0) {
				stop();
				return false;
			}
		}

		if (vorbis_synthesis_init(&_dsp, &_info) != 0) {
			stop();
			return false;
		}

		vorbis_block_init(&_dsp, &_block);
		_ready = true;
		return true;
	}

	int GetRate() const override {
		return static_cast<int>(_info.rate);
	}

	void Decode(const std::vector<uint8_t> &data, std::vector<float> &samples) override {
		if (!_ready)
			return;

		ogg_packet packet;

		std::memset(&packet, 0, sizeof(packet));
		packet.packet = const_cast<unsigned char *>(data.data());
		packet.bytes = static_cast<long>(data.size());
		packet.granulepos = -1;
		packet.packetno = _packet++;

		if (vorbis_synthesis(&_block, &packet) != 0 || vorbis_synthesis_blockin(&_dsp, &_block) != 0)
			return;

		float **pcm;
		int count;

		while ((count = vorbis_synthesis_pcmout(&_dsp, &pcm)) > 0) {
			for (int i = 0; i < count; i++) {
				samples.push_back(pcm[0][i]);
				samples.push_back(_info.channels > 1 ? pcm[1][i] : pcm[0][i]);
			}

			vorbis_synthesis_read(&_dsp, count);
		}
	}

	void Reset() override {
		if (_ready)
			vorbis_synthesis_restart(&_dsp);
	}

private:
	void stop() {
		if (_ready) {
			vorbis_block_clear(&_block);
			vorbis_dsp_clear(&_dsp);
		}

		if (_started) {
			vorbis_comment_clear(&_comment);
			vorbis_info_clear(&_info);
		}

		_ready = false;
		_started = false;
	}

	vorbis_info _info;
	vorbis_comment _comment;
	vorbis_dsp_state _dsp;
	vorbis_block _block;
	bool _started = false;
	bool _ready = false;
	long long _packet = 3;
};

// AAC (FAAD2): the blocks are raw frames, the codec private data is the AudioSpecificConfig
class TAacDecoder : public TAudioDecoder {
public:
	~TAacDecoder() override {
		stop();
	}

	bool Open(const TMatroskaFile::Track &track) override {
		stop();

		if (track._codecPrivate.empty())
			return false;

		_decoder = NeAACDecOpen();

		if (!_decoder)
			return false;

		NeAACDecConfigurationPtr configuration = NeAACDecGetCurrentConfiguration(_decoder);

		configuration->outputFormat = FAAD_FMT_FLOAT;
		configuration->downMatrix = 1;
		NeAACDecSetConfiguration(_decoder, configuration);

		unsigned long rate = 0;
		unsigned char channels = 0;

		_config = track._codecPrivate;

		if (NeAACDecInit2(_decoder, _config.data(), static_cast<unsigned long>(_config.size()), &rate, &channels) < 0) {
			stop();
			return false;
		}

		_rate = static_cast<int>(rate);
		return true;
	}

	int GetRate() const override {
		return _rate;
	}

	void Decode(const std::vector<uint8_t> &data, std::vector<float> &samples) override {
		if (!_decoder || data.empty())
			return;

		NeAACDecFrameInfo info;
		const float *pcm = static_cast<const float *>(NeAACDecDecode(_decoder, &info, const_cast<uint8_t *>(data.data()), static_cast<unsigned long>(data.size())));

		if (info.error != 0 || !pcm || info.channels == 0)
			return;

		if (info.samplerate > 0)
			_rate = static_cast<int>(info.samplerate);

		// (the output of FAAD2 as floats has the range of 16 bit integers)
		const float scale = 1.0f / 32768.0f;
		size_t frames = info.samples / info.channels;

		for (size_t i = 0; i < frames; i++) {
			float left = pcm[i * info.channels] * scale;
			float right = info.channels > 1 ? pcm[i * info.channels + 1] * scale : left;

			samples.push_back(left);
			samples.push_back(right);
		}
	}

	void Reset() override {
		if (_decoder)
			NeAACDecPostSeekReset(_decoder, 0);
	}

private:
	void stop() {
		if (_decoder)
			NeAACDecClose(_decoder);

		_decoder = nullptr;
	}

	NeAACDecHandle _decoder = nullptr;
	std::vector<uint8_t> _config;
	int _rate = 0;
};

} // End of anonymous namespace

std::unique_ptr<TVideoDecoder> CreateVideoDecoder(const std::string &codecId) {
	if (codecId == "V_VP8")
		return std::unique_ptr<TVideoDecoder>(new TVp8Decoder());

	if (codecId == "V_THEORA")
		return std::unique_ptr<TVideoDecoder>(new TTheoraDecoder());

	if (codecId == "V_MPEG4/ISO/AVC")
		return std::unique_ptr<TVideoDecoder>(new TH264Decoder());

	return nullptr;
}

std::unique_ptr<TAudioDecoder> CreateAudioDecoder(const std::string &codecId) {
	if (codecId == "A_VORBIS")
		return std::unique_ptr<TAudioDecoder>(new TVorbisDecoder());

	if (codecId == "A_AAC")
		return std::unique_ptr<TAudioDecoder>(new TAacDecoder());

	return nullptr;
}

} // End of namespace Visionnaire
