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

// The player of the movies of the game (TMoviePlayer): Matroska files with a video (VP8, Theora or H.264:
// t_movie_codecs.cpp), an audio track for each language (Vorbis or AAC) and subtitles as ASS text for each
// language.
#include <algorithm>
#include <cctype>
#include <cstring>
#include <deque>
#include <memory>
#include <vector>

#include "visionnaire/baselib/matroska.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/graphicslib/t_sprite_handle.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/mmedialib/t_movie.h"
#include "visionnaire/stubs/sdl_stub.h"
#include "visionnaire/vscommon/c_font.h"
#include "visionnaire/vscommon/font_manager.h"

#include "visionnaire/mmedialib/t_movie_codecs.h"
#include "visionnaire/soundengine/audioMixer.h"

namespace Visionnaire {

namespace {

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

std::string lowerCase(std::string text) {
	for (char &c : text)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

	return text;
}

/** Whether the language of a track (its code) is the one the game asks for (the name of the language, or the code). */
bool isLanguage(const std::string &code, const std::string &wanted) {
	std::string want = lowerCase(wanted);

	if (code == want)
		return true;

	for (const auto &entry : kLanguageNames) {
		if (code == entry.code && lowerCase(entry.name) == want)
			return true;
	}

	return false;
}

/** A line of subtitles and the time it is shown. */
struct SubtitleCue {
	long long _start;
	long long _end;
	std::string _text;
};

/** The audio track of a movie: the packets are decoded (t_movie_codecs.cpp) and their samples kept until the mixer takes them (resampled,
 *  by linear interpolation, to the rate of the mixer). */
class TMovieAudio : public soundengine::AudioSource {
public:
	~TMovieAudio() override {
		Close();
	}

	bool Open(const TMatroskaFile::Track &track) {
		Close();

		_decoder = CreateAudioDecoder(track._codecId);

		if (!_decoder || !_decoder->Open(track)) {
			_decoder.reset();
			return false;
		}

		_ready = true;
		setRate(_decoder->GetRate() > 0 ? _decoder->GetRate() : static_cast<int>(track._sampleRate));
		soundengine::AudioMixer::Get().AddSource(this);
		return true;
	}

	void Close() {
		if (_ready)
			soundengine::AudioMixer::Get().RemoveSource(this);

		_ready = false;
		_decoder.reset();
		_queue.clear();
		_read = 0;
		_phase = 0.0;
	}

	/** Decodes one packet of the track and keeps the samples. */
	void Decode(const std::vector<uint8_t> &data) {
		if (!_ready)
			return;

		std::vector<float> samples;

		_decoder->Decode(data, samples);

		auto lock = soundengine::AudioMixer::Get().Lock();

		setRate(_decoder->GetRate());
		_queue.insert(_queue.end(), samples.begin(), samples.end());
	}

	/** What is decoded and not yet played is dropped (a seek). */
	void Flush() {
		if (!_ready)
			return;

		auto lock = soundengine::AudioMixer::Get().Lock();

		_decoder->Reset();
		_queue.clear();
		_read = 0;
		_phase = 0.0;
	}

	void SetPaused(bool paused) {
		_paused = paused;
	}

	void SetGain(float gain) {
		_gain = gain;
	}

	void Mix(float *out, int frames) override {
		if (_paused || !_ready)
			return;

		for (int i = 0; i < frames; i++) {
			size_t index = _read + static_cast<size_t>(_phase);

			// (the sample after this one is needed to go between the two)
			if ((index + 1) * 2 + 1 >= _queue.size())
				break;

			float fraction = static_cast<float>(_phase - static_cast<double>(static_cast<size_t>(_phase)));
			const float *a = &_queue[index * 2];
			const float *b = a + 2;

			out[i * 2] += (a[0] + (b[0] - a[0]) * fraction) * _gain;
			out[i * 2 + 1] += (a[1] + (b[1] - a[1]) * fraction) * _gain;
			_phase += _step;
		}

		size_t whole = static_cast<size_t>(_phase);

		_read += whole;
		_phase -= static_cast<double>(whole);

		// (what was played is let go now and then)
		if (_read > 48000) {
			_queue.erase(_queue.begin(), _queue.begin() + static_cast<ptrdiff_t>(_read * 2));
			_read = 0;
		}
	}

private:
	void setRate(int rate) {
		if (rate > 0)
			_step = static_cast<double>(rate) / soundengine::AudioMixer::kSampleRate;
	}

