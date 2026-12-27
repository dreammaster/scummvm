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

// The Ogg movies of The Whispered World (2009), read into the tracks and blocks of TMatroskaFile (see matroska.h).
#include "visionnaire/baselib/matroska.h"

#include <algorithm>
#include <cstring>

namespace Visionnaire {

// The key that scrambles the first 0x12C bytes of a file "video.vvNNN": the first 16 hexadecimal digits of the MD5 of the UTF-16 password
// "MPGV3VIS" (a wide string of TWW.exe, found by hashing all of its strings: it is the one that gives the digits that the data show),
// XORed over and over as the files of the containers are.
static const char kOggScrambleKey[17] = "fe32af6405d4c825";
static const size_t kOggScrambledSize = 0x12C;

namespace {

/** A logical stream of an Ogg file (a Theora or a Vorbis track). */
struct OggStream {
	uint32_t _serial = 0;
	int _type = 0;                         // 1: Theora, 2: Vorbis, -1: another (ignored)
	int _track = -1;                       // the index in the file's tracks
	int _headers = 0;
	std::vector<std::vector<uint8_t> > _header;
	std::vector<uint8_t> _partial;         // a packet that goes on in the next page
	bool _inPartial = false;
	uint32_t _rateNum = 25;                // Theora: the frame rate
	uint32_t _rateDen = 1;
	long long _frame = 0;                  // Theora: the pictures so far
	long long _lastEndMs = 0;              // Vorbis: the end of the last page
	std::vector<size_t> _pageBlocks;       // the blocks of this page that wait for the page's position
};

uint32_t beUnsigned(const uint8_t *p, int count) {
	uint32_t value = 0;

	for (int i = 0; i < count; i++)
		value = (value << 8) | p[i];

	return value;
}

/** The lacing of Xiph for the three headers (see t_movie_codecs.cpp). */
std::vector<uint8_t> xiphHeaders(const std::vector<std::vector<uint8_t> > &headers) {
	std::vector<uint8_t> out;

	out.push_back(2);

	for (int i = 0; i < 2; i++) {
		size_t size = headers[i].size();

		while (size >= 255) {
			out.push_back(255);
			size -= 255;
		}

		out.push_back(static_cast<uint8_t>(size));
	}

	for (int i = 0; i < 3; i++)
		out.insert(out.end(), headers[i].begin(), headers[i].end());

	return out;
}

} // End of anonymous namespace

bool TMatroskaFile::openOgg() {
	_file.clear();
	_file.seekg(0, std::ios::beg);
	_store.resize(static_cast<size_t>(_fileSize));
	_file.read(reinterpret_cast<char *>(_store.data()), _fileSize);

	if (static_cast<long long>(_file.gcount()) != _fileSize || _fileSize < 64) {
		_store.clear();
		return false;
	}

	if (std::memcmp(_store.data(), "OggS", 4) != 0) {
		// (the header is scrambled: if that makes an Ogg file of it, the scrambled bytes are put right, in memory only)
		uint8_t head[4];

		for (int i = 0; i < 4; i++)
			head[i] = _store[i] ^ static_cast<uint8_t>(kOggScrambleKey[i]);

		if (std::memcmp(head, "OggS", 4) != 0) {
			_store.clear();
			return false;
		}

		for (size_t i = 0; i < kOggScrambledSize && i < _store.size(); i++)
			_store[i] ^= static_cast<uint8_t>(kOggScrambleKey[i % 16]);
	}

	std::vector<OggStream> streams;
	const size_t fileSize = static_cast<size_t>(_fileSize);
	size_t pos = 0;
	long long durationMs = 0;

	while (pos + 27 <= fileSize && std::memcmp(&_store[pos], "OggS", 4) == 0) {
		const uint8_t *page = &_store[pos];
		int flags = page[5];
		uint64_t granule = 0;

		for (int i = 7; i >= 0; i--)
			granule = (granule << 8) | page[6 + i];

		uint32_t serial = page[14] | (page[15] << 8) | (page[16] << 16) | (static_cast<uint32_t>(page[17]) << 24);
		int segments = page[26];

		if (pos + 27 + segments > fileSize)
			break;

		size_t payload = 0;

		for (int i = 0; i < segments; i++)
			payload += page[27 + i];

		size_t dataStart = pos + 27 + segments;

		if (dataStart + payload > fileSize)
			break;

		OggStream *stream = nullptr;

		for (OggStream &candidate : streams) {
			if (candidate._serial == serial)
				stream = &candidate;
		}

		if (!stream) {
			streams.push_back(OggStream());
			stream = &streams.back();
			stream->_serial = serial;
		}

		// the packets of the page: the ones that end in it (a segment that is not 255) and the one that goes on
		size_t at = dataStart;
		size_t packetStart = at;
		size_t packetSize = 0;
		std::vector<std::pair<size_t, size_t> > completed;   // (offset, size) in the store

		if (!(flags & 1)) {
			stream->_partial.clear();
			stream->_inPartial = false;
		}

		for (int i = 0; i < segments; i++) {
			int length = page[27 + i];

			packetSize += length;
			at += length;

			if (length < 255) {
				if (stream->_inPartial) {
					stream->_partial.insert(stream->_partial.end(), _store.begin() + packetStart, _store.begin() + packetStart + packetSize);

					size_t offset = _store.size();
					size_t size = stream->_partial.size();

					_store.insert(_store.end(), stream->_partial.begin(), stream->_partial.end());
					completed.push_back(std::make_pair(offset, size));
					stream->_partial.clear();
					stream->_inPartial = false;
					page = &_store[pos];
				} else {
					completed.push_back(std::make_pair(packetStart, packetSize));
				}

				packetStart = at;
				packetSize = 0;
			}
		}

		if (segments > 0 && page[27 + segments - 1] == 255) {
			// (the end of the page is in a packet: it goes on in the next one)
			stream->_partial.insert(stream->_partial.end(), _store.begin() + packetStart, _store.begin() + packetStart + packetSize);
			stream->_inPartial = true;
		}

		for (size_t k = 0; k < completed.size(); k++) {
			size_t offset = completed[k].first;
			size_t size = completed[k].second;
			const uint8_t *data = &_store[offset];

			if (stream->_type == 0 && size >= 7) {
				if (data[0] == 0x80 && std::memcmp(data + 1, "theora", 6) == 0)
					stream->_type = 1;
				else if (data[0] == 1 && std::memcmp(data + 1, "vorbis", 6) == 0)
					stream->_type = 2;
				else
					stream->_type = -1;
			}

			if (stream->_type <= 0)
				continue;

			if (stream->_headers < 3) {
				stream->_header.push_back(std::vector<uint8_t>(data, data + size));
				stream->_headers++;

				if (stream->_headers == 3) {
					Track track;

					track._number = static_cast<int>(_tracks.size()) + 1;
					track._language = "eng";
					track._codecPrivate = xiphHeaders(stream->_header);

					const std::vector<uint8_t> &ident = stream->_header[0];

					if (stream->_type == 1 && ident.size() >= 42) {
						track._type = kVideo;
						track._codecId = "V_THEORA";
						track._width = static_cast<int>(beUnsigned(&ident[14], 3));
						track._height = static_cast<int>(beUnsigned(&ident[17], 3));
						stream->_rateNum = beUnsigned(&ident[22], 4);
						stream->_rateDen = beUnsigned(&ident[26], 4);

						if (stream->_rateNum == 0 || stream->_rateDen == 0) {
							stream->_rateNum = 25;
							stream->_rateDen = 1;
						}

						track._defaultDurationNs = static_cast<long long>(stream->_rateDen) * 1000000000LL / stream->_rateNum;
					} else if (stream->_type == 2 && ident.size() >= 16) {
						track._type = kAudio;
						track._codecId = "A_VORBIS";
						track._channels = ident[11];
						track._sampleRate = static_cast<double>(ident[12] | (ident[13] << 8) | (ident[14] << 16) | (static_cast<uint32_t>(ident[15]) << 24));
					} else {
						stream->_type = -1;
						continue;
					}

					stream->_track = static_cast<int>(_tracks.size());
					_tracks.push_back(track);
				}

				continue;
			}

			if (stream->_track < 0)
				continue;

			Block block;

			block._track = _tracks[stream->_track]._number;
			block._offset = static_cast<long long>(offset);
			block._size = static_cast<uint32_t>(size);

			if (stream->_type == 1) {
				// (a picture each: its time from the number of the picture; a packet with nothing in it repeats the last picture)
				block._timeMs = stream->_frame * stream->_rateDen * 1000 / stream->_rateNum;
				block._durationMs = stream->_rateDen * 1000 / stream->_rateNum;
				block._keyFrame = size > 0 && !(data[0] & 0x40);
				stream->_frame++;
				durationMs = std::max<long long>(durationMs, stream->_frame * stream->_rateDen * 1000 / stream->_rateNum);
			} else {
				stream->_pageBlocks.push_back(_blocks.size());
				block._keyFrame = true;
			}

			_blocks.push_back(block);
		}

		// the audio packets of the page get their times from the position that the page ends at, spread over the packets
		if (stream->_type == 2 && !stream->_pageBlocks.empty() && stream->_track >= 0) {
			double rate = _tracks[stream->_track]._sampleRate;

			if (granule != ~static_cast<uint64_t>(0) && rate > 0.0) {
				long long endMs = static_cast<long long>(static_cast<double>(granule) * 1000.0 / rate);
				long long startMs = stream->_lastEndMs;
				size_t count = stream->_pageBlocks.size();

				for (size_t k = 0; k < count; k++)
					_blocks[stream->_pageBlocks[k]]._timeMs = startMs + (endMs - startMs) * static_cast<long long>(k) / static_cast<long long>(count);

				stream->_lastEndMs = endMs;
				durationMs = std::max<long long>(durationMs, endMs);
			} else {
				for (size_t index : stream->_pageBlocks)
					_blocks[index]._timeMs = stream->_lastEndMs;
			}

			stream->_pageBlocks.clear();
		}

		pos = dataStart + payload;
	}

	_durationMs = durationMs;

	// (the packets that were split between pages were put after the file: the blocks' offsets are right in the store)
	return FindTrack(kVideo) != nullptr;
}

} // End of namespace Visionnaire
