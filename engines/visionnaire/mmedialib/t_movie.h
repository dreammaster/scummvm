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

#ifndef VISIONNAIRE_MMEDIALIB_T_MOVIE_H
#define VISIONNAIRE_MMEDIALIB_T_MOVIE_H

#include "common/std/vector.h"
#include "common/func.h"
#include "common/ptr.h"

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TPictureIO;
class TFontManager;
class TSoundManager;

/** What a player is told about the movie (the original keeps this in globals of its ffplay: g_subtitleLanguage ...). */
struct TMovieSettings {
	wxPoint subtitlePosition;        ///< kGameVideoSubtitlePosition: where the subtitles are
	wxString subtitleLanguage;       ///< kGameVideoSubtitleLanguage
	wxString audioLanguage;          ///< kGameVideoAudioLanguage
	wxPoint videoResolution;         ///< the size the picture is shown in (kGameWindowResolution)
	bool skippable = false;          ///< a key or a click ends the movie
	TPictureIO *pauseScreen = nullptr;   ///< kGameVideoPauseScreen: the picture shown while the movie is paused (owned by the caller)
	TFontManager *fontManager = nullptr; ///< the fonts of the subtitles
	int fontId = 0;                  ///< the id of the font object, packed (see PackVisId)
	TSoundManager *soundManager = nullptr;  ///< null for a movie a script opened
	int volume = 100;                ///< the lower of the volume of the movies and the global volume (0 to 100)
};

/** The player of one movie: the part of the original that is its ffplay. */
class TMoviePlayer {
public:
	typedef Common::Functor1<void *, void> EventFunction;

	virtual ~TMoviePlayer() {}

	/** Starts the movie in `path` (a file the player can read). False when it cannot. */
	virtual bool Open(const wxString &path, const TMovieSettings &settings) = 0;
	/** One turn of the loop of the movie: reads the input, decodes and shows what is due. The mouse, touch and controller
	 *  events are given to `eventFunction` (null: nobody wants them). False when the movie is over. */
	virtual bool Frame(EventFunction *eventFunction) = 0;
	/** Closes the movie (the player can be thrown away then). */
	virtual void Close() = 0;
	virtual void Pause() = 0;
	virtual void Resume() = 0;
	/** Goes to the time `seconds`. */
	virtual void Seek(float seconds) = 0;
	virtual float GetTime() = 0;
	virtual float GetDuration() = 0;
	/** How much of the movie was played, in thousandths. */
	virtual float GetCompletition() = 0;
	virtual int GetWidth() = 0;
	virtual int GetHeight() = 0;
	/** How the picture is mixed with the screen (the number the script gave as `blend`). */
	virtual void SetBlend(int blend) = 0;
	/** The colour (red, green, blue, alpha) the picture is multiplied by. */
	virtual void SetColour(const wxColour &colour) = 0;
	virtual void SetLoop(bool loop) = 0;
	/** Draws the current picture at once in the rectangle (a script draws the movie itself: the player does not look at
	 *  the input and the clock). The sizes are -1 for the size of the picture, a negative number of the game for the
	 *  window. False when there is nothing to draw (the movie is over). */
	virtual bool Draw(float x, float y, float width, float height) = 0;
};

/** Makes the player of the movies of the platform; null when there is none (the ScummVM engine provides it, here it is
 *  whatever `g_createMoviePlayer` makes, which is nothing to begin with). */
TMoviePlayer *CreateMoviePlayer();
extern TMoviePlayer *(*g_createMoviePlayer)();

/** The player of the movies of the game (t_movie_player_mkv.cpp: Matroska files with VP8 video), which is what `g_createMoviePlayer` is at first. */
TMoviePlayer *CreateMatroskaMoviePlayer();

class TMovie {
public:
	TMovie();
	~TMovie();

	TMovie(const TMovie &) = delete;
	TMovie &operator=(const TMovie &) = delete;

	/** Makes the player (`preview`: the editor's simple preview, which draws by itself). False when there is none. */
	bool Initialize(bool preview);
	/** Starts the movie `file`. The parameters are those of TMovie::PlayCutScene() of the original; `showBlackScreenAfter`
	 *  is kGameShowBlackScreenAfterVideo. False when it cannot be played. */
	bool PlayCutScene(const wxFileName &file, const TMovieSettings &settings, bool encrypted, bool showBlackScreenAfter);
	/** One frame of the movie: true while it goes on (false: it is over, and Finish() has been called). */
	bool OneFrame();
	void Finish();
	void Pause();
	void Resume();
	void Seek(float seconds);
	float GetTime();
	float GetDuration();
	float GetCompletition();
	int GetWidth();
	int GetHeight();
	void SetBlend(int blend);
	void SetColour(const wxColour &colour);
	void SetLoop(bool loop);
	bool NowaitDraw(float x, float y, float width, float height);
	/** A movie a script opened (nothing: the original does nothing here). */
	void SetInScene() {}

	/** Called for each frame to draw what is around the picture. */
	Common::SharedPtr<Common::Functor0<void> > _drawFunction;
	/** Called with the SDL event for a mouse, touch or controller event. */
	Common::SharedPtr<TMoviePlayer::EventFunction> _eventFunction;
	/** The Lua stack at the time a script opened the movie, for graphics.openedVideos(). */
	wxString _callstack;

	/** The movie that is played from the file `_path`, whose name in the game is `_file`. */
	wxString _path;
	wxFileName _file;

	/** All the movies that exist (`openMovies`). */
	static Std::vector<TMovie *> s_openMovies;

private:
	bool _preview = false;
	bool _blackScreenAfter = false;
	bool _deleteFile = false;
	bool _scrambleAgain = false;
	TMoviePlayer *_player = nullptr;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_MMEDIALIB_T_MOVIE_H