	std::unique_ptr<TAudioDecoder> _decoder;
	bool _ready = false;
	bool _paused = false;
	float _gain = 1.0f;
	double _step = 1.0;
	double _phase = 0.0;
	std::vector<float> _queue;   // frames of two floats at the rate of the track
	size_t _read = 0;            // the frame of the queue that is played now
};

/** A picture that is decoded and waits for its time (the planes are the decoder's, copied). */
struct QueuedPicture {
	long long _timeMs = 0;
	int _width = 0;
	int _height = 0;
	int _chromaShiftX = 1;
	int _chromaShiftY = 1;
	int _strides[3] = {0, 0, 0};
	std::vector<uint8_t> _planes[3];
};

class TMatroskaMoviePlayer : public TMoviePlayer {
public:
	~TMatroskaMoviePlayer() override {
		Close();
	}

	bool Open(const wxString &path, const TMovieSettings &settings) override;
	bool Frame(const std::function<void(void *)> &eventFunction) override;
	void Close() override;

	void Pause() override {
		if (_paused)
			return;

		_position = currentTime();
		_paused = true;
		_audio.SetPaused(true);
	}

	void Resume() override {
		if (!_paused)
			return;

		_started = wxGetLocalTimeMillis();
		_paused = false;
		_audio.SetPaused(false);
	}

	void Seek(float seconds) override;

	float GetTime() override {
		return static_cast<float>(currentTime()) / 1000.0f;
	}

	float GetDuration() override {
		return static_cast<float>(_file.GetDurationMs()) / 1000.0f;
	}

	float GetCompletition() override {
		long long length = _file.GetDurationMs();

		return length > 0 ? static_cast<float>(currentTime()) * 1000.0f / static_cast<float>(length) : 0.0f;
	}

	int GetWidth() override {
		return _width;
	}

	int GetHeight() override {
		return _height;
	}

	void SetBlend(int blend) override {
		_blend = blend;
	}

	void SetColour(const wxColour &colour) override {
		_colour = colour;
	}

	void SetLoop(bool loop) override {
		_loop = loop;
	}

	bool Draw(float x, float y, float width, float height) override;

private:
	long long currentTime() const {
		return _paused ? _position : _position + (wxGetLocalTimeMillis() - _started);
	}

	bool startDecoder();
	void stopDecoder();
	/** Gives the decoder the next block and keeps the picture that comes of it; false when there is none left. */
	bool decodeNext();
	/** Decodes the audio that is due in the next half second. */
	void decodeAudio();
	/** Decodes the pictures that are due; false when the movie is over. */
	bool advance();
	void convertPicture(const QueuedPicture &picture);
	void releasePicture();
	void drawPicture(float x, float y, float width, float height);
	void drawSubtitles(long long time);
	void parseSubtitles(const TMatroskaFile::Track &track);
	unsigned int colourValue() const {
		return (static_cast<unsigned int>(_colour.alpha) << 24) | (static_cast<unsigned int>(_colour.blue) << 16) |
		       (static_cast<unsigned int>(_colour.green) << 8) | static_cast<unsigned int>(_colour.red);
	}

