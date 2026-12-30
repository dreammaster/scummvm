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

#ifndef VISIONNAIRE_VSPLAYER_CONTROL_GAME_CONTROL_H
#define VISIONNAIRE_VSPLAYER_CONTROL_GAME_CONTROL_H

#include "common/std/list.h"
#include "common/std/map.h"
#include "common/std/utility.h"
#include "common/std/vector.h"
#include "common/str.h"
#include "common/ustr.h"
#include "visionnaire/stubs/sdl_stub.h"
#include "visionnaire/vsplayer/t_console.h"
#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/vsplayer/tg_dialog.h"
#include "visionnaire/vsplayer/tg_text.h"
#include "visionnaire/utils/tween.h"
#include "visionnaire/vsplayer/control/t_scene_control.h"
#include "visionnaire/vstables/ts_text.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/vscommon/font_manager.h"
#include "visionnaire/vsplayer/control/master_control.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

class TMSavegame;

struct SGameAction {
	int a = 0;
	bool flag = false;
	int msg = 0;
	TVisObjRef target;
};

class TGameControl : public TMasterControl {
public:
	TGameControl();
	~TGameControl() override;

	bool Update() override;
	bool DisplayDialog() override;
	bool DisplayTexts() override;
	bool DisplayConsole() override;
	void DisplayInSceneConsole() override;
	void HandleMouseMove(const wxPoint &pos, bool isHolding) override;
	void HandleMouseUp(const wxPoint &pos, TMouseMessageEnum msg) override;
	void HandleMouseHolding(const wxPoint &pos) override;

	void UpdateTexts();
	TSceneControl *GetSceneControl();
	TGScene *GetScene();
	TGCharacter *GetCurrentCharacter();
	TGCharacter *GetCurrentCharacterPointer() const;
	TGCharacter *GetCharacter(const TVisObjRef &character);
	TGCharacter *GetCharacterPointer(const TVisObjRef &character) const;
	TGCharacter *GetCharacterPointerEx(const TVisObjRef &character) const;
	Std::vector<TGCharacter *> &GetAllCharacters();
	TGInterface *GetInterface(const TVisObjRef &interfaceObj) const;
	TManagedObject *GetObject(const TVisObjRef &object) const;
	TGObjectManager *GetObjectManager();
	void SkipCurrentText();
	void UpdateCurrentObject();
	void RegisterHookFunctionSceneMousePosition(const wxString &name);
	/** Asks the script function of the hook "sceneMousePosition" for the position of the mouse in the scene. */
	wxPoint CallSceneMousePositionHook(const wxPoint &pos);
	TConsole *GetConsole();

