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

#ifndef VISIONNAIRE_VSPLAYER_CONTROL_MASTER_CONTROL_H
#define VISIONNAIRE_VSPLAYER_CONTROL_MASTER_CONTROL_H

#include "common/std/list.h"
#include "common/std/vector.h"
#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/vsplayer/tg_interface.h"
#include "visionnaire/vsplayer/tg_object_manager.h"
#include "visionnaire/vsplayer/t_game_client_sdk.h"
#include "visionnaire/mmedialib/t_movie.h"
#include "visionnaire/vsplayer/t_paint_control.h"
#include "visionnaire/utils/t_signal_data.h"
#include "visionnaire/utils/t_signal_slot.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vstables/visionaire_game.h"
#include "visionnaire/vsplayer/control/cursor_control.h"
#include "visionnaire/vsplayer/control/loading_control.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

class TSceneControl;

/**
 * What happens to the sounds while a movie plays: 0 and 1 pause them all (and let them go on when the movie is
 * over - only for 1), 2 leaves them alone, 3 stops them all.
 */
enum class HandleSoundsEnum { kDefault = 0, kPause = 1, kContinue = 2, kStop = 3 };
// What the mouse did, as ShowFrame() (app_functions.cpp) makes it a message for the game.
enum class TMouseMessageEnum {
	kNone = 0,
	kMove = 1,
	kLeftDoubleClick = 2,
	kLeftDown = 3,
	kLeftUp = 4,
	kLeftLongClick = 5,
	kLeftHold = 6,
	kValue7 = 7,
	kRightDown = 8,
	kRightUp = 9,
	kMiddleDown = 10,
	kMiddleUp = 11,
	kWheelUp = 12,
	kWheelDown = 13,
};
// What happened at the keyboard or a controller.
enum class TKeyboardMessageEnum {
	kKeyDown = 1,
	kKeyUp = 2,
	kText = 3,
	kControllerButtonHit = 4,
	kControllerButtonRelease = 5,
	kAxisMove = 6,
	kControllerAdded = 7,
	kControllerRemoved = 8,
	kControllerRemapped = 9,
};

// What the loading screen is made of, taken from the first loading record of the game.
struct SLoadingScreen {
	TSprite background;
	TSprite status;
	bool fillForward = false;
	Common::U32String music;
	wxPoint statusPosition;
	int windowWidth = 0;
	int windowHeight = 0;
};

void FillLoadingScreen(SLoadingScreen &screen, const TVisObjRef &source);

struct TMouseEventHandler {
	wxString name;
	Std::vector<unsigned int> mouseButtonFilter;  // the messages it is called for (none: never called)
};

struct TKeyboardEventHandler {
	wxString name;
};

class TMasterControl : public TSignalSlot, public TPaintControl {
public:
	TMasterControl();
	virtual ~TMasterControl();

	void Signal(const TSignalData &signal, TSignalData &result) override;

	virtual bool Update() = 0;
	virtual bool DisplayDialog() = 0;
	virtual bool DisplayTexts() = 0;
	virtual bool DisplayConsole() = 0;
	virtual void DisplayInSceneConsole() = 0;
	virtual void HandleMouseMove(const wxPoint &pos, bool isHolding) = 0;
	virtual void HandleMouseUp(const wxPoint &pos, TMouseMessageEnum msg) = 0;
	virtual void HandleMouseHolding(const wxPoint &pos) = 0;

	void QuitGame();
	bool GetQuitGame() const;
	void SetClearMessage();
	bool GetClearMessage();

	TPaintControl *GetMainControl();
	TCursorControl *GetCursorControl();
	TSoundManager *GetSoundManager() const;
	TFontManager *GetFontManager();
	TGameClientSDK *GetGameClientSDK() const;

	void SetLoadingScreen(SLoadingScreen &screen);
	void ShowLoadingScreen();

	void CleanUp();
	void EnableMovies(bool enable);

	// Hides (doesn't override) TPaintControl::Draw() - the original really does have two distinct Draw entry
	// points - so making that explicit rather than suppressing the compiler's warning.
	using TPaintControl::Draw;
	void Draw(bool lock);
	void DrawInterfaces();
	void ScrollUpdate();

