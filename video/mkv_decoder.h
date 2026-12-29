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

#include "common/scummsys.h"	// for USE_VPX

#ifdef USE_VPX

#ifndef VIDEO_MKV_DECODER_H
#define VIDEO_MKV_DECODER_H

#include "common/array.h"
#include "common/str-array.h"
#include "video/video_decoder.h"

namespace Common {
class SeekableReadStream;
}

namespace mkvparser {
class MkvReader;
class Cluster;
class BlockEntry;
class Segment;
}

namespace Video {

/**
 *
 * Decoder for MKV/Webm videos: VP8 or Theora pictures, Vorbis or PCM sound.
 * Video decoder used in engines:
 *  - sludge
 *  - visionnaire
 */
class MKVDecoder : public VideoDecoder {
public:
	/** A block of a text subtitle track, as it is in the file. */
	struct Subtitle {
		uint32 start;	///< milliseconds
		uint32 end;
		Common::String text;
	};

	MKVDecoder();
	virtual ~MKVDecoder();

	/**
	 * Load a video file
	 * @param stream  the stream to load
	 */
	bool loadStream(Common::SeekableReadStream *stream) override;
	void close() override;

	/**
	 * The ISO 639-2 codes of the wanted sound track, to be set before loading.
	 * Without a track of any of them the first one is played.
	 */
	void setAudioLanguages(const Common::StringArray &codes) { _audioLanguages = codes; }

	/** The ISO 639-2 codes of the wanted subtitles, to be set before loading. */
	void setSubtitleLanguages(const Common::StringArray &codes) { _subtitleLanguages = codes; }

	const Common::Array<Subtitle> &getSubtitles() const { return _subtitles; }

	Audio::Timestamp getDuration() const override;
	bool isRewindable() const override { return isVideoLoaded(); }
	bool rewind() override { return seek(Audio::Timestamp(0, 1000)); }
	bool isSeekable() const override { return isVideoLoaded(); }

protected:
	void readNextPacket() override;
	bool seekIntern(const Audio::Timestamp &time) override;

private:
	class MKVVideoTrack;
	class MKVAudioTrack;

	/** Reads the next block of the played tracks; false at the end of the file. */
	bool demuxBlock(uint32 skipTo);
	const mkvparser::BlockEntry *nextBlockEntry();
	void loadSubtitles(long trackNumber);

	Common::SeekableReadStream *_fileStream;
	mkvparser::MkvReader *_reader;
	mkvparser::Segment *_segment;
	const mkvparser::Cluster *_cluster;
	const mkvparser::BlockEntry *_blockEntry;

	MKVVideoTrack *_videoTrack;
	MKVAudioTrack *_audioTrack;
	long _videoNumber;
	long _audioNumber;
	bool _finished;

	Common::StringArray _audioLanguages;
	Common::StringArray _subtitleLanguages;
	Common::Array<Subtitle> _subtitles;
};

} // End of namespace Video

#endif

#endif
