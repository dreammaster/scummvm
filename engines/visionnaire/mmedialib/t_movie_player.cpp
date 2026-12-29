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

#include "common/stream.h"
#include "common/ptr.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "video/mkv_decoder.h"
#include "video/theora_decoder.h"

#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/t_sprite_handle.h"
#include "visionnaire/mmedialib/t_movie.h"
#include "visionnaire/vscommon/c_font.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vsplayer/main/app_globals.h"

namespace Visionnaire {

namespace {

/**
 * The movies of The Whispered World (2009) are Ogg files with the first 0x12C bytes scrambled.
 * This unscrambles them as they are read.
 */
class TScrambledMovieStream : public Common::SeekableReadStream {
public:
	static const int kScrambledSize = 0x12C;

	explicit TScrambledMovieStream(Common::SeekableReadStream *stream) : _stream(stream) {}
	~TScrambledMovieStream() override {
		delete _stream;
	}

	/** XORs data read from `position` with the key. */
	static void unscramble(byte *data, uint32 size, int64 position) {
		// The start of the MD5 of the password of the 2009 release
		static const char kKey[] = "fe32af6405d4c825";

		for (uint32 i = 0; i < size && position + i < kScrambledSize; i++)
			data[i] ^= kKey[(position + i) % 16];
	}

	uint32 read(void *dataPtr, uint32 dataSize) override {
		const int64 position = _stream->pos();
		const uint32 count = _stream->read(dataPtr, dataSize);

		unscramble(static_cast<byte *>(dataPtr), count, position);
		return count;
	}

	bool eos() const override { return _stream->eos(); }
	bool err() const override { return _stream->err(); }
	void clearErr() override { _stream->clearErr(); }
	int64 pos() const override { return _stream->pos(); }
	int64 size() const override { return _stream->size(); }
	bool seek(int64 offset, int whence = SEEK_SET) override { return _stream->seek(offset, whence); }

private:
	Common::SeekableReadStream *_stream;
};

/** The stream of an Ogg movie, scrambled or not; null for other files. */
Common::SeekableReadStream *openOggMovie(const wxString &path) {
	Common::SeekableReadStream *stream = wxFile::CreateReadStream(path);

	if (!stream)
		return nullptr;

	byte header[4];

	if (stream->read(header, 4) == 4) {
		if (!memcmp(header, "OggS", 4)) {
			stream->seek(0);
			return stream;
		}

		TScrambledMovieStream::unscramble(header, 4, 0);

		if (!memcmp(header, "OggS", 4)) {
			stream->seek(0);
			return new TScrambledMovieStream(stream);
		}
	}

	delete stream;
	return nullptr;
}

/** The English names that ISO 639-2 gives the languages the game has (the game names the language of the subtitles and the audio
 *  of a movie by the name, "German", "Greek, Modern (1453-)", "Mongo" ...; the tracks of the file have the three letter code). The
 *  ones after "Esperanto" are those of the language of the Droggelbecher joke (the fictional languages, taken from the real ones). */
const struct {
	const char *code;
	const char *name;
} kLanguageNames[] = {
	{"ara", "Arabic"}, {"bos", "Bosnian"}, {"bul", "Bulgarian"}, {"chi", "Chinese"}, {"ady", "Adyghe; Adygei"}, {"dan", "Danish"},
	{"ger", "German"}, {"eng", "English"}, {"est", "Estonian"}, {"fin", "Finnish"}, {"fre", "French"}, {"geo", "Georgian"},
	{"gre", "Greek, Modern (1453-)"}, {"heb", "Hebrew"}, {"ind", "Indonesian"}, {"ice", "Icelandic"}, {"ita", "Italian"},
	{"gle", "Irish"}, {"jpn", "Japanese"}, {"hrv", "Croatian"}, {"kor", "Korean"}, {"lav", "Latvian"}, {"lit", "Lithuanian"},
	{"mlt", "Maltese"}, {"may", "Malay"}, {"dut", "Dutch"}, {"nor", "Norwegian"}, {"pol", "Polish"}, {"por", "Portuguese"},
	{"rum", "Romanian"}, {"rus", "Russian"}, {"gla", "Gaelic"}, {"swe", "Swedish"}, {"srp", "Serbian"}, {"slo", "Slovak"},
	{"slv", "Slovenian"}, {"spa", "Spanish"}, {"tha", "Thai"}, {"ukr", "Ukrainian"}, {"cze", "Czech"}, {"tur", "Turkish"},
	{"hun", "Hungarian"}, {"epo", "Esperanto"}, {"art", "Artificial languages"}, {"lol", "Mongo"}, {"gon", "Gondi"},
	{"afh", "Afrihili"}, {"ach", "Acoli"}, {"mus", "Creek"}, {"ain", "Ainu"}, {"bre", "Breton"}, {"bik", "Bikol"},
	{"ale", "Aleut"}, {"arw", "Arawak"}, {"asm", "Assamese"}, {"ave", "Avestan"}, {"bam", "Bambara"}, {"bas", "Basa"},
	{"cha", "Chamorro"}, {"cad", "Caddo"}, {"che", "Chechen"}
};

#ifdef USE_VPX
/** The codes of the tracks in the language the game asks for by name (or by code). */
Common::StringArray languageCodes(const wxString &language) {
	Common::StringArray codes;
	const Common::String wanted(language.mb_str().c_str());

	if (wanted.empty())
		return codes;

	codes.push_back(wanted);

	for (const auto &entry : kLanguageNames) {
		if (wanted.equalsIgnoreCase(entry.name))
			codes.push_back(entry.code);
	}

	return codes;
}

bool isMatroska(const wxString &path) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(wxFile::CreateReadStream(path));

