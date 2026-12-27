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

#ifndef VISIONNAIRE_MMEDIALIB_T_MOVIE_CODECS_H
#define VISIONNAIRE_MMEDIALIB_T_MOVIE_CODECS_H

// The codecs of the movies of the game (what the player of t_movie_player_mkv.cpp reads out of a Matroska file):
// the video decoders (VP8, Theora, H.264) and the audio decoders (Vorbis, AAC).

#include <cstdint>
#include <memory>
#include <vector>

#include "visionnaire/baselib/matroska.h"

namespace Visionnaire {

/** A decoded picture: planes of Y, Cb and Cr (the chroma planes are smaller by `_chromaShiftX`/`_chromaShiftY` bits). It is only valid
 *  until the next call of the decoder that made it. */
struct TMovieImage {
	int _width = 0;
	int _height = 0;
	const uint8_t *_planes[3] = {nullptr, nullptr, nullptr};
	int _strides[3] = {0, 0, 0};
	int _chromaShiftX = 1;               ///< 1: 4:2:0 and 4:2:2, 0: 4:4:4
	int _chromaShiftY = 1;               ///< 1: 4:2:0, 0: 4:2:2 and 4:4:4
	long long _timeMs = 0;               ///< the time the decoder was given with the block this picture was made of
};

class TVideoDecoder {
public:
	virtual ~TVideoDecoder() {
	}

	/** Starts the decoder for a track (its codec private data holds the headers or the parameter sets). */
	virtual bool Open(const TMatroskaFile::Track &track) = 0;
	/** The size of the pictures (known after Open(); the track's own size is not always the one of the pictures). */
	virtual int GetWidth() const = 0;
	virtual int GetHeight() const = 0;
	/** Gives the data of a block (in the order of the file) to the decoder; false when it could not be decoded. */
	virtual bool Decode(const std::vector<uint8_t> &data, long long timeMs) = 0;
	/** The next picture that is ready, in the order of display (a picture can come after later blocks have been given: H.264 with
	 *  B frames). With `flush` set the pictures that the decoder holds back are given too, when there are no more blocks. */
	virtual bool GetImage(TMovieImage &image, bool flush) = 0;
	/** Forgets what was decoded (a seek: the next block must be a key frame). */
	virtual void Reset() = 0;
};

class TAudioDecoder {
public:
	virtual ~TAudioDecoder() {
	}

	virtual bool Open(const TMatroskaFile::Track &track) = 0;
	/** The sampling rate of what Decode() gives (an AAC with implicit SBR doubles the rate of the file: known after the first block). */
	virtual int GetRate() const = 0;
	/** Decodes a block; the samples (stereo, interleaved, -1 to 1) are added to `samples`. */
	virtual void Decode(const std::vector<uint8_t> &data, std::vector<float> &samples) = 0;
	virtual void Reset() = 0;
};

/** The decoder for a codec id of Matroska ("V_VP8", "V_THEORA", "V_MPEG4/ISO/AVC"); null for another. */
std::unique_ptr<TVideoDecoder> CreateVideoDecoder(const std::string &codecId);
/** The decoder for an audio codec id ("A_VORBIS", "A_AAC"); null for another. */
std::unique_ptr<TAudioDecoder> CreateAudioDecoder(const std::string &codecId);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_MMEDIALIB_T_MOVIE_CODECS_H