	int ConvertControllerButtonToSymKey(SDL_ControllerButtonEvent button);
	wxString ConvertControllerAxisToUnicode(SDL_GameControllerAxis axis);
	void StartGameAction(TKeyboardMessageEnum msg, const wxString &name, int a, unsigned short b);
	void UpdateAspectRatio();
	void InitAfterLoadingScreen();
	void SaveEventHandlers();
	void ExecuteStartingAction();
	void InitInterfaces();
	void SetCharacterInterfaces();
	void InitFonts();
	void InitScripts();
	TVisionaireGame *GetGameSystem();
	TVisionaireGame *GetVisionaire();
	/** The mouse position as the scripts see it (after the scene mouse position hook; (-1,-1) before the
	 *  mouse moved). */
	const wxPoint &GetScriptMousePosition() const {
		return _lastHookMousePos;
	}
	void ScrollToCharacterIfNeeded(const TVisObjRef &character);
	bool MoveScene();
	void CenterScene();
	void SetOnScrollDestination();
	void HandleCharacters();
	void SetAllCharactersOnDestination();
	void ResetState();
	const TGDialog *GetDialog() const;
	void StartDialog(const TVisObjRef &dialog);
	void EndDialog();
	void StartText(const TVisObjRef &text, TGCharacter *character, TextAlignmentEnum alignment,
	               const TVisObjRef &target, const wxPoint &pos);
	void StartBackgroundText(const TVisObjRef &text, TGCharacter *character, TextAlignmentEnum alignment,
	                         const TVisObjRef &target, const wxPoint &pos);
	void ReattachSceneObjectTexts();
	bool IsTextActive(const TVisObjRef &text) const;
	bool IsNoTextDisplayed() const;
	bool IsTalking(const TVisObjRef &character) const;
	void ClearTexts();
	void ClearCurrentText();
	void ClearText(const TVisObjRef &text);
	void ClearObjectText(const TVisObjRef &object);
	void StartObjectText(const TVisObjRef &text, const TVisObjRef &object, TextAlignmentEnum alignment,
	                     const TVisObjRef &target, const wxPoint &pos);
	const wxFileName &GetGamePath() const;
	bool IsClearingAnimations() const;
	bool SavegameExists(int slot);
	bool DeleteSavegame(int slot);
	void Save();
	void SaveGame(int slot);
	/** Saves to, and loads from, a savegame slot for ScummVM's menu and launcher. */
	bool SaveSlot(int slot, const wxString &name);
	bool LoadSlot(int slot);
	/** Whether the game is in a state that can be saved or replaced. */
	bool CanSaveSlot();
	bool CanLoadSlot();
	bool UnregisterEventHandlerMainLoop(const wxString &name);
	void UpdateRandomTimers();
	void UpdateWalkingSounds();
	bool PreLoad(wxString &filePath, wxString &warning, bool isEditor);
	void AdjustInterfacesOnScreen(bool force, TPaintControl *scene);
	void SetInterfaces();
	void SetCharacterActiveCommand();
	void ChangeCharacter(const TVisObjRef &character, bool immediate, const TVisObjRef &scene);
	Std::list<TGInterface *> GetActiveInterfaces() const;
	Std::list<TGInterface *> GetAllInterfaces() const;
	bool InitCharacters();
	void InitGameActions();
	bool Init();
	// `extra` is passed through to LoadDataGame's own second argument, untouched otherwise - its role isn't
	// resolved.
	bool LoadAndInitGame(wxString &filePath, const wxString &extra, wxString language, bool isEditor);
	bool ReplaceGame(wxFileName file, bool isEditor);
	void HandleEngineEvent(const Common::String &name, const Common::String &arg);
	void HandleKeyEvent(TKeyboardMessageEnum msg, const wxString &key, int a, unsigned short b);
	void HandleControllerAxis(SDL_GameControllerAxis axis, int value, int index);
	void HandleControllerButtonRelease(SDL_ControllerButtonEvent button, int index);
	void HandleControllerButtonHit(SDL_ControllerButtonEvent button, int index);
	void PushEngineEvent(const Common::String &name, const Common::String &arg);
	void SetDelay(double seconds, const Common::String &name);
	void SetDelay(double seconds, int id);
	void RegisterEventHandlerMainLoop(const wxString &name);
	/** (Night of the Rabbit) The Lua function `name` is called when a character enters or leaves an action area. */
	void RegisterEventHandlerActionArea(const wxString &name);
	bool UnregisterEventHandlerActionArea(const wxString &name);
	/** The registered functions are called with "ENTER" (`enter`) or "LEAVE", the area and the character. */
	void ActionAreaEvent(bool enter, TVisObjRef &area, TVisObjRef &character);
	void GetWalkingSounds(Std::vector<wxFileName> &outSounds);
	void StartTween(const TVisObjTween &tween);
	void LoadEventHandlers();
	bool Load();
	bool LoadGame(TMSavegame *savegame);
	static TTimer &GetStopTime() {
		return *s_stopTime;
	}
	bool LoadGame(int slot);
	void StartTween(const Tween &tween, const Common::String &name);

protected:
	TSceneControl _ownedSceneControl;
	Std::vector<Tween> _pendingTweens;
	// The real vector StartTween(const TVisObjTween&) operates on.
	Std::vector<TVisObjTween> _visObjTweens;
	Std::vector<Common::String> _walkingSoundEventHandlers;
	Std::vector<Std::pair<double, Common::String>> _delaysByName;
	Std::vector<Std::pair<double, int>> _delaysById;
	// Owning: ~TGameControl deletes every element.
	Std::vector<TGCharacter *> _characters;
	// RegisterHookFunctionSceneMousePosition just assigns into a single string field -
	// a plain "last registered hook name," not a map as first guessed.
	Common::U32String _sceneMousePositionHookName;
	TGDialog _dialog;
	TConsole _console;
	TVisionaireGame *_visionaireGame = nullptr;
	Std::vector<SGameAction> _gameActions;
	Std::vector<Common::U32String> _engineEventHandlerNamesMainLoop;
	/** The functions for the action area events; not saved with the other handlers. */
	Std::vector<Common::U32String> _engineEventHandlerNamesActionArea;
	TGObjectManager _objectManager;
	TGCharacter *_currentCharacter = nullptr;
	wxFileName _gamePath;
	bool _isClearingAnimations = false;
	int _spriteCacheCount = 0;
	// The last mouse position re-dispatched through HandleMouseMove, defaulting to a {-1,-1} "no position yet"
	// sentinel.
	wxPoint _lastMousePos{-1, -1};
	TVList _pendingItems;
	// May just be a second cached copy rather than a distinct "previous character" as the name suggests.
	TGCharacter *_previousCharacter = nullptr;
	TGCharacter *_startingCharacter = nullptr;
	TGCharacter *_lastInterfaceCharacter = nullptr;
	Std::unordered_map<int, TGCharacter *> _charactersByHash;
	// Null when no text is currently displayed.
	TGText *_currentText = nullptr;
	Std::list<TGText *> _activeTexts;
	Std::list<TGText *> _sceneTexts;
	wxPoint _savegameClickPos;
	/** Saves the game to the savegame; a name replaces the one the game makes. */
	bool writeSavegame(TMSavegame *savegame, const wxString &name);
	TVList _hoveredInterfaceObjects;
	// Purpose beyond that isn't resolved.
	wxPoint _lastHookMousePos{-1, -1};
	// A distinct, separately-declared `TGText::s_stopTime` exists too; unrelated to this one.
	static TTimer *s_stopTime;
	unsigned int _lastUpdateTicks = 0;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_CONTROL_GAME_CONTROL_H