	TMatroskaFile _file;
	TMovieSettings _settings;
	bool _open = false;
	std::unique_ptr<TVideoDecoder> _video;
	TMatroskaFile::Track _videoTrack;
	std::vector<size_t> _videoBlocks;      // the indexes (of the blocks of the file) of the pictures, in the order of the file
	std::vector<long long> _times;         // the times of the pictures, in the order of display
	size_t _nextVideo = 0;                 // the next block to give to the decoder
	size_t _decoded = 0;                   // the pictures that the decoder has given
	std::deque<QueuedPicture> _pictures;   // the ones decoded and not shown, in the order of display
	std::vector<SubtitleCue> _cues;
	int _width = 0;
	int _height = 0;
	long long _frameMs = 40;               // the time one picture is shown, for the last one
	TSpriteHandle *_picture = nullptr;     // the picture that is shown now
	bool _hasPicture = false;
	bool _paused = false;
	bool _loop = false;
	bool _over = false;
	int _blend = 0;
	wxColour _colour = wxColour(255, 255, 255, 255);
	long long _position = 0;               // the time of the movie when the clock was set (milliseconds)
	long long _started = 0;                // the time of the system then
	std::vector<uint8_t> _data;
	TMovieAudio _audio;
	bool _hasAudio = false;
	std::vector<size_t> _audioBlocks;      // the indexes of the packets of the audio track
	size_t _nextAudio = 0;
};

bool TMatroskaMoviePlayer::Open(const wxString &path, const TMovieSettings &settings) {
	Close();
	_settings = settings;

	if (!_file.Open(std::string(static_cast<const char *>(path.mb_str()))))
		return false;

	const TMatroskaFile::Track *video = _file.FindTrack(TMatroskaFile::kVideo);

	if (!video || !CreateVideoDecoder(video->_codecId))
		return false;

	_videoTrack = *video;
	_width = video->_width;
	_height = video->_height;

	if (video->_defaultDurationNs > 0)
		_frameMs = std::max<long long>(1, video->_defaultDurationNs / 1000000);

	_videoBlocks.clear();
	_times.clear();

	const std::vector<TMatroskaFile::Block> &blocks = _file.GetBlocks();

	for (size_t i = 0; i < blocks.size(); i++) {
		if (blocks[i]._track == video->_number) {
			_videoBlocks.push_back(i);
			_times.push_back(blocks[i]._timeMs);
		}
	}

	if (_videoBlocks.empty())
		return false;

	std::sort(_times.begin(), _times.end());

	// (a file that does not say how long a picture is shown: the average of the times)
	if (video->_defaultDurationNs <= 0 && _times.size() > 1)
		_frameMs = std::max<long long>(1, (_times.back() - _times.front()) / static_cast<long long>(_times.size() - 1));

	// the subtitles of the language of the game (none: no subtitles)
	_cues.clear();

	if (!settings.subtitleLanguage.IsEmpty()) {
		std::string language(static_cast<const char *>(settings.subtitleLanguage.mb_str()));

		for (const TMatroskaFile::Track &track : _file.GetTracks()) {
			if (track._type == TMatroskaFile::kSubtitle && isLanguage(track._language, language)) {
				parseSubtitles(track);
				break;
			}
		}
	}

	// the audio: the track of the language of the game (the first one when there is none like it)
	_hasAudio = false;
	_audioBlocks.clear();

	const TMatroskaFile::Track *audio = nullptr;
	std::string audioLanguage(static_cast<const char *>(settings.audioLanguage.mb_str()));

	for (const TMatroskaFile::Track &track : _file.GetTracks()) {
		if (track._type != TMatroskaFile::kAudio || (track._codecId != "A_VORBIS" && track._codecId != "A_AAC"))
			continue;

		if (!audio)
			audio = &track;

		if (!audioLanguage.empty() && isLanguage(track._language, audioLanguage)) {
			audio = &track;
			break;
		}
	}

	if (audio && _audio.Open(*audio)) {
		_hasAudio = true;
		_audio.SetGain(static_cast<float>(settings.volume) / 100.0f);

		for (size_t i = 0; i < blocks.size(); i++) {
			if (blocks[i]._track == audio->_number)
				_audioBlocks.push_back(i);
		}
	}

	if (!startDecoder())
		return false;

	_nextAudio = 0;
	_position = 0;
	_started = wxGetLocalTimeMillis();
	_paused = false;
	_over = false;
	_hasPicture = false;
	_nextVideo = 0;
	_decoded = 0;
	_pictures.clear();
	_open = true;
	return true;
}

void TMatroskaMoviePlayer::Close() {
	_audio.Close();
	_hasAudio = false;
	_audioBlocks.clear();
	stopDecoder();
	releasePicture();
	_file.Close();
	_videoBlocks.clear();
	_times.clear();
	_pictures.clear();
	_cues.clear();
	_open = false;
}

bool TMatroskaMoviePlayer::startDecoder() {
	stopDecoder();
	_video = CreateVideoDecoder(_videoTrack._codecId);
	return _video && _video->Open(_videoTrack);
}

void TMatroskaMoviePlayer::stopDecoder() {
	_video.reset();
}

void TMatroskaMoviePlayer::releasePicture() {
	if (_picture) {
		_picture->Release();

		if (_picture->GetRefCount() == 0 && graphics)
			graphics->OnSpriteHandleReleased(_picture);

		_picture = nullptr;
	}
}

/** The text of the lines of an ASS track: the ninth field of the block ("ReadOrder, Layer, Style, Name, MarginL, MarginR, MarginV,
 *  Effect, Text"), without the override codes in braces; "\N" is a new line and "\h" a space. */
void TMatroskaMoviePlayer::parseSubtitles(const TMatroskaFile::Track &track) {
	std::vector<uint8_t> data;

	for (const TMatroskaFile::Block &block : _file.GetBlocks()) {
		if (block._track != track._number || !_file.ReadBlock(block, data))
			continue;

		std::string line(data.begin(), data.end());
		size_t at = 0;

		for (int field = 0; field < 8 && at != std::string::npos; field++) {
			at = line.find(',', at);

			if (at != std::string::npos)
				at++;
		}

		if (at == std::string::npos)
			continue;

		std::string raw = line.substr(at);
		std::string clean;

		for (size_t i = 0; i < raw.size(); i++) {
			if (raw[i] == '{') {
				size_t close = raw.find('}', i);

				if (close != std::string::npos) {
					i = close;
					continue;
				}
			}

			if (raw[i] == '\\' && i + 1 < raw.size()) {
				char code = raw[i + 1];

				if (code == 'N' || code == 'n') {
					clean += '\n';
					i++;
					continue;
				}

				if (code == 'h') {
					clean += ' ';
					i++;
					continue;
				}
			}

			clean += raw[i];
		}

		if (clean.empty())
			continue;

		SubtitleCue cue;

		cue._start = block._timeMs;
		cue._end = block._timeMs + block._durationMs;
		cue._text = clean;
		_cues.push_back(cue);
	}
}

/** The colours of a picture of planes (the limited range of BT.601, what swscale makes of a picture that does not say) as RGBA pixels,
 *  in a sprite of the backend. */
void TMatroskaMoviePlayer::convertPicture(const QueuedPicture &picture) {
	if (!graphics || picture._width <= 0 || picture._height <= 0)
		return;

	const int width = picture._width;
	const int height = picture._height;
	std::vector<uint8_t> rgba(static_cast<size_t>(width) * height * 4);

	for (int y = 0; y < height; y++) {
		const uint8_t *lumaRow = picture._planes[0].data() + static_cast<ptrdiff_t>(y) * picture._strides[0];
		const uint8_t *uRow = picture._planes[1].data() + static_cast<ptrdiff_t>(y >> picture._chromaShiftY) * picture._strides[1];
		const uint8_t *vRow = picture._planes[2].data() + static_cast<ptrdiff_t>(y >> picture._chromaShiftY) * picture._strides[2];
		uint8_t *out = &rgba[static_cast<size_t>(y) * width * 4];

		for (int x = 0; x < width; x++) {
			int luma = (lumaRow[x] - 16) * 298;
			int u = uRow[x >> picture._chromaShiftX] - 128;
			int v = vRow[x >> picture._chromaShiftX] - 128;
			int red = (luma + 409 * v + 128) >> 8;
			int green = (luma - 100 * u - 208 * v + 128) >> 8;
			int blue = (luma + 516 * u + 128) >> 8;

			out[0] = static_cast<uint8_t>(std::min(255, std::max(0, red)));
			out[1] = static_cast<uint8_t>(std::min(255, std::max(0, green)));
			out[2] = static_cast<uint8_t>(std::min(255, std::max(0, blue)));
			out[3] = 255;
			out += 4;
		}
	}

	TSpriteHandle *sprite = nullptr;

	if (graphics->CreateSprite(&sprite, reinterpret_cast<const char *>(rgba.data()), width, height, 4, width * 4, false)) {
		releasePicture();
		_picture = sprite;
		_hasPicture = true;
		_width = width;
		_height = height;
	}
}

void TMatroskaMoviePlayer::decodeAudio() {
	if (!_hasAudio)
		return;

	const std::vector<TMatroskaFile::Block> &blocks = _file.GetBlocks();
	long long until = currentTime() + 500;

	while (_nextAudio < _audioBlocks.size() && blocks[_audioBlocks[_nextAudio]]._timeMs <= until) {
		if (_file.ReadBlock(blocks[_audioBlocks[_nextAudio]], _data))
			_audio.Decode(_data);

		_nextAudio++;
	}
}

bool TMatroskaMoviePlayer::decodeNext() {
	TMovieImage image;
	bool got = false;

	if (_nextVideo < _videoBlocks.size()) {
		const TMatroskaFile::Block &block = _file.GetBlocks()[_videoBlocks[_nextVideo++]];

		if (!_file.ReadBlock(block, _data) || !_video->Decode(_data, block._timeMs))
			return true;

		got = _video->GetImage(image, false);
	} else {
		// (no more blocks: the pictures that the decoder holds back for the order of display)
		got = _video->GetImage(image, true);

		if (!got)
			return false;
	}

	if (!got)
		return true;

	QueuedPicture picture;

	picture._timeMs = image._timeMs;
	picture._width = image._width;
	picture._height = image._height;
	picture._chromaShiftX = image._chromaShiftX;
	picture._chromaShiftY = image._chromaShiftY;

	for (int i = 0; i < 3; i++) {
		int shiftY = i == 0 ? 0 : image._chromaShiftY;
		int rows = (image._height + (1 << shiftY) - 1) >> shiftY;

		picture._strides[i] = image._strides[i];
		picture._planes[i].assign(image._planes[i], image._planes[i] + static_cast<size_t>(rows) * image._strides[i]);
	}

	_pictures.push_back(std::move(picture));
	_decoded++;
	return true;
}

bool TMatroskaMoviePlayer::advance() {
	long long time = currentTime();

	decodeAudio();

	// the pictures that are due: the next one in the order of display is, and the decoder may need more blocks before it gives it.
	// (A picture that is late is dropped as soon as a later one is also due, so that a seek decodes from the key frame without
	// keeping the pictures on the way; the queue is kept short in any case.)
	while (_decoded < _times.size() && _times[_decoded] <= time && _pictures.size() < 16) {
		if (!decodeNext()) {
			_decoded = _times.size();
			break;
		}

		while (_pictures.size() > 1 && _pictures[1]._timeMs <= time)
			_pictures.pop_front();
	}

	// the picture to show: the newest of those whose time has come
	if (!_pictures.empty() && _pictures.front()._timeMs <= time) {
		while (_pictures.size() > 1 && _pictures[1]._timeMs <= time)
			_pictures.pop_front();

		convertPicture(_pictures.front());
		_pictures.pop_front();
	}

	if (_decoded >= _times.size() && _pictures.empty()) {
		long long end = _times.back() + _frameMs;

		if (time >= end) {
			if (!_loop)
				return false;

			Seek(0.0f);
		}
	}

	return true;
}

void TMatroskaMoviePlayer::Seek(float seconds) {
	if (!_open)
		return;

	const std::vector<TMatroskaFile::Block> &blocks = _file.GetBlocks();
	long long target = std::max<long long>(0, static_cast<long long>(seconds * 1000.0f));

	// the last key frame at or before the time: the decoding goes on from there
	size_t index = 0;

	for (size_t i = 0; i < _videoBlocks.size(); i++) {
		const TMatroskaFile::Block &block = blocks[_videoBlocks[i]];

		if (block._timeMs > target)
			break;

		if (block._keyFrame)
			index = i;
	}

	if (_video)
		_video->Reset();
	else
		startDecoder();

	_pictures.clear();

	if (_hasAudio) {
		// (the packet before the time too: the windows of the blocks overlap)
		_audio.Flush();
		_nextAudio = 0;

		while (_nextAudio + 1 < _audioBlocks.size() && blocks[_audioBlocks[_nextAudio + 1]]._timeMs < target)
			_nextAudio++;
	}

	_nextVideo = index;
	// (the pictures before the key frame in the order of display are not made again)
	_decoded = static_cast<size_t>(std::lower_bound(_times.begin(), _times.end(), blocks[_videoBlocks[index]]._timeMs) - _times.begin());
	_position = target;
	_started = wxGetLocalTimeMillis();
	_over = false;
}

bool TMatroskaMoviePlayer::Frame(const std::function<void(void *)> &eventFunction) {
	if (!_open || _over)
		return false;

	SDL_PumpEvents();

	SDL_Event event;

	while (SDL_PeepEvents(&event, 1, SDL_GETEVENT, 0, 0xFFFF) > 0) {
		if (event.type == SDL_QUIT || (_settings.skippable && (event.type == SDL_KEYDOWN || event.type == SDL_MOUSEBUTTONUP))) {
			_over = true;
			return false;
		}

		if (eventFunction)
			eventFunction(&event);
	}

	soundengine::AudioMixer::Get().Pump();

	if (!advance()) {
		_over = true;
		return false;
	}

	// the picture in the middle of the window, as big as it can be with its proportions
	float windowWidth = static_cast<float>(_settings.videoResolution.x > 0 ? _settings.videoResolution.x : graphics->GetWidth());
	float windowHeight = static_cast<float>(_settings.videoResolution.y > 0 ? _settings.videoResolution.y : graphics->GetHeight());

	graphics->BeforeDrawScene(true, 0);

	wxRect screen;

	screen.x = 0;
	screen.y = 0;
	screen.width = static_cast<int>(windowWidth);
	screen.height = static_cast<int>(windowHeight);
	graphics->DrawBox(screen, 0xFF000000u, 1.0f);

	if (_width > 0 && _height > 0) {
		float scale = std::min(windowWidth / static_cast<float>(_width), windowHeight / static_cast<float>(_height));
		float width = static_cast<float>(_width) * scale;
		float height = static_cast<float>(_height) * scale;

		drawPicture((windowWidth - width) / 2.0f, (windowHeight - height) / 2.0f, width, height);
	}

	drawSubtitles(currentTime());
	graphics->AfterDrawScene(true, true);
	graphics->Swap();
	return true;
}

void TMatroskaMoviePlayer::drawPicture(float x, float y, float width, float height) {
	if (!_picture || !_hasPicture)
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
	graphics->Draw(_picture, source, destination, 1.0f, false, colourValue(), -1, 0.0f, center, 1.0f, 1.0f, 0);
}

/** The lines that are due, in the font of the subtitles at the position the game gives (the middle of the text, its first line). */
void TMatroskaMoviePlayer::drawSubtitles(long long time) {
	if (_cues.empty() || !_settings.fontManager)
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

	for (const SubtitleCue &cue : _cues) {
		if (time < cue._start || time >= cue._end)
			continue;

		wxString text;

		toUTF(&text, cue._text.c_str());
		wxPoint size;

		font->GetTextDimension(text, size);

		int lines = 1 + static_cast<int>(std::count(cue._text.begin(), cue._text.end(), '\n'));
		wxPoint where = _settings.subtitlePosition;

		// (a text of several lines ends at the position, so that it does not leave the window)
		where.y -= size.y * (lines - 1) / lines;
		font->PrintText(text, TextAlignmentEnum::kCenter, where, 1.0f, -1, nullptr);
	}
}

bool TMatroskaMoviePlayer::Draw(float x, float y, float width, float height) {
	if (!_open || _over)
		return false;

	if (!advance()) {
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

/** The player of the movies of the game (what TMovie makes unless the platform has its own). */
TMoviePlayer *CreateMatroskaMoviePlayer() {
	return new TMatroskaMoviePlayer();
}

} // End of namespace Visionnaire