	int PlayAVI(const wxFileName &file, bool skippable, HandleSoundsEnum handleSounds);
	bool IsVideoPlaying() const;
	bool VideoFrame();
	/** (Night of the Rabbit) What a script does to the movie that plays: nothing when none does. */
	void MoviePause();
	void MovieResume();
	void SkipMovie();
	void MovieEvent(void *sdlEvent);
	/** Gives an input event to the movie that plays. */
	void MovieInput(SDL_Event &event);
	/** ScummVM pauses or goes on while a movie may play. */
	void MovieEnginePause(bool pause);

	bool UnregisterEngineEventHandler(const wxString &name);
	bool UnregisterKeyboardEventHandler(const wxString &name);
	bool UnregisterMouseEventHandler(const wxString &name);
	void RegisterEngineEventHandler(const wxString &name);
	void RegisterMouseEventHandler(const wxString &name, const Std::vector<int> &filter);
	void RegisterKeyboardEventHandler(const wxString &name);
	void ProcessMessage(TMouseMessageEnum msg, const wxPoint &pos);
	void ProcessMessage(TMouseMessageEnum msg, const wxPoint &pos, float a, float b, int c);

	void GetWindowSize(int *width, int *height) const;
	const wxPoint &GetMousePos() const;
	bool IsScrolling() const;

	void StartEarthquake(int amount, int jitterInterval);
	void StopEarthquake();

protected:
	// TGameControl embeds an actual TSceneControl by value and points this
	// at it (TMasterControl's own constructor never sets it - see
	// game_control.cpp); protected rather than private for that reason.
	TSceneControl *_sceneControl = nullptr;

	// TGameControl reads this directly - a TMasterControl-only accessor was never called at those sites, so this
	// is protected rather than private for the same reason as _sceneControl above.
	TVisionaireGame *_visionaire = nullptr;

	// TGameControl reads both directly - same reasoning as _sceneControl/_visionaire above. _allInterfaces is
	// every registered interface; _activeInterfaces (formerly named _interfaces, also used by DrawInterfaces
	// above) is the subset currently being drawn.
	Std::list<TGInterface *> _allInterfaces;
	Std::list<TGInterface *> _activeInterfaces;

	// TGameControl reads this directly - same reasoning as _sceneControl/ _visionaire above. Only its size is
	// read there, not any element's content - see HandleEngineEvent's own comment.
	Std::vector<Common::String> _engineEventHandlerNames;

	// TGameControl reads both directly - same reasoning as _sceneControl/_visionaire above.
	TLoadingControl *_loadingControl = nullptr;
	TSoundManager *_soundManager = nullptr;

	// TGameControl reads this directly - same reasoning as _engineEventHandlerNames above. Only its size is read
	// there, not any element's content.
	Std::vector<TKeyboardEventHandler> _keyboardEventHandlers;

	bool _smoothScrolling = false;

	float _timingValueSeconds = 0.0f;

	// TGameControl reads this directly - same reasoning as _engineEventHandlerNames/_keyboardEventHandlers
	// above.
	Std::vector<TMouseEventHandler> _mouseEventHandlers;

	int _windowWidth = 0;
	int _windowHeight = 0;

private:
	TMovie _movie;
	TSprite _sprite1;
	TSprite _sprite2;

	SLoadingScreen _loadingScreen;
	TCursorControl *_cursorControl = nullptr;
	TFontManager *_fontManager = nullptr;
	TGameClientSDK *_gameClientSDK = nullptr;

	TPictureIO *_pauseScreen = nullptr;
	int _handleSounds = 0;
	bool _videoPlaying = false;
	int _loadingScreenCachedWidth = 0;
	int _loadingScreenCachedHeight = 0;
	wxPoint _mousePos;
	bool _isScrolling = false;
	bool _quitGame = false;
	bool _clearMessage = false;
	bool _earthquakeActive = false;
	int _earthquakeAmount = 0;
	int _earthquakeJitterInterval = 0;
	int _earthquakeOffsetX = 0;
	int _earthquakeOffsetY = 0;
	TTimer _earthquakeTimer;
	bool _moviesEnabled = true;
	// A function-local static TTimer in the original (ScrollUpdate(void)::scrollTimer, magic-statics-initialized
	// on first call) - a plain member here since TMasterControl is effectively a singleton anyway.
	TTimer _scrollTimer;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_CONTROL_MASTER_CONTROL_H