	return stream && stream->readUint32BE() == 0x1A45DFA3;
}

/** The text of a line of an ASS track: the ninth field, without the override codes in braces; "\N" starts a new line. */
Common::String subtitleText(const Common::String &block) {
	const char *at = block.c_str();

	for (int field = 0; field < 8 && at; field++) {
		at = strchr(at, ',');

		if (at)
			at++;
	}

	Common::String text;

	for (; at && *at; at++) {
		if (*at == '{' && strchr(at, '}')) {
			at = strchr(at, '}');
		} else if (*at == '\\' && (at[1] == 'N' || at[1] == 'n')) {
			text += '\n';
			at++;
		} else if (*at == '\\' && at[1] == 'h') {
			text += ' ';
			at++;
		} else {
			text += *at;
		}
	}

	return text;
}
#endif // USE_VPX

/** Plays the Theora (Ogg) and the Matroska movies. */
class TVideoMoviePlayer : public TMoviePlayer {
public:
	~TVideoMoviePlayer() override {
		Close();
	}

	bool Open(const wxString &path, const TMovieSettings &settings) override;
	bool Frame() override;
	void Close() override;

	void Skip() override {
		if (_settings.skippable)
			_over = true;
	}

	void Pause() override {
		if (_video && !_paused)
			_video->pauseVideo(true);

		_paused = true;
	}

	void Resume() override {
		if (_video && _paused)
			_video->pauseVideo(false);

		_paused = false;
	}

	void EnginePause(bool pause) override {
		if (_video)
			_video->pauseVideo(pause);
	}

	// The Theora decoder cannot seek: only going back to the start works
	void Seek(float seconds) override {
		if (_video && _video->isSeekable())
			_video->seek(Audio::Timestamp(static_cast<uint32>(MAX(seconds, 0.0f) * 1000.0f), 1000));
		else if (seconds > 0.0f)
			warning("Seeking in a Theora movie is not supported");
		else if (_video)
			startVideo();
	}

	float GetTime() override {
		return _video ? _video->getTime() / 1000.0f : 0.0f;
	}

	// The length of a Theora movie is not known before its end
	float GetDuration() override {
		return _video ? _video->getDuration().msecs() / 1000.0f : 0.0f;
	}

	float GetCompletition() override {
		const float duration = GetDuration();

		return duration > 0.0f ? MIN(GetTime() / duration, 1.0f) * 1000.0f : 0.0f;
	}

