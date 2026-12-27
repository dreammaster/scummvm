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

#ifndef VISIONNAIRE_BASELIB_MATROSKA_H
#define VISIONNAIRE_BASELIB_MATROSKA_H

// A reader of Matroska files (EBML): the tracks and the index of the blocks of a movie, and the bytes of a block
// on request.

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace Visionnaire {

class TMatroskaFile {
public:
	enum TrackType {
		kVideo = 1,
		kAudio = 2,
		kSubtitle = 17
	};

	struct Track {
		int _number = 0;
		int _type = 0;
		std::string _codecId;          ///< "V_VP8", "A_VORBIS", "S_TEXT/ASS" ...
		std::string _language;         ///< "ger", "fre" ... ("eng" when the file does not say)
		std::string _name;
		bool _isDefault = true;
		std::vector<uint8_t> _codecPrivate;
		int _width = 0;                ///< of a video track
		int _height = 0;
		double _sampleRate = 0.0;      ///< of an audio track
		int _channels = 0;
		long long _defaultDurationNs = 0;
	};

	/** The header of a block (a frame of a video, a packet of audio, a line of subtitles). They are in the order of the file. */
	struct Block {
		int _track = 0;
		long long _timeMs = 0;
		long long _durationMs = 0;     ///< 0 when the file does not say
		bool _keyFrame = false;
		long long _offset = 0;         ///< of the data in the file
		uint32_t _size = 0;
	};

	TMatroskaFile() = default;
	TMatroskaFile(const TMatroskaFile &) = delete;
	TMatroskaFile &operator=(const TMatroskaFile &) = delete;

	/** Opens the file and reads the tracks and the headers of the blocks. False when it is not a Matroska file. */
	bool Open(const std::string &path);
	void Close();

	const std::vector<Track> &GetTracks() const {
		return _tracks;
	}
	const std::vector<Block> &GetBlocks() const {
		return _blocks;
	}
	/** The first track of a type (null if there is none). */
	const Track *FindTrack(int type) const;
	/** The track of a type whose language is `language` (the first one if it is empty or there is none like it). */
	const Track *FindTrackByLanguage(int type, const std::string &language) const;
	/** The length of the movie in milliseconds (the one the file says, or the end of its last block). */
	long long GetDurationMs() const {
		return _durationMs;
	}
	/** Reads the data of a block. */
	bool ReadBlock(const Block &block, std::vector<uint8_t> &data);

private:
	bool openOgg();   // matroska_ogg.cpp
	uint64_t readId(long long &pos);
	long long readSize(long long &pos, bool &unknown);
	void parseTracks(long long pos, long long end);
	void parseTrackEntry(long long pos, long long end);
	long long parseClusterEnd(long long pos, long long end, bool unknownSize);
	void addBlock(long long pos, long long size, long long clusterTime, long long durationTicks, bool group, bool referenced);
	uint64_t readUnsigned(long long pos, long long size);

	std::ifstream _file;
	long long _fileSize = 0;
	long long _timecodeScale = 1000000;
	long long _durationMs = 0;
	std::vector<Track> _tracks;
	std::vector<Block> _blocks;
	std::vector<uint8_t> _store;   ///< an Ogg file: the file (the blocks' offsets are in it) and, after it, the packets that were split in pages
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_MATROSKA_H