	int GetWidth() override { return _width; }
	int GetHeight() override { return _height; }

	// Pictures are always drawn over the screen
	void SetBlend(int) override {}

	void SetColour(const wxColour &colour) override {
		_colour = colour;
	}

	void SetLoop(bool loop) override {
		_loop = loop;
	}

	bool Draw(float x, float y, float width, float height) override;

private:
	bool startVideo();
	/** Decodes what is due; false when the movie is over. `changed` is set for a new picture. */
	bool advance(bool &changed);
	void setPicture(const Graphics::Surface &surface);
	void releasePicture();
	void drawPicture(float x, float y, float width, float height);
	void drawSubtitles();

	wxString _path;
	TMovieSettings _settings;
	Video::VideoDecoder *_video = nullptr;
	TSpriteHandle *_picture = nullptr;     ///< the picture that is shown now
	wxColour _colour = wxColour(255, 255, 255, 255);
	int _width = 0;
	int _height = 0;
	bool _paused = false;
	bool _loop = false;
	bool _over = false;
};

bool TVideoMoviePlayer::Open(const wxString &path, const TMovieSettings &settings) {
	Close();
	_path = path;
	_settings = settings;
	_paused = false;
	_over = false;
	return startVideo();
}

bool TVideoMoviePlayer::startVideo() {
	delete _video;
	_video = nullptr;

	Common::SeekableReadStream *stream = openOggMovie(_path);

	if (stream) {
		_video = new Video::TheoraDecoder();
#ifdef USE_VPX
	} else if (isMatroska(_path)) {
		Video::MKVDecoder *matroska = new Video::MKVDecoder();

		matroska->setAudioLanguages(languageCodes(_settings.audioLanguage));
		matroska->setSubtitleLanguages(languageCodes(_settings.subtitleLanguage));
		_video = matroska;
		stream = wxFile::CreateReadStream(_path);
#endif
	}

	if (!stream) {
		delete _video;
		_video = nullptr;
		return false;
	}

	_video->setSoundType(Audio::Mixer::kSFXSoundType);

	if (!_video->loadStream(stream)) {
		delete _video;
		_video = nullptr;
		return false;
	}

	_video->setOutputPixelFormat(Graphics::PixelFormat::createFormatRGBA32());
	_video->setVolume(CLIP(_settings.volume, 0, 100) * Audio::Mixer::kMaxChannelVolume / 100);
	_width = _video->getWidth();
	_height = _video->getHeight();
	_video->start();

	if (_paused)
		_video->pauseVideo(true);

	return true;
}

void TVideoMoviePlayer::Close() {
	delete _video;
	_video = nullptr;
	releasePicture();
}

void TVideoMoviePlayer::releasePicture() {
	if (_picture) {
		_picture->Release();

		if (_picture->GetRefCount() == 0 && graphics)
			graphics->OnSpriteHandleReleased(_picture);

		_picture = nullptr;
	}
}

void TVideoMoviePlayer::setPicture(const Graphics::Surface &surface) {
	TSpriteHandle *sprite = nullptr;

	if (graphics->CreateSprite(&sprite, static_cast<const char *>(surface.getPixels()), surface.w, surface.h,
	                           surface.format.bytesPerPixel, surface.pitch, false)) {
		releasePicture();
		_picture = sprite;
	}
}

bool TVideoMoviePlayer::advance(bool &changed) {
	changed = false;

	if (_video->endOfVideo()) {
		if (!_loop || !startVideo())
			return false;
	}

	// Late pictures are decoded and dropped
	const Graphics::Surface *surface = nullptr;

	while (_video->needsUpdate())
		surface = _video->decodeNextFrame();

	if (surface) {
		setPicture(*surface);
		changed = true;
	}

	return true;
}

bool TVideoMoviePlayer::Frame() {
	bool changed = false;

	if (!_video || _over || !advance(changed)) {
		_over = true;
		return false;
	}

	if (!changed) {
		g_system->updateScreen();
		return true;
	}

	// The picture in the middle of the window, as big as it can be with its proportions
	const float windowWidth = static_cast<float>(_settings.videoResolution.x > 0 ? _settings.videoResolution.x : graphics->GetWidth());
	const float windowHeight = static_cast<float>(_settings.videoResolution.y > 0 ? _settings.videoResolution.y : graphics->GetHeight());

	graphics->BeforeDrawScene(true, 0);

	wxRect screen;

	screen.x = 0;
	screen.y = 0;
	screen.width = static_cast<int>(windowWidth);
	screen.height = static_cast<int>(windowHeight);
	graphics->DrawBox(screen, 0xFF000000u, 1.0f);

	if (_width > 0 && _height > 0) {
		const float scale = MIN(windowWidth / _width, windowHeight / _height);
		const float width = _width * scale;
		const float height = _height * scale;

		drawPicture((windowWidth - width) / 2.0f, (windowHeight - height) / 2.0f, width, height);
	}

	drawSubtitles();
	graphics->AfterDrawScene(true, true);
	graphics->Swap();
	return true;
}

void TVideoMoviePlayer::drawPicture(float x, float y, float width, float height) {
	if (!_picture)
		return;

	wxRect source;
	FloatRect destination;
	wxPoint center;

	source.x = 0;
	source.y = 0;
	source.width = _width;
	source.height = _height;
	destination.x = x;
	destination.y = y;
	destination.width = width;
	destination.height = height;
	center.x = -1;
	center.y = -1;

	const uint32 colour = (static_cast<uint32>(_colour.alpha) << 24) | (static_cast<uint32>(_colour.blue) << 16) |
	                      (static_cast<uint32>(_colour.green) << 8) | static_cast<uint32>(_colour.red);

	graphics->Draw(_picture, source, destination, 1.0f, false, colour, -1, 0.0f, center, 1.0f, 1.0f, 0);
}

/** The lines that are due, in the font of the subtitles at the position the game gives. */
void TVideoMoviePlayer::drawSubtitles() {
#ifdef USE_VPX
	const Video::MKVDecoder *matroska = dynamic_cast<Video::MKVDecoder *>(_video);

	if (!matroska || matroska->getSubtitles().empty() || !_settings.fontManager)
		return;

	TCFont *font = nullptr;

	for (TCFont *candidate : _settings.fontManager->GetFonts()) {
		if (PackVisId(candidate->GetFontObject().GetId()) == _settings.fontId) {
			font = candidate;
			break;
		}
	}

	if (!font)
		return;

	const uint32 time = _video->getTime();

	for (const Video::MKVDecoder::Subtitle &subtitle : matroska->getSubtitles()) {
		if (time < subtitle.start || time >= subtitle.end)
			continue;

		// PrintText() only centres the lines of CR LF text, so each line is drawn by itself
		const Common::String block = subtitleText(subtitle.text);
		Common::StringArray lines(1);

		for (const char c : block) {
			if (c == '\n')
				lines.push_back(Common::String());
			else
				lines.back() += c;
		}

		for (uint i = 0; i < lines.size(); i++) {
			wxString text;
			wxPoint size;
			wxPoint where = _settings.subtitlePosition;

			lines[i].trim();	// (the files have a space around the line break)
			toUTF(&text, lines[i].c_str());
			font->GetTextDimension(text, size);

			// (the last line is at the position, so that the text does not leave the window)
			where.y -= size.y * (lines.size() - 1 - i);
			font->PrintText(text, TextAlignmentEnum::kCenter, where, 1.0f, -1, nullptr);
		}
	}
#endif
}

bool TVideoMoviePlayer::Draw(float x, float y, float width, float height) {
	bool changed = false;

	if (!_video || _over || !advance(changed)) {
		_over = true;
		return false;
	}

	if (width <= 0.0f || height <= 0.0f) {
		width = static_cast<float>(_width);
		height = static_cast<float>(_height);
	}

	drawPicture(x, y, width, height);
	return true;
}

} // End of anonymous namespace

TMoviePlayer *CreateMoviePlayer() {
	return new TVideoMoviePlayer();
}

} // End of namespace Visionnaire
