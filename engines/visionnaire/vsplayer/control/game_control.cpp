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

#include "common/savefile.h"
#include "engines/metaengine.h"
#include "visionnaire/visionnaire.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/control/th_game_control.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/baselib/t_composed_file_manager.h"
#include "visionnaire/vsplayer/actions/tg_action.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/tg_interface.h"
#include "visionnaire/vsplayer/handlers/th_character.h"
#include "visionnaire/vsplayer/handlers/th_interface.h"
#include "visionnaire/vsplayer/handlers/th_text.h"
#include "visionnaire/vsplayer/managed/tm_savegame.h"
#include "visionnaire/vsplayer/managed/t_managed_object.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/baselib/t_temp_file.h"
#include "visionnaire/baselib/composed_file.h"
#include "visionnaire/baselib/file.h"
#include "visionnaire/datastruct/table.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/graphicslib/graphics.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/graphicslib/preloaded_pic_manager.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/id.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/visionaire_game.h"
#include "visionnaire/stubs/wx_file_config.h"
#include "visionnaire/baselib/mem_file.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vscommon/scripting/lua_api.h"

namespace Visionnaire {

namespace {
wxCriticalSection EngineEventLock;
Std::vector<Std::pair<Common::String, Common::String>> *EngineEvents = nullptr;

/**
 * EngineVersion::k2009: the key codes of The Whispered World's data are those of SDL 1.2, which gives the arrows
 * 273 to 276 and F1 to F12 282 to 293.
 */
int keyCodeFromSdl12(int code) {
	static const int kArrows[] = { SDLK_UP, SDLK_DOWN, SDLK_RIGHT, SDLK_LEFT };

	if (code >= 273 && code <= 276)
		return kArrows[code - 273];
	if (code >= 282 && code <= 293)
		return SDLK_F1 + (code - 282);
	return code;
}

/**
 * Does this message of the mouse skip a line that is spoken, or pick a line of a dialog? A click or a double
 * click does.
 */
bool isClick(TMouseMessageEnum msg) {
	if (msg == TMouseMessageEnum::kLeftDoubleClick || msg == TMouseMessageEnum::kLeftUp)
		return true;

	return g_engineVersion == EngineVersion::k2009 && (msg == TMouseMessageEnum::kLeftLongClick || msg == TMouseMessageEnum::kRightUp);
}
}  // namespace

TTimer *TGameControl::s_stopTime = nullptr;

TGameControl::TGameControl() {
	_sceneControl = &_ownedSceneControl;

	_visionaireGame = new TVisionaireGame();
	_visionaire = _visionaireGame;

	// The constructor makes *this* the global game-controller singleton itself, rather than leaving that to the
	// caller.
	g_pGameControl = this;

	TComposedFile::onError = [](TComposedFile */*file*/, const Common::String &/*message*/) {};
}

TGameControl::~TGameControl() {
	// Sets _isClearingAnimations before tearing down, then deletes every owned TGCharacter*.
	_isClearingAnimations = true;
	TGAction::ClearActions();
	TGAnimation::ClearAnimations();
	ClearTexts();
	for (TGCharacter *character : _characters)
		delete character;
	_characters.clear();
	EngineEvents->clear();
}

bool TGameControl::Update() {
	{
		wxCriticalSectionLocker locker(EngineEventLock);
		for (auto &event : *EngineEvents)
			HandleEngineEvent(event.first, event.second);
		EngineEvents->clear();
	}

	if (!EngineUpdatePaused) {
		MoveScene();
		UpdateWalkingSounds();
		UpdateRandomTimers();
	}

	debugger.BeginArea(ProfileArea::kValue4, "Animations", -1);
	TGAnimation::ContinueAnimations();
	if (!EngineUpdatePaused)
		HandleCharacters();

	if (!_dialog.IsEmpty()) {
		if (_dialog.IsActiveDialogPart())
			GetCursorControl()->SetActiveCursor();
		else
			GetCursorControl()->SetInactiveCursor();
	} else {
		if (_objectManager.IsCurrentObjectDetectable())
			GetCursorControl()->SetActiveCursor();
		else
			GetCursorControl()->SetInactiveCursor();
	}
	debugger.EndArea(ProfileArea::kValue4, -1);

	debugger.BeginArea(ProfileArea::kValue4, "Texts", -1);
	UpdateTexts();
	debugger.EndArea(ProfileArea::kValue4, -1);

	TGAction::ContinueRunningActions(false);

	debugger.BeginArea(ProfileArea::kValue4, "DeleteActions", -1);
	if (g_engineVersion != EngineVersion::k2009 || !_ownedSceneControl.FadingToNewScene())
		TGAction::DeleteFinishedActions();
	debugger.EndArea(ProfileArea::kValue4, -1);

	if (!EngineUpdatePaused)
		ScrollUpdate();
	_ownedSceneControl.GetScene()->SortAllObjects();
	if (!EngineUpdatePaused)
		_ownedSceneControl.GetScene()->UpdateSnoopAnimAlpha();

	// The sound manager is updated - the streams it plays, and the fades of its sounds.
	debugger.BeginArea(ProfileArea::kValue4, "Sounds", -1);
	GetSoundManager()->Update();
	GetSoundManager()->UpdateSoundFade(false); // (the fade of 5.0.1's sound engine; nothing in the later one)
	debugger.EndArea(ProfileArea::kValue4, -1);

	debugger.BeginArea(ProfileArea::kValue1, "create <sprite path>", -1);
	for (TPictureIO *picture : graphics->GetPreloadedPicManager()->GetPreloadedPictures())
		picture->CreateSprite(false);
	debugger.EndArea(ProfileArea::kValue1, -1);

	if (graphics->GetCacheSpriteCount() != _spriteCacheCount) {
		_spriteCacheCount = graphics->GetCacheSpriteCount();
		graphics->UpdateCache();
	}

	debugger.BeginArea(ProfileArea::kValue4, "Tweens", -1);
	if (!EngineUpdatePaused) {
		double deltaMs = static_cast<double>(g_system->getMillis() - _lastUpdateTicks);

		// (a tween that is over is taken out; the one after it is next)
		for (auto it = _visObjTweens.begin(); it != _visObjTweens.end();) {
			if (!it->update(deltaMs))
				it = _visObjTweens.erase(it);
			else
				++it;
		}

		// Each tween the scripts named sets the Lua variable of its name to its value (a dotted name -
		// "table.field" - by running "name = value", a plain one directly) and ends with the tween.
		for (auto it = _pendingTweens.begin(); it != _pendingTweens.end();) {
			it->Update(static_cast<float>(deltaMs));

			if (it->name.find('.') != Common::String::npos) {
				char value[64];

				snprintf(value, sizeof(value), "%f", it->GetValue());
				LuaDoString(it->name + " = " + value);
			} else {
				LuaSetNumber(it->name, it->GetValue());
			}

			if (it->IsFinished())
				it = _pendingTweens.erase(it);
			else
				++it;
		}

		for (auto it = _delaysByName.begin(); it != _delaysByName.end();) {
			it->first -= deltaMs;
			if (it->first > 0.0) {
				++it;
				continue;
			}
			LuaDoString(it->second);
			it = _delaysByName.erase(it);
		}

		for (auto it = _delaysById.begin(); it != _delaysById.end();) {
			it->first -= deltaMs;
			if (it->first > 0.0) {
				++it;
				continue;
			}
			LuaDoRef(it->second);
			it = _delaysById.erase(it);
		}
	}
	_lastUpdateTicks = g_system->getMillis();
	debugger.EndArea(ProfileArea::kValue4, -1);

	if (!_engineEventHandlerNamesMainLoop.empty() && !MainLoopsPaused) {
		LuaDebugName("MainLoop");

		for (size_t i = 0; i < _engineEventHandlerNamesMainLoop.size(); i++) {
			Std::vector<TArgument *> arguments;
			Std::vector<TArgument *> results;

			LuaExecuteFunction(Common::String(wxString(_engineEventHandlerNamesMainLoop[i]).mb_str()), arguments, results);
		}
	}

	TSteamSDK *steam = GetGameClientSDK()->GetSteam();
	if (steam->GetStatus())
		steam->Update();
	TGalaxySDK *galaxy = GetGameClientSDK()->GetGalaxy();
	if (galaxy->IsActive())
		galaxy->Update();

	return true;
}

bool TGameControl::DisplayDialog() {
	// Only draws/activates the cursor when a dialog is actually active (_dialog's TVisObjRef target is
	// non-empty).
	if (_dialog.IsEmpty())
		return false;
	GetCursorControl()->SetActive(true);
	_dialog.Draw();
	return true;
}

namespace {
// Whether the text is moved and scaled with the scene.
bool ShouldPushMatrices(TGText *text) {
	TGCharacter *speaker = text->GetSpeaker();
	return speaker == nullptr || speaker->GetRef().GetInt(kCharacterMatrixId) != 0;
}
}  // namespace

bool TGameControl::DisplayTexts() {
	// Texts that are over are dropped, then the others are drawn
	for (auto it = _activeTexts.begin(); it != _activeTexts.end();) {
		if (!(*it)->GetTarget().GetBool(kTextActive)) {
			(*it)->ClearText();
			delete *it;
			it = _activeTexts.erase(it);
		} else {
			++it;
		}
	}

	_ownedSceneControl.GetScene()->SetCurrent();

	for (TGText *text : _activeTexts) {
		bool saved = matricesActive;
		matricesActive = ShouldPushMatrices(text);
		text->Draw(1.0f);
		matricesActive = saved;
	}

	if (_currentText == nullptr || !_currentText->GetTarget().GetBool(kTextActive))
		return false;

	bool saved = matricesActive;
	matricesActive = ShouldPushMatrices(_currentText);
	_currentText->Draw(1.0f);
	matricesActive = saved;
	return true;
}

bool TGameControl::DisplayConsole() {
	return _console.Draw();
}

void TGameControl::DisplayInSceneConsole() {
	_console.DrawInScene();
}

void TGameControl::HandleMouseMove(const wxPoint &pos, bool isHolding) {
	wxPoint hookPos = pos;
	if (!_sceneMousePositionHookName.empty() && !isHolding)
		hookPos = CallSceneMousePositionHook(pos);

	// The cursor goes to the raw, un-overridden pos, never hookPos - but not while the button is held.
	if (!isHolding)
		GetCursorControl()->SetCursorPosition(pos.x, pos.y);
	if (!GetCursorControl()->IsActive())
		return;

	if (!_dialog.IsEmpty()) {
		_dialog.HandleMouseMove(pos);
		return;
	}

	TVList previousHovered;
	previousHovered.copy(_hoveredInterfaceObjects);
	_hoveredInterfaceObjects.clear();
	_lastHookMousePos = hookPos;
	_lastMousePos = pos;

	TVisObjRef game = _visionaire->GetGame();

	// While something is dragged there is nothing under the cursor
	bool rebuild = !isHolding;
	if (rebuild && game.GetBool(kGameHideInterfaces))
		rebuild = false;
	else if (rebuild && game.GetBool(kGameAutoHideInterfacesInMenu))
		rebuild = !_ownedSceneControl.GetScene()->GetRef().GetBool(kSceneIsMenu);

	if (rebuild) {
		bool firstMatch = true;
		for (TGInterface *interface : _activeInterfaces) {
			if (!interface->IsInside(pos))
				continue;
			_hoveredInterfaceObjects.push_back(interface->GetRef());
			if (firstMatch) {
				_objectManager.MouseMove(interface->GetObject(pos));
				firstMatch = false;
			}
		}
	}

	if (_hoveredInterfaceObjects.empty() && !EngineUpdatePaused)
		_objectManager.MouseMove(_ownedSceneControl.GetScene()->GetObject(hookPos));

	// The objects that the mouse has left
	for (TVisionaireObject *object : previousHovered) {
		bool stillHovered = false;
		for (TVisionaireObject *current : _hoveredInterfaceObjects) {
			if (current == object) {
				stillHovered = true;
				break;
			}
		}
		if (!stillHovered)
			TGAction::AddRunningAction(TVisObjRef(object->GetLink(kInterfaceLeaveAction)));
	}
}

void TGameControl::HandleMouseUp(const wxPoint &pos, TMouseMessageEnum msg) {
	if (!GetCursorControl()->IsActive()) {
		if (isClick(msg))
			SkipCurrentText();
		return;
	}

	if (!_dialog.IsEmpty()) {
		if (isClick(msg))
			_dialog.HandleMouseClick();
		else if (msg == TMouseMessageEnum::kWheelUp || msg == TMouseMessageEnum::kWheelDown)
			_dialog.HandleMouseWheel(msg);
		return;
	}

	TVisObjRef game = _visionaire->GetGame();
	int stateFlag = game.GetInt(kGameDisableInteractionDuringAnim);
	int charFlag = _currentCharacter->GetRef().GetInt(kCharacterAnimState);
	if ((stateFlag == 2 && (charFlag == 4 || charFlag == 5)) || (stateFlag == 1 && charFlag == 4))
		return;

	// Each handled case optionally fires a game-data-linked action, then (except 12/13, which return
	// immediately) converts msg to a TMouseEventEnum for the object manager; `handled` feeds the click-position
	// bookkeeping further below.
	bool handled = false;
	switch (msg) {
	case TMouseMessageEnum::kLeftDoubleClick: {
		TVisObjRef link = game.GetLink(kGameLeftDblClickAction);
		if (!link.IsEmpty())
			TGAction::AddRunningAction(link);
		handled = true;
		break;
	}
	case TMouseMessageEnum::kLeftUp: {
		TVisObjRef link = game.GetLink(kGameLeftClickAction);
		if (!link.IsEmpty())
			TGAction::AddRunningAction(link);
		handled = true;
		break;
	}
	case TMouseMessageEnum::kLeftLongClick: {
		// (the objects do not hear of it: only the action of the game)
		TVisObjRef link = game.GetLink(kGameLeftHoldAction);
		if (!link.IsEmpty())
			TGAction::AddRunningAction(link);
		handled = game.GetInt(kGameLeftHoldBehaviour) == 1;
		break;
	}
	case TMouseMessageEnum::kRightUp: {
		if (GetCursorControl()->IsActiveMoveObject()) {
			_objectManager.RemoveItem(true);
		} else {
			TVisObjRef link = game.GetLink(kGameRightClickAction);
			if (!link.IsEmpty())
				TGAction::AddRunningAction(link);
		}
		_objectManager.HandleEvent(TGAction::ConvertToEvent(msg));
		handled = game.GetInt(kGameRightClickBehaviour) == 1;
		break;
	}
	case TMouseMessageEnum::kMiddleUp: {
		TVisObjRef link = game.GetLink(kGameMiddleClickAction);
		if (!link.IsEmpty())
			TGAction::AddRunningAction(link);
		_objectManager.HandleEvent(TGAction::ConvertToEvent(msg));
		handled = game.GetInt(kGameMiddleClickBehaviour) == 1;
		break;
	}
	case TMouseMessageEnum::kWheelUp:
	case TMouseMessageEnum::kWheelDown: {
		TVisObjRef link = game.GetLink(msg == TMouseMessageEnum::kWheelUp ? 0x2FF : 0x300);
		if (!link.IsEmpty())
			TGAction::AddRunningAction(link);
		_objectManager.HandleEvent(TGAction::ConvertToEvent(msg));
		return;
	}
	default:
		break;
	}

	wxPoint hookPos = pos;
	if (!_sceneMousePositionHookName.empty())
		hookPos = CallSceneMousePositionHook(pos);

	TGScene *scene = _ownedSceneControl.GetScene();
	if (scene->IsMenu())
		scene->SelectSavegame(hookPos);

	// While a matrix is set for the drawing (invMatrix1, 9 numbers), the position goes back through it, as the
	// row vector (x, y, 1), before it is used below.
	wxPoint clickPos = hookPos;

	if (hasInverseMatrix())
		clickPos = transformByInverseMatrix(hookPos);

	bool objEmpty = _objectManager.IsCurrentObjectEmpty();

	if (!_hoveredInterfaceObjects.empty()) {
		_objectManager.HandleEvent(TGAction::ConvertToEvent(msg));
		return;
	}

	// Only reached when the current object was already empty on entry, distinct from the identical-looking block
	// below it's paired with a different gate (paused/handled here, walkability below).
	if (objEmpty && !EngineUpdatePaused && handled) {
		if (_currentCharacter->GetRef().GetLink(kCharacterScene) == scene->GetRef()) {
			wxPoint relPos = scene->GetRelativePoint(clickPos);
			_currentCharacter->GetRef().SetValue(kCharacterDestination, relPos, TSendEventEnum::kSendEvent);
		}
	}

	// Reached whenever the hover set is empty, whether or not the block above ran.
	if (!_objectManager.IsCurrentObjectWalkable()) {
		_objectManager.HandleEvent(TGAction::ConvertToEvent(msg));
		return;
	}
	if (EngineUpdatePaused)
		return;
	if (_currentCharacter->GetRef().GetLink(kCharacterScene) == scene->GetRef()) {
		wxPoint relPos = scene->GetRelativePoint(clickPos);
		_currentCharacter->GetRef().SetValue(kCharacterDestination, relPos, TSendEventEnum::kSendEvent);
	}
}

void TGameControl::HandleMouseHolding(const wxPoint &/*pos*/) {
	if (!GetCursorControl()->IsActive())
		return;
	TVisObjRef game = _visionaire->GetGame();
	TVisObjRef link = game.GetLink(kGameLeftHoldingAction);
	if (!link.IsEmpty())
		TGAction::AddRunningAction(link);
}

void TGameControl::UpdateTexts() {
	// Every text that is active is recalculated (it goes on to its next part or ends); the text that is shown is
	// dropped once it has ended.
	for (TGText *text : _activeTexts) {
		if (text->GetTarget().GetBool(kTextActive))
			text->CalculateCurrentText();
	}

	if (_currentText != nullptr && _currentText->GetTarget().GetBool(kTextActive)) {
		_currentText->CalculateCurrentText();
		if (!_currentText->GetTarget().GetBool(kTextActive))
			ClearCurrentText();
	}
}

TSceneControl *TGameControl::GetSceneControl() {
	return &_ownedSceneControl;
}

TGScene *TGameControl::GetScene() {
	return _ownedSceneControl.GetScene();
}

TGCharacter *TGameControl::GetCurrentCharacter() {
	return _currentCharacter;
}

TGCharacter *TGameControl::GetCurrentCharacterPointer() const {
	return _currentCharacter;
}

// GetCharacter/GetCharacterPointer/GetCharacterPointerEx.
TGCharacter *TGameControl::GetCharacter(const TVisObjRef &character) {
	if (character.IsEmpty())
		return _currentCharacter;
	auto it = _charactersByHash.find(PackVisId(character.GetId()));
	return it != _charactersByHash.end() ? it->_value : _currentCharacter;
}

TGCharacter *TGameControl::GetCharacterPointer(const TVisObjRef &character) const {
	if (character.IsEmpty())
		return _currentCharacter;
	auto it = _charactersByHash.find(PackVisId(character.GetId()));
	return it != _charactersByHash.end() ? it->_value : _currentCharacter;
}

TGCharacter *TGameControl::GetCharacterPointerEx(const TVisObjRef &character) const {
	if (character.IsEmpty())
		return nullptr;
	auto it = _charactersByHash.find(PackVisId(character.GetId()));
	return it != _charactersByHash.end() ? it->_value : nullptr;
}

Std::vector<TGCharacter *> &TGameControl::GetAllCharacters() {
	return _characters;
}

TGInterface *TGameControl::GetInterface(const TVisObjRef &interfaceObj) const {
	for (TGInterface *interface : _activeInterfaces) {
		if (interface->GetRef() == interfaceObj)
			return interface;
	}
	return nullptr;
}

TManagedObject *TGameControl::GetObject(const TVisObjRef &object) const {
	// Scene lookup first; then, only when the id's 4th byte is zero, a character lookup; either way, falls back
	// to searching the active interfaces last.
	if (TManagedObject *obj = _ownedSceneControl.GetScene()->GetObject(object))
		return obj;

	if (object.GetId()[3] == 0) {
		if (TGCharacter *character = GetCharacterPointerEx(object))
			return character;
	}

	for (TGInterface *interface : _activeInterfaces) {
		if (TManagedObject *obj = interface->GetObject(object))
			return obj;
	}
	return nullptr;
}

TGObjectManager *TGameControl::GetObjectManager() {
	return &_objectManager;
}

void TGameControl::SkipCurrentText() {
	TVisObjRef game = _visionaire->GetGame();
	if (game.GetBool(kGameHideCursor)) {
		TVisObjRef allowOverride = _visionaire->GetGame();
		if (!allowOverride.GetBool(kGameAlwaysAllowSkipText))
			return;
	}

	if (_currentText == nullptr || !_currentText->GetTarget().GetBool(kTextActive))
		return;

	_currentText->SkipCurrentText();
	if (_currentText->GetTarget().GetBool(kTextActive))
		return;

	TVisObjRef game2 = _visionaire->GetGame();
	game2.ClearLink(kGameCurrentText, true);
	delete _currentText;
	_currentText = nullptr;
}

void TGameControl::UpdateCurrentObject() {
	// re-dispatches the last known mouse position through HandleMouseMove(pos, false) unless it's still at the
	// {-1,-1} "no position yet" sentinel.
	if (_lastMousePos.x != -1 || _lastMousePos.y != -1)
		HandleMouseMove(_lastMousePos, false);
}

// The Lua function registered for the hook "sceneMousePosition" ("SceneMousePositionHook") is given the position
// of the mouse and answers with the one the scene is to use.
wxPoint TGameControl::CallSceneMousePositionHook(const wxPoint &pos) {
	TArgument position;
	TArgument result;

	position.Set(pos);
	result.SetType(TArgType::kPoint);

	Std::vector<TArgument *> arguments = {&position};
	Std::vector<TArgument *> results = {&result};

	LuaDebugName("SceneMousePositionHook");

	if (LuaExecuteFunction(Common::String(wxString(_sceneMousePositionHookName).mb_str()), arguments, results))
		return result.GetPoint();

	return pos;
}

void TGameControl::RegisterHookFunctionSceneMousePosition(const wxString &name) {
	_sceneMousePositionHookName = name.ToU32String();
}

TConsole *TGameControl::GetConsole() {
	return &_console;
}

int TGameControl::ConvertControllerButtonToSymKey(SDL_ControllerButtonEvent button) {
	// Buttons 0-14 map to a custom keysym space starting at 1000001 (presumably reserved above the Unicode range
	// used for regular keyboard keys); anything else yields -1.
	if (button.button > 0x0E)
		return -1;
	return 1000001 + button.button;
}

wxString TGameControl::ConvertControllerAxisToUnicode(SDL_GameControllerAxis axis) {
	// A 6-case switch, each case assigning one literal wide string; default (and any axis outside the 6 known
	// ones) leaves it empty.
	switch (axis) {
	case SDL_CONTROLLER_AXIS_LEFTX:
		return wxString("LEFTX");
	case SDL_CONTROLLER_AXIS_LEFTY:
		return wxString("LEFTY");
	case SDL_CONTROLLER_AXIS_RIGHTX:
		return wxString("RIGHTX");
	case SDL_CONTROLLER_AXIS_RIGHTY:
		return wxString("RIGHTY");
	case SDL_CONTROLLER_AXIS_TRIGGERLEFT:
		return wxString("TRIGGERLEFT");
	case SDL_CONTROLLER_AXIS_TRIGGERRIGHT:
		return wxString("TRIGGERRIGHT");
	default:
		return wxString();
	}
}

void TGameControl::StartGameAction(TKeyboardMessageEnum msg, const wxString &/*name*/, int a,
                                   unsigned short /*b*/) {
	TVisObjRef game = _visionaire->GetGame();
	bool overrideBlock = game.GetBool(kGameExecuteActionsDuringDialog);

	for (const SGameAction &action : _gameActions) {
		if (action.a != a || action.msg != static_cast<int>(msg))
			continue;

		if (action.flag) {
			TGAction::AddRunningAction(action.target);
		} else if (_dialog.IsEmpty() || overrideBlock) {
			bool textBlocking = _currentText != nullptr && _currentText->GetTarget().GetBool(kTextActive);
			if (!textBlocking)
				TGAction::AddRunningAction(action.target);
		}
		return;
	}
}

void TGameControl::UpdateAspectRatio() {
	// Picks width/height from either renderSize (if g_unlockAspect) or the game data's aspect point, stores
	// them, then reconfigures the inherited TPaintControl surface.
	TVisObjRef game = _visionaire->GetGame();
	const wxPoint *aspectPoint = game.GetPoint(kGameWindowResolution);
	if (g_unlockAspect) {
		_windowWidth = renderSize.width;
		_windowHeight = renderSize.height;
	} else {
		_windowWidth = aspectPoint->x;
		_windowHeight = aspectPoint->y;
	}
	InitControl(_windowWidth, _windowHeight);
}

void TGameControl::InitAfterLoadingScreen() {
	// The current scene is shown, which runs its actions of the beginning
	if (_soundManager != nullptr)
		_soundManager->CleanUp();

	TGScene *scene = _ownedSceneControl.GetScene();
	if (scene->GetRef().IsEmpty())
		return;

	TVisObjRef sceneRef = scene->GetRef();
	_ownedSceneControl.ShowScene(sceneRef, false, false);
}

void TGameControl::SaveEventHandlers() {
	// Two further single-value categories (animation/text started/stopped) are stored on TGAnimation/ TGText
	// themselves, not in any TGameControl container.
	wxString result = "mainLoop:";
	for (size_t i = 0; i < _engineEventHandlerNamesMainLoop.size(); i++) {
		if (i != 0)
			result += ",";
		result += wxString(_engineEventHandlerNamesMainLoop[i]);
	}

	result += ";mouseEvent:";
	for (size_t i = 0; i < _mouseEventHandlers.size(); i++) {
		if (i != 0)
			result += ",";
		const TMouseEventHandler &handler = _mouseEventHandlers[i];
		result += handler.name;
		for (unsigned int filterVal : handler.mouseButtonFilter) {
			result += "|";
			result += CONVTOSTR(static_cast<int>(filterVal));
		}
	}

	result += ";keyEvent:";
	for (size_t i = 0; i < _keyboardEventHandlers.size(); i++) {
		if (i != 0)
			result += ",";
		result += _keyboardEventHandlers[i].name;
	}

	result += ";engineEvent:";
	for (size_t i = 0; i < _engineEventHandlerNames.size(); i++) {
		if (i != 0)
			result += ",";
		wxString converted;
		toUTF(&converted, _engineEventHandlerNames[i].c_str());
		result += converted;
	}

	result += ";animationStarted:";
	result += TGAnimation::GetEventHandlerAnimStarted();
	result += ";animationStopped:";
	result += TGAnimation::GetEventHandlerAnimStopped();
	result += ";textStarted:";
	result += TGText::GetEventHandlerTextStarted();
	result += ";textStopped:";
	result += TGText::GetEventHandlerTextStopped();

	TVisObjRef game = _visionaire->GetGame();
	game.SetValue(kGameRegisteredEventHandlers, result, TSendEventEnum::kNoEvent);
}

void TGameControl::ExecuteStartingAction() {
	TVisObjRef game = _visionaire->GetGame();
	TVisObjRef link = game.GetLink(kGameStartAction);
	if (!link.IsEmpty()) {
		TGAction::AddRunningAction(link);
		TGAction::ContinueRunningActions(false);
	}
}

void TGameControl::InitInterfaces() {
	TVisObjRef game = _visionaire->GetGame();
	TVList links;
	game.GetLinks(kGameInterfaces, TypeOrder::kValue1, links);

	for (TVisionaireObject *object : links)
		_allInterfaces.push_back(new THInterface(TVisObjRef(*object)));
}

void TGameControl::SetCharacterInterfaces() {
	for (TGCharacter *character : _characters)
		character->SetInterfaces();
}

void TGameControl::InitFonts() {
	TVList fonts;
	_visionaire->GetList(3, fonts, true);
	GetFontManager()->Initialize(fonts);
}

// The names of the action parts of the plugin that is being loaded, with the numbers of their commands (the original keeps them in a global of
// this name): the Lua file of the plugin registers a function for each by name.
static Std::map<Common::String, int> *fieldsForCurrentPlugin = nullptr;

static int registeractionpart(lua_State *state) {
	const char *name = luaL_checklstring(state, 1, nullptr);
	auto known = fieldsForCurrentPlugin->find(Common::String(name));

	if (known != fieldsForCurrentPlugin->end() && lua_type(state, 2) == LUA_TFUNCTION) {
		int reference = luaL_ref(state, LUA_REGISTRYINDEX);

		(*TGAction::ActionPartToLuaRef)[known->_value] = reference;
		return 0;
	}

	if (wxLog::loglevel >= 0) {
		wxString text;

		toUTF(&text, name);
		wxLog::logexpanded("%s id not found or wrong arg type", text.mb_str().c_str());
	}
	return 0;
}

// The plugins of the game (Night of the Rabbit, read in TGameControl::InitScripts: the records of the game's
// `GamePlugins` that are active).
static void loadPlugins(TVisionaireGame &visionaire) {
	TVisObjRef game = visionaire.GetGame();
	TVList plugins;
	Std::vector<TCharHolder> customParts;

	game.GetList(kGamePlugins, plugins);
	game.GetStrings(kGameCustomActionParts, customParts);

	wxString root = wxFileName::GetCwd();

	root += wxString("/plugins");

	for (TVisionaireObject *plugin : plugins) {
		wxString directory = plugin->GetStr(kPluginDirectory);
		const Common::U32String directoryText(directory.wc_str());
		const bool embedded = !directoryText.empty() && directoryText[directoryText.size() - 1] == '#';
		wxFileConfig config;

		if (!plugin->GetBool(kPluginActive))
			continue;

		if (embedded) {
			TMemoryFile file;

			TComposedFileManager::GetMemoryFile(file, wxFileName(directoryText));
			config = wxFileConfig(reinterpret_cast<const char *>(file.GetBuffer()), file.GetSize(), true);
		} else {
			wxString folder = root + wxString("/") + directory;

			if (!wxDir::Exists(folder) || !wxFile::Exists(folder + wxString("/config.ini"))) {
				if (wxLog::loglevel >= 0)
					wxLog::logexpanded("plugin directory '%s' or files missing", directory.mb_str().c_str());
				continue;
			}
			config = wxFileConfig(wxFileName(Common::U32String((folder + wxString("/config.ini")).wc_str())), true);
		}

		wxString name;
		wxString author;
		wxString date;
		wxString version;
		wxString description;
		wxString actionParts;

		if (!config.Read(wxString("Name"), &name)) {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("plugin info '%s' missing", directory.mb_str().c_str());
			continue;
		}

		config.Read(wxString("Author"), &author);
		config.Read(wxString("Date"), &date);
		config.Read(wxString("Version"), &version);
		config.Read(wxString("Description"), &description);
		config.Read(wxString("ActionParts"), &actionParts);

		// the names of the plugin's action parts, each of them one of the game's custom ones and none twice
		fieldsForCurrentPlugin->clear();

		Common::U32String list(actionParts.wc_str());
		size_t start = 0;

		while (start <= list.size() && !list.empty()) {
			size_t end = list.find(',', start);

			if (end == Common::U32String::npos)
				end = list.size();

			wxString part(list.substr(start, end - start).c_str());
			start = end + 1;

			for (size_t i = 0; i < customParts.size(); i++) {
				if (!(customParts[i] == part))
					continue;

				Common::String narrow(static_cast<const char *>(part.mb_str()));

				if (fieldsForCurrentPlugin->count(narrow)) {
					if (wxLog::loglevel >= 0)
						wxLog::logexpanded("tried to register a claimed action part");
				} else {
					(*fieldsForCurrentPlugin)[narrow] = 10000 + static_cast<int>(i);
				}
				break;
			}
		}

		if (embedded) {
			wxString code = plugin->GetStr(kPluginData);
			Common::String narrowCode(static_cast<const char *>(code.mb_str()));

			LuaDoString(narrowCode, IdStrStd(plugin->GetId()));
		} else {
			LuaDoFile(wxFileName(Common::U32String((root + wxString("/") + directory + wxString("/player.lua")).wc_str())));
		}
	}

	fieldsForCurrentPlugin->clear();
}

void TGameControl::InitScripts() {
	wxString luaPath;
	toUTF(&luaPath, "controller.lua");
	if (wxFile::Exists(luaPath)) {
		wxFile file(luaPath);
		long len = file.Length();
		Common::Array<char> buf(static_cast<uint>(len));
		file.Read(buf.data(), static_cast<unsigned long>(len));
		file.Close();
		LuaDoString(Common::String(buf.data(), buf.size()), "controller");
	}

	// (Night of the Rabbit) the function that the scripts of the plugins register their action parts with, and the plugins
	if (g_engineVersion >= EngineVersion::k503) {
		lua_pushcclosure(L, registeractionpart, 0);
		lua_setglobal(L, "registerActionPart");
		loadPlugins(*_visionaireGame);
	}

	TVList scriptLinks;
	_visionaire->GetGame().GetLinks(kGameScriptLinks, TypeOrder::kValue1, scriptLinks);
	for (TVisionaireObject *object : scriptLinks) {
		if (object->GetInt(kScriptType) != 1)
			continue;

		wxString sha1Str;
		toUTF(&sha1Str, "sha1");
		wxString nameStr(object->GetName().c_str());
		if (nameStr.Contains(sha1Str))
			continue;

		wxString script = object->GetStr(kScriptScript);
		script.Replace(wxString("<br/>"), wxString("\n"), true);

		Common::String scriptNarrow(static_cast<const char *>(script.mb_str()));
		Common::String chunkName = IdStrStd(object->GetId());
		LuaDoString(scriptNarrow, chunkName);
	}
}

TVisionaireGame *TGameControl::GetGameSystem() {
	return _visionaireGame;
}

TVisionaireGame *TGameControl::GetVisionaire() {
	return _visionaireGame;
}

void TGameControl::ScrollToCharacterIfNeeded(const TVisObjRef &character) {
	TVisObjRef game = _visionaire->GetGame();
	TGScene *scene = _ownedSceneControl.GetScene();
	if (scene->IsMenu() || _previousCharacter == nullptr)
		return;

	bool shouldScroll = false;
	if (game.GetLink(kGameScrollCharacter) == character && game.GetBool(kGameScrollCenterCharacter)) {
		TVisObjRef charSceneLink = _previousCharacter->GetRef().GetLink(kCharacterScene);
		shouldScroll = (charSceneLink == scene->GetRef());
	}
	if (!shouldScroll)
		return;

	const FloatPoint &scrollPos = scene->GetFloatScrollPos();
	int worktopWidth = scene->GetWorktopWidth();
	int worktopHeight = scene->GetWorktopHeight();
	const wxSize &visibleSize = scene->GetVisibleSize();

	wxPoint charPos = _previousCharacter->GetPosition();
	wxRect charRect = _previousCharacter->GetCurrentSpriteRect();
	if (charRect.IsEmpty()) {
		charRect.SetLeft(charPos.x);
		charRect.SetWidth(0);
		charRect.SetTop(charPos.y);
		charRect.SetHeight(0);
	}

	int offsetX = game.GetInt(kGameHorizontalScrollDistance);
	int offsetY = game.GetInt(kGameVerticalScrollDistance);

	// Horizontal: the left-scroll is only looked at when the right-scroll did not start.
	bool scrollRight = false;

	if (static_cast<float>(worktopWidth) > visibleSize.width + scrollPos.x) {
		if (static_cast<float>(charRect.GetRight() + offsetX) - scrollPos.x > visibleSize.width) {
			game.SetValue(kGameScrollDirectionHorizontal, 2, TSendEventEnum::kNoEvent);
			scrollRight = true;
		}
	}
	if (!scrollRight && scrollPos.x > 0.0f) {
		if (static_cast<float>(charRect.GetLeft() - offsetX) - scrollPos.x < 0.0f)
			game.SetValue(kGameScrollDirectionHorizontal, 1, TSendEventEnum::kNoEvent);
	}

	// Vertical: scroll-up returns immediately on a match, so scroll-down is
	// only ever checked when scroll-up didn't fire.
	if (scrollPos.y > 0.0f) {
		if (static_cast<float>(charRect.GetTop() - offsetY) - scrollPos.y < 0.0f) {
			game.SetValue(kGameScrollDirectionVertical, 3, TSendEventEnum::kNoEvent);
			return;
		}
	}
	if (static_cast<float>(worktopHeight) > visibleSize.height + scrollPos.y) {
		if (static_cast<float>(charRect.GetBottom() + offsetY) - scrollPos.y > visibleSize.height)
			game.SetValue(kGameScrollDirectionVertical, 4, TSendEventEnum::kNoEvent);
	}
}

// The scroll of the scene after the character, or - when the game has a point to scroll to (kGameScrollTo) - to
// that point.
bool TGameControl::MoveScene() {
	static TTimer scrollTimer;

	TVisObjRef game = _visionaire->GetGame();
	TGScene *scene = _ownedSceneControl.GetScene();

	if (!game.GetBool(kGameScrollTo)) {
		if (IsScrolling() || _currentCharacter == nullptr ||
		    !(_currentCharacter->GetRef().GetLink(kCharacterScene) == scene->GetRef())) {
			scrollTimer.SetTime();
			return false;
		}
	}

	if (scene->IsMenu() || _previousCharacter == nullptr || _ownedSceneControl.FadingToNewScene()) {
		scrollTimer.SetTime();
		return false;
	}

	const FloatPoint scroll = scene->GetFloatScrollPos();
	const int worktopWidth = scene->GetWorktopWidth();
	const int worktopHeight = scene->GetWorktopHeight();
	const wxSize visible = scene->GetVisibleSize();
	const wxPoint target = *game.GetPoint(kGameScrollToPoint);
	const wxPoint position = _previousCharacter->GetPosition();
	wxRect rect = _previousCharacter->GetCurrentSpriteRect();

	if (rect.IsEmpty()) {
		rect.SetLeft(position.x);
		rect.SetWidth(0);
		rect.SetTop(position.y);
		rect.SetHeight(0);
	}

	// the time since the last time, in the units of the scroll speed of the game
	float step = 1.0f;

	if (scrollTimer.GetTime() <= 500)
		step = (float)scrollTimer.GetTime() * _timingValueSeconds;

	const int horizontalDistance = game.GetInt(kGameHorizontalScrollDistance);
	const int verticalDistance = game.GetInt(kGameVerticalScrollDistance);
	const bool smooth = _smoothScrolling;
	const double start = startspeed;
	const double rest = 1.0 - start;
	const float visibleWidth = (float)visible.width;
	const float visibleHeight = (float)visible.height;
	bool moved = false;

	if (game.GetBool(kGameScrollTo)) {
		// to the point
		const float targetX = (float)target.x;

		if ((float)worktopWidth > visibleWidth + scroll.x && targetX > scroll.x) {
			if (target.x < (int)(step + scroll.x)) {
				xspeed = 0.0f;
				scene->AdjustWindowHorizontal(targetX);
			} else {
				float room = ((float)worktopWidth - (visibleWidth + scroll.x)) / step;
				float distance = fabs(targetX - scroll.x) / step;

				room = (float)((double)room * 0.025);
				distance = (float)((double)distance * 0.025);

				const float limit = (room < 1.0f) ? room : 1.0f;

				speedDownX = (distance < limit) ? distance : limit;
				xspeed = (float)((double)speedDownX * start + rest * (double)xspeed);

				if (!smooth)
					xspeed = 1.0f;

				scene->AdjustWindowHorizontal(xspeed * step + scroll.x);
				moved = true;
			}
		} else if (scroll.x > 0.0f && scroll.x > targetX) {
			if (target.x > (int)(scroll.x - step)) {
				xspeed = 0.0f;
				scene->AdjustWindowHorizontal(targetX);
			} else {
				float room = scroll.x / step;
				float distance = fabs(targetX - scroll.x) / step;

				room = (float)((double)room * 0.025);
				distance = (float)((double)distance * 0.025);

				const float limit = (room < 1.0f) ? room : 1.0f;

				speedDownX = (distance < limit) ? distance : limit;
				xspeed = (float)(rest * (double)xspeed - (double)speedDownX * start);

				if (!smooth)
					xspeed = -1.0f;

				scene->AdjustWindowHorizontal(xspeed * step + scroll.x);
				moved = true;
			}
		}

		const float targetY = (float)target.y;

		if ((float)worktopHeight > visibleHeight + scroll.y && targetY > scroll.y) {
			const float next = step + scroll.y;

			if (target.y < (int)next) {
				scene->AdjustWindowVertical(targetY);
			} else {
				scene->AdjustWindowVertical(next);
				moved = true;
			}
		} else if (scroll.y > 0.0f && scroll.y > targetY) {
			const float next = scroll.y - step;

			if (target.y > (int)next) {
				scene->AdjustWindowVertical(targetY);
			} else {
				scene->AdjustWindowVertical(next);
				moved = true;
			}
		}

		if (!moved) {
			// it is there
			game.SetValue(kGameScrollTo, false, TSendEventEnum::kNoEvent);
			scene->SetIsScrollable(scene->GetRef().GetBool(kSceneScrollOnEdges));
		}
	} else if (!game.GetBool(kGameScrollCenterCharacter)) {
		// (the scene stays where it is)
	} else {
		// after the character
		const unsigned int angle = (unsigned int)_previousCharacter->GetRef().GetInt(kCharacterDirection);
		const int angleNumber = (int)angle;

		if (game.GetInt(kGameScrollDirectionHorizontal) == 0) {
			bool started = false;

			if ((float)worktopWidth > visibleWidth + scroll.x &&
			    (float)(rect.GetRight() + horizontalDistance) - scroll.x > visibleWidth &&
			    (!(angle - 0x5B <= 0xB2) || !_previousCharacter->IsWalking())) {
				game.SetValue(kGameScrollDirectionHorizontal, 2, TSendEventEnum::kNoEvent);
				started = true;
			}

			if (!started && scroll.x > 0.0f && 0.0f > (float)(rect.GetLeft() - horizontalDistance) - scroll.x &&
			    (angle - 0x5A <= 0xB4 || !_previousCharacter->IsWalking()))
				game.SetValue(kGameScrollDirectionHorizontal, 1, TSendEventEnum::kNoEvent);
		} else {
			const bool away = (game.GetInt(kGameScrollDirectionHorizontal) == 2) ? (angle - 0x5B <= 0xB2) : !(angle - 0x5A <= 0xB4);

			if (away && _previousCharacter->IsWalking())
				game.SetValue(kGameScrollDirectionHorizontal, 0, TSendEventEnum::kNoEvent);
		}

		if (game.GetInt(kGameScrollDirectionVertical) == 0) {
			bool started = false;

			if (scroll.y > 0.0f && 0.0f > (float)(rect.GetTop() - verticalDistance) - scroll.y &&
			    (!(angleNumber > 0xB4) || !_previousCharacter->IsWalking())) {
				game.SetValue(kGameScrollDirectionVertical, 3, TSendEventEnum::kNoEvent);
				started = true;
			}

			if (!started && (float)worktopHeight > visibleHeight + scroll.y &&
			    (float)(rect.GetBottom() + verticalDistance) - scroll.y > visibleHeight &&
			    (!(angleNumber <= 0xB3) || !_previousCharacter->IsWalking()))
				game.SetValue(kGameScrollDirectionVertical, 4, TSendEventEnum::kNoEvent);
		} else {
			const bool away = (game.GetInt(kGameScrollDirectionVertical) == 3) ? (angle - 0xB5 <= 0xB2) : (angle - 1 <= 0xB2);

			if (away && _previousCharacter->IsWalking())
				game.SetValue(kGameScrollDirectionVertical, 0, TSendEventEnum::kNoEvent);
		}

		// then the scene moves as the states say
		const int horizontal = game.GetInt(kGameScrollDirectionHorizontal);

		if (horizontal == 0) {
			xspeed = (float)(0.0 * start + rest * (double)xspeed);

			if (!smooth)
				xspeed = 0.0f;
			else if (xspeed != 0.0f)
				scene->AdjustWindowHorizontal(xspeed * step + scroll.x);
		} else if (horizontal == 1) {
			if (scroll.x > 0.0f && 0.0f > (float)(position.x - (visible.width >> 1)) - scroll.x) {
				float room = scroll.x / step;

				room = (float)((double)room * 0.025);
				speedDownX = (room < 1.0f) ? room : 1.0f;
				xspeed = (float)(rest * (double)xspeed - (double)speedDownX * start);

				if (!smooth)
					xspeed = -1.0f;

				scene->AdjustWindowHorizontal(step * xspeed + scroll.x);
				moved = true;
			} else {
				game.SetValue(kGameScrollDirectionHorizontal, 0, TSendEventEnum::kNoEvent);
			}
		} else if (horizontal == 2) {
			if ((float)worktopWidth > scroll.x + visibleWidth &&
			    (float)((visible.width >> 1) + position.x) - scroll.x > visibleWidth) {
				float room = ((float)worktopWidth - (scroll.x + visibleWidth)) / step;

				room = (float)((double)room * 0.025);
				speedDownX = (1.0f > room) ? room : 1.0f;
				xspeed = (float)((double)speedDownX * start + rest * (double)xspeed);

				if (!smooth)
					xspeed = 1.0f;

				scene->AdjustWindowHorizontal(step * xspeed + scroll.x);
				moved = true;
			} else {
				game.SetValue(kGameScrollDirectionHorizontal, 0, TSendEventEnum::kNoEvent);
			}
		}

		const int vertical = game.GetInt(kGameScrollDirectionVertical);

		if (vertical == 0) {
			yspeed = (float)(0.0 * start + rest * (double)yspeed);

			if (!smooth)
				yspeed = 0.0f;
			else if (yspeed != 0.0f)
				scene->AdjustWindowVertical(scroll.y + yspeed * step);
		} else if (vertical == 3) {
			if (scroll.y > 0.0f && 0.0f > (float)(((rect.GetBottom() + rect.GetTop()) >> 1) - (visible.height >> 1)) - scroll.y) {
				float room = scroll.y / step;

				room = (float)((double)room * 0.025);
				speedDownY = (1.0f > room) ? room : 1.0f;
				yspeed = (float)(rest * (double)yspeed - (double)speedDownY * start);

				if (!smooth)
					yspeed = -1.0f;

				scene->AdjustWindowVertical(yspeed * step + scroll.y);
				moved = true;
			} else {
				game.SetValue(kGameScrollDirectionVertical, 0, TSendEventEnum::kNoEvent);
			}
		} else if (vertical == 4) {
			if ((float)worktopHeight > visibleHeight + scroll.y &&
			    (float)(((rect.GetBottom() + rect.GetTop()) >> 1) + (visible.height >> 1)) - scroll.y > visibleHeight) {
				float room = ((float)worktopHeight - (visibleHeight + scroll.y)) / step;

				room = (float)((double)room * 0.025);
				speedDownY = (1.0f > room) ? room : 1.0f;
				yspeed = (float)((double)speedDownY * start + rest * (double)yspeed);

				if (!smooth)
					yspeed = 1.0f;

				scene->AdjustWindowVertical(scroll.y + yspeed * step);
				moved = true;
			} else {
				game.SetValue(kGameScrollDirectionVertical, 0, TSendEventEnum::kNoEvent);
			}
		}
	}

	game.SetValue(kGameScrollPosition, scene->GetScrollPos(), TSendEventEnum::kNoEvent);
	scrollTimer.SetTime();
	return moved;
}

void TGameControl::CenterScene() {
	TVisObjRef game = _visionaire->GetGame();
	TGScene *scene = _ownedSceneControl.GetScene();

	TVisObjRef link = _currentCharacter->GetRef().GetLink(kCharacterScene);
	if (!(link == scene->GetRef()))
		return;

	const wxSize &visibleSize = scene->GetVisibleSize();
	wxPoint charPos = _currentCharacter->GetPosition();
	wxRect charRect = _currentCharacter->GetCurrentSpriteRect();

	if (!(charPos == wxPoint{-1, -1})) {
		scene->AdjustWindowHorizontal(static_cast<float>(charPos.x - visibleSize.width / 2));

		int verticalAdjust;
		if (!charRect.IsEmpty() && charRect.GetHeight() > 0)
			verticalAdjust = charRect.GetTop() + charRect.GetHeight() / 2 - visibleSize.height / 2;
		else
			verticalAdjust = charPos.y - visibleSize.height / 2;
		scene->AdjustWindowVertical(static_cast<float>(verticalAdjust));
	}

	game.SetValue(kGameScrollDirectionHorizontal, 0, TSendEventEnum::kNoEvent);
	game.SetValue(kGameScrollDirectionVertical, 0, TSendEventEnum::kNoEvent);
	game.SetValue(kGameScrollPosition, scene->GetScrollPos(), TSendEventEnum::kNoEvent);
}

void TGameControl::SetOnScrollDestination() {
	TVisObjRef game = _visionaire->GetGame();
	TGScene *scene = _ownedSceneControl.GetScene();

	scene->AdjustWindowHorizontal(static_cast<float>(game.GetPoint(kGameScrollToPoint)->x));
	scene->AdjustWindowVertical(static_cast<float>(game.GetPoint(kGameScrollToPoint)->y));

	game.SetValue(kGameScrollPosition, scene->GetScrollPos(), TSendEventEnum::kNoEvent);
	if (game.GetBool(kGameScrollCenterCharacter))
		CenterScene();

	TVisObjRef game2 = _visionaire->GetGame();
	game2.SetValue(kGameScrollTo, false, TSendEventEnum::kNoEvent);
}

void TGameControl::HandleCharacters() {
	// Skipped entirely while the scene is a menu.
	if (GetScene()->IsMenu())
		return;
	for (TGCharacter *character : _characters) {
		character->WalkWay();
		character->UpdateCharacter();
	}
}

void TGameControl::SetAllCharactersOnDestination() {
	for (TGCharacter *character : _characters)
		character->SetOnDestination();
}

void TGameControl::ResetState() {
	_objectManager.ResetCurrentObject();
	_objectManager.ResetEventInfo();
	TVisObjRef game = _visionaire->GetGame();
	game.ClearLink(kGameSavedObject, false);
	_objectManager.RemoveItem(true);
	_pendingItems.clear();
}

const TGDialog *TGameControl::GetDialog() const {
	return &_dialog;
}

void TGameControl::StartDialog(const TVisObjRef &dialog) {
	// Only a game without a dialog starts one
	if (!_dialog.IsEmpty())
		return;

	TVisObjRef cursorLink = _currentCharacter->GetRef().GetLink(kCharacterDialogCursor);
	GetCursorControl()->SetCursor(PackVisId(cursorLink.GetId()), true);

	TVisObjRef game = _visionaire->GetGame();
	game.SetLink(kGameDialog, dialog, true);

	_dialog.SetDialog(dialog);
}

void TGameControl::EndDialog() {
	if (_dialog.IsEmpty())
		return;

	_dialog.Clear();

	TVisObjRef game = _visionaire->GetGame();
	game.ClearLink(kGameDialog, true);

	TVisObjRef link = _visionaire->GetGame().GetLink(kGameActiveCommand);
	if (!link.IsEmpty())
		GetCursorControl()->SetCursor(false, PackVisId(link.GetId()), false);
}

void TGameControl::StartText(const TVisObjRef &text, TGCharacter *character, TextAlignmentEnum alignment,
                             const TVisObjRef &target, const wxPoint &pos) {
	// A speaker has one text at a time, and there is one current text
	if (character != nullptr) {
		for (auto it = _activeTexts.begin(); it != _activeTexts.end(); ++it) {
			if ((*it)->GetSpeaker() == character) {
				(*it)->ClearText();
				delete *it;
				_activeTexts.erase(it);
				break;
			}
		}
	}

	if (_currentText != nullptr) {
		delete _currentText;
		TVisObjRef game = _visionaire->GetGame();
		game.ClearLink(kGameCurrentText, true);
		_currentText = nullptr;
	}

	TVisObjRef activeObject = _visionaire->CreateActiveObject(0x18, text);
	TVisObjRef emptyObject = _visionaire->GetEmptyObject();
	_currentText = new THText(activeObject, text, character, emptyObject, alignment, target, pos, false, true);

	if (_currentText->GetTarget().GetBool(kTextActive)) {
		TVisObjRef game = _visionaire->GetGame();
		game.SetLink(kGameCurrentText, _currentText->GetTarget(), true);
	} else {
		delete _currentText;
		_currentText = nullptr;
	}
}

void TGameControl::StartBackgroundText(const TVisObjRef &text, TGCharacter *character, TextAlignmentEnum alignment,
                                       const TVisObjRef &target, const wxPoint &pos) {
	// Skips creating a duplicate when `character` is already speaking - either as _currentText, or as one of the
	// active texts - matched by TGText::GetSpeaker() pointer equality.
	if (character != nullptr) {
		if (_currentText != nullptr && _currentText->GetTarget().GetBool(kTextActive) &&
		        _currentText->GetSpeaker() == character)
			return;

		for (TGText *activeText : _activeTexts) {
			if (activeText->GetSpeaker() == character)
				return;
		}
	}

	TVisObjRef activeObject = _visionaire->CreateActiveObject(0x18, text);
	TVisObjRef emptyObject = _visionaire->GetEmptyObject();
	THText *newText = new THText(activeObject, text, character, emptyObject, alignment, target, pos, true, true);
	_activeTexts.push_back(newText);
}

void TGameControl::ReattachSceneObjectTexts() {
	// The texts of the scene whose owner is an object (table 6) are given to the object again.
	for (TGText *text : _sceneTexts) {
		TVisObjRef linked = text->GetTarget().GetLink(kTextOwner);
		if (linked.GetId()[3] != 6)
			continue;
		if (TManagedObject *object = _ownedSceneControl.GetScene()->GetObject(linked))
			object->SetText(text);
	}
}

bool TGameControl::IsTextActive(const TVisObjRef &text) const {
	if (_currentText == nullptr)
		return false;
	if (!(_currentText->GetDataObject() == text))
		return false;
	return _currentText->GetTarget().GetBool(kTextActive);
}

bool TGameControl::IsNoTextDisplayed() const {
	// A text counts as "displayed" when its target's GetBool(kTextActive) is set; otherwise fall back to whether
	// a dialog is active.
	if (_currentText != nullptr && _currentText->GetTarget().GetBool(kTextActive))
		return false;
	return _dialog.IsEmpty();
}

bool TGameControl::IsTalking(const TVisObjRef &character) const {
	// A text with no speaker (GetSpeaker() == nullptr) never counts as this character talking, regardless of its
	// target.
	for (TGText *text : _activeTexts) {
		TGCharacter *speaker = text->GetSpeaker();
		if (speaker != nullptr && speaker->GetRef() == character)
			return true;
	}
	return false;
}

void TGameControl::ClearTexts() {
	for (TGText *text : _activeTexts) {
		text->ClearText();
		delete text;
	}
	_activeTexts.clear();

	for (TGText *text : _sceneTexts) {
		text->ClearText();
		delete text;
	}
	_sceneTexts.clear();

	if (_currentText != nullptr) {
		delete _currentText;
		_currentText = nullptr;
		TVisObjRef game = _visionaire->GetGame();
		game.ClearLink(kGameCurrentText, true);
	}
}

void TGameControl::ClearCurrentText() {
	if (_currentText != nullptr) {
		delete _currentText;
		_currentText = nullptr;
		TVisObjRef game = _visionaire->GetGame();
		game.ClearLink(kGameCurrentText, true);
	}
}

void TGameControl::ClearText(const TVisObjRef &text) {
	// Removes at most one matching entry from _activeTexts (by GetDataObject() equality), then separately clears
	// _currentText too if it also matches.
	for (auto it = _activeTexts.begin(); it != _activeTexts.end(); ++it) {
		TGText *activeText = *it;
		if (activeText->GetDataObject() == text) {
			activeText->ClearText();
			delete activeText;
			_activeTexts.erase(it);
			break;
		}
	}

	if (_currentText != nullptr && _currentText->GetDataObject() == text)
		ClearCurrentText();
}

void TGameControl::ClearObjectText(const TVisObjRef &object) {
	// Find the one scene text whose target's GetLink(kTextOwner) matches `object`, discard and remove it, then
	// stop (only ever removes at most one entry).
	for (auto it = _sceneTexts.begin(); it != _sceneTexts.end(); ++it) {
		TGText *text = *it;
		if (text->GetTarget().GetLink(kTextOwner) == object) {
			delete text;
			_sceneTexts.erase(it);
			return;
		}
	}
}

void TGameControl::StartObjectText(const TVisObjRef &text, const TVisObjRef &object, TextAlignmentEnum alignment,
                                   const TVisObjRef &target, const wxPoint &pos) {
	// Clears any existing scene text of the object, creates a new THText and adds it to _sceneTexts, then
	// attaches it to whichever managed object claims `text` - the scene itself, the current character, or
	// failing that, whichever active interface recognizes it.
	ClearObjectText(object);

	TVisObjRef activeObject = _visionaire->CreateActiveObject(0x18, text);
	THText *newText = new THText(activeObject, text, nullptr, object, alignment, target, pos, true, false);
	_sceneTexts.push_back(newText);

	TManagedObject *managed = _ownedSceneControl.GetScene()->GetObject(object);
	if (managed == nullptr && object.GetId()[3] == 0)
		managed = GetCharacterPointerEx(object);
	if (managed == nullptr) {
		for (TGInterface *interface : _activeInterfaces) {
			managed = interface->GetObject(object);
			if (managed != nullptr)
				break;
		}
	}
	if (managed != nullptr)
		managed->SetText(newText);
}

const wxFileName &TGameControl::GetGamePath() const {
	return _gamePath;
}

bool TGameControl::IsClearingAnimations() const {
	return _isClearingAnimations;
}

bool TGameControl::SavegameExists(int slot) {
	// Slot has 3 special negative values in addition to real (>=0) slot numbers - -1 asks the current scene
	// which savegame is selected, -2 asks which one is at _savegameClickPos, -3 asks whether any savegame exists
	// at all (a static query, no specific slot).
	if (slot == -1) {
		TMSavegame *selected = _ownedSceneControl.GetScene()->GetSelectedSavegame(false);
		return selected != nullptr && selected->Exists();
	}
	if (slot == -2) {
		TMSavegame *found = _ownedSceneControl.GetScene()->GetSavegameAt(_savegameClickPos);
		return found != nullptr && found->Exists();
	}
	if (slot == -3)
		return TMSavegame::SavegameExists();

	TMSavegame save(true, slot, 0, 0, _visionaireGame);
	return save.Exists();
}

bool TGameControl::DeleteSavegame(int slot) {
	// slot==-1 deletes the scene's currently-selected savegame; any other slot deletes that numbered save
	// directly.
	if (slot == -1) {
		TGScene *scene = _ownedSceneControl.GetScene();
		TMSavegame *selected = scene->GetSelectedSavegame(false);
		if (selected == nullptr || !selected->Delete())
			return false;
		scene->DeleteSelectedSavegame();
		return true;
	}

	TMSavegame save(true, slot, 0, 0, _visionaireGame);
	return save.Delete();
}

void TGameControl::Save() {
	TVisObjRef game = _visionaire->GetGame();

	TVisObjRef sceneLink = _currentCharacter->GetRef().GetLink(kCharacterScene);
	wxString saveName = TMSavegame::MakeSaveGameName(sceneLink);
	game.SetValue(kGameSaveGameName, saveName, TSendEventEnum::kSendEvent);

	TVisObjRef lastScene;
	wxPoint lastPos{};
	_ownedSceneControl.GetLastPlayableSceneParams(lastScene, lastPos);
	game.SetLink(kGameCurrentScene, lastScene, false);
	game.SetValue(kGameScrollPosition, lastPos, TSendEventEnum::kNoEvent);
	game.SetLink(kGameDialog, _dialog.GetTarget(), false);

	if (_currentText != nullptr)
		_currentText->Save();
	for (TGText *text : _activeTexts)
		text->Save();
	for (TGText *text : _sceneTexts)
		text->Save();

	TGAction::SaveActions();
	TGAnimation::SaveAnimations();

	for (TGCharacter *character : _characters)
		character->Save();

	SaveEventHandlers();
	SaveGlobalScriptVariables(*_visionaireGame);
}

void TGameControl::SaveGame(int slot) {
	TMSavegame *savegame;
	if (slot != -1) {
		savegame = new TMSavegame(true, slot, 0, 0, _visionaireGame);
	} else {
		savegame = _ownedSceneControl.GetScene()->GetSelectedSavegame(true);
		if (savegame == nullptr)
			return;
	}

	writeSavegame(savegame, wxString());

	if (slot != -1)
		delete savegame;
}

bool TGameControl::writeSavegame(TMSavegame *savegame, const wxString &name) {
	TTimer timer1;
	TTimer timer2;
	timer1.SetTime();
	timer2.SetTime();
	Save();

	if (!name.IsEmpty()) {
		TVisObjRef game = _visionaire->GetGame();
		game.SetValue(kGameSaveGameName, name, TSendEventEnum::kSendEvent);
	}

	wxFileName fileName;
	int nr = savegame->GetSavegameNr();
	fileName.SetFullName(wxString(Common::String::format("vtp_savedata%d.xml", nr)));

	TXMLStringWriter xmlWriter;
	_visionaire->SaveSaveGame(xmlWriter);
	const bool written = savegame->SaveGame(xmlWriter);
	TTempFile::DeleteTempFiles();
	_visionaire->ResetActiveData(eVisionaireTable::kValue34);

	TVisObjRef gameRef = _visionaire->GetGame();
	gameRef.SetLink(kGameCurrentScene, _ownedSceneControl.GetScene()->GetRef(), false);
	return written;
}

static const int kSceneTableId = 4;

// The size of a slot on the game's save screen, which its screenshots are made for
static wxSize savegameSlotSize(TVisionaireGame *game) {
	TTable *scenes = nullptr;

	if (game->GetTable(kSceneTableId, &scenes) && scenes) {
		for (TVisionaireObject *scene : scenes->GetObjects()) {
			Std::vector<wxRect> rects;
			TVisObjRef(scene).GetRects(kSceneSavegameAreas, rects);

			if (!rects.empty())
				return wxSize(rects.front().GetWidth(), rects.front().GetHeight());
		}
	}

	return wxSize(renderSize.width / 5, renderSize.height / 5);
}

bool TGameControl::SaveSlot(int slot, const wxString &name) {
	const wxSize size = savegameSlotSize(_visionaireGame);
	TMSavegame savegame(false, slot, size.width, size.height, _visionaireGame);

	// The kept picture dates from when a menu was last entered; CanSaveSlot() means the game is on screen
	graphics->MakeSnapshotForSavegame(false);

	return writeSavegame(&savegame, name);
}

bool TGameControl::LoadSlot(int slot) {
	TMSavegame savegame(false, slot, 0, 0, _visionaireGame);

	if (!savegame.Exists())
		return false;

	savegame.CheckVisPaths();
	_isClearingAnimations = true;
	const bool result = LoadGame(&savegame);
	_isClearingAnimations = false;
	return result;
}

bool TGameControl::CanSaveSlot() {
	// In the menus the game's own save screen is there, and the title screen is one of them
	return CanLoadSlot() && _currentCharacter && !_ownedSceneControl.GetScene()->IsMenu() &&
	       _visionaire->GetGame().GetLink(kGameCutsceneAction).IsEmpty();
}

bool TGameControl::CanLoadSlot() {
	return !IsVideoPlaying() && !_ownedSceneControl.FadingToNewScene();
}

bool TGameControl::UnregisterEventHandlerMainLoop(const wxString &name) {
	for (size_t i = 0; i < _engineEventHandlerNamesMainLoop.size(); ++i) {
		if (_engineEventHandlerNamesMainLoop[i] == name.ToU32String()) {
			_engineEventHandlerNamesMainLoop.erase(_engineEventHandlerNamesMainLoop.begin() +
			                                       static_cast<long>(i));
			return true;
		}
	}
	return false;
}

void TGameControl::UpdateRandomTimers() {
	// (a copy, as the timers can add and remove characters)
	Std::vector<TGCharacter *> characters = _ownedSceneControl.GetScene()->GetCharacters();
	for (TGCharacter *character : characters)
		character->CheckRandomTimer();
}

void TGameControl::UpdateWalkingSounds() {
	static TTimer updateTimer;

	if (updateTimer.GetTime() <= 499)
		return;
	if (_soundManager == nullptr) {
		updateTimer.SetTime();
		return;
	}

	TGScene *scene = _ownedSceneControl.GetScene();
	Std::vector<TGCharacter *> characters = scene->GetCharacters();
	int scrollX = scene->GetScrollPos().x;
	int visibleWidth = scene->GetVisibleSize().width;
	float panDivisor = static_cast<float>(visibleWidth) / 200.0f;

	for (TGCharacter *character : characters) {
		if (!character->IsWalkingSoundPlaying())
			continue;

		wxPoint charPos = character->GetPosition();
		int dx = charPos.x - scrollX;
		float distFactor = (dx < 0) ? 0.0f : static_cast<float>(MIN(dx, visibleWidth));
		int pan = static_cast<int>(distFactor / panDivisor - 100.0f);

		float rawVolume = character->GetRef().GetFloat(kCharacterSize);
		int volume;
		if (rawVolume > 100.0f)
			volume = 100;
		else if (rawVolume < 0.0f)
			volume = 0;
		else
			volume = static_cast<int>(rawVolume);

		wxFileName walkSound = character->GetWalkingSound();
		_soundManager->SetStats(walkSound, volume, pan, TSoundTypeEnum::kSound2, false, 0);
	}

	updateTimer.SetTime();
}

bool TGameControl::PreLoad(wxString &filePath, wxString &warning, bool isEditor) {
	_gamePath.Assign(filePath);
	if (!_gamePath.IsAbsolute()) {
		TStandardPaths paths;
		wxString resourcesDir = paths.GetResourcesDir(false);
		_gamePath = wxFileName((resourcesDir + wxString("/")).ToU32String(), filePath.ToU32String());
	}

	if (!_gamePath.IsOk())
		return false;

	TFile file;
	file.OpenRead(_gamePath);
	char magic[5] = "EOF_";
	file.ReadByte(magic[0]);
	file.ReadByte(magic[1]);
	file.ReadByte(magic[2]);
	file.ReadByte(magic[3]);
	magic[4] = 0;
	file.Close();

	warning = wxString();

	// Engine 5.3: the kind of file is told by its first four bytes alone ("<?xm" an XML project, "VBIN" a binary
	// one, "VIS3" and "VIS5" a container; 5.0.x also took the extensions vis, exe and ved for a container).
	bool isVis3 = magic[0] == 'V' && magic[1] == 'I' && magic[2] == 'S' && magic[3] == '3';
	bool isVis5 = magic[0] == 'V' && magic[1] == 'I' && magic[2] == 'S' && magic[3] == '5';

	bool isContainer = isVis3 || isVis5;

	if (g_engineVersion < EngineVersion::k53) {
		wxString ext = _gamePath.GetExt();

		isContainer = isContainer || ext.CmpNoCase(wxString("vis")) == 0 || ext.CmpNoCase(wxString("exe")) == 0 ||
		              ext.CmpNoCase(wxString("ved")) == 0;
	}

	if (isContainer) {
		warning = *passw;
		if (!TComposedFileManager::InitMainContainer(_gamePath, warning))
			return false;

		if (isVis5) {
			filePath = wxString("game.veb");
		} else {
			TComposedFile *container = TComposedFileManager::GetMainContainer();
			int numEntries = container->GetNumberOfEntries();
			int entryIndex = (numEntries == 0) ? 0 : (numEntries - 1);

			wxFileName altFile(filePath.ToU32String());
			wxString newExt = altFile.GetExt() + wxString(Common::String::format("#v#-01#%05d#", entryIndex));
			altFile.SetExt(newExt);
			filePath = altFile.GetFullPath();
		}
	} else if ((magic[0] == '<' && magic[1] == '?' && magic[2] == 'x' && magic[3] == 'm') ||
	           (magic[0] == 'V' && magic[1] == 'B' && magic[2] == 'I' && magic[3] == 'N')) {
		filePath = _gamePath.GetFullPath();
	}

	if (!_gamePath.FileExists())
		return false;

	_gamePath.SetCwd();
	SLoadingScreen loadingScreen;
	TVisObjRef currentRef;
	wxFileName loadFile(filePath.ToU32String());
	int unusedFlag = 0;
	bool loadOk = _visionaire->Load(loadFile, warning, eSaveGame::kValue0, TLoadingTypeEnum::kValue0, &unusedFlag,
	                                nullptr, nullptr);
	if (!loadOk)
		return false;

	g_projectVersion = unusedFlag;
	currentRef = _visionaire->GetGame();
	if (currentRef.IsEmpty()) {
		if (isEditor)
			SetLoadingScreen(loadingScreen);
	} else {
		TVList list15;
		_visionaire->GetList(kParentLink, list15, false);
		TVisObjRef pickedRef = list15.empty() ? currentRef : TVisObjRef(list15.front());
		if (isEditor)
			FillLoadingScreen(loadingScreen, pickedRef);
	}

	Std::vector<TCharHolder> strings;
	currentRef.GetStrings(kGameContainers, strings);
	if (!strings.empty()) {
		TComposedFileManager::Init(_gamePath, *passw, strings);
	} else {
		TComposedFileManager::Init(_gamePath, *passw, currentRef.GetInt(kGameGameComposedFiles), wxFileName(currentRef.GetPath(kGameGameComposedFile)),
		                           currentRef.GetInt(kGameSceneComposedFiles), wxFileName(currentRef.GetPath(kGameSceneComposedFile)),
		                           currentRef.GetInt(kGameCharacterComposedFiles), wxFileName(currentRef.GetPath(kGameCharacterComposedFile)),
		                           currentRef.GetInt(kGameInterfaceComposedFiles), wxFileName(currentRef.GetPath(kGameInterfaceComposedFile)),
		                           currentRef.GetInt(kGameMovieComposedFiles), wxFileName(currentRef.GetPath(kGameMovieComposedFile)));
	}

	return true;
}

void TGameControl::AdjustInterfacesOnScreen(bool force, TPaintControl *scene) {
	// The items are listed again when the character has changed
	if (_lastInterfaceCharacter != _currentCharacter) {
		_lastInterfaceCharacter = _currentCharacter;
		TVList items;
		_currentCharacter->GetRef().GetLinks(kCharacterItems, TypeOrder::kValue0, items);
		for (TGInterface *interface : _currentCharacter->GetInterfaces())
			interface->UpdateItems(items);
	}

	if (scene != nullptr) {
		bool found = false;
		for (TGInterface *interface : _activeInterfaces) {
			if (interface == scene) {
				found = true;
				break;
			}
		}
		if (!found)
			return;
	}

	int windowWidth = 0;
	int windowHeight = 0;
	GetWindowSize(&windowWidth, &windowHeight);
	TGScene *ownedScene = _ownedSceneControl.GetScene();
	bool isMenu = ownedScene->IsMenu();

	bool overrideAll = false;
	if (!isMenu) {
		TVisObjRef game = _visionaire->GetGame();
		overrideAll = game.GetBool(kGameHideInterfaces);
	}

	int remainingWidth = windowWidth;
	int remainingHeight = windowHeight;
	int accumX = 0;
	int accumY = 0;

	if (!isMenu && !_activeInterfaces.empty()) {
		for (TGInterface *interface : _activeInterfaces) {
			if (interface->GetRef().IsEmpty() || !interface->IsActive() || overrideAll)
				continue;

			int margin = interface->GetRef().GetInt(kInterfaceSize);
			auto posMode = static_cast<TInterfacePositionEnum>(interface->GetRef().GetInt(kInterfaceDisplacement));

			int x = 0;
			int y = 0;
			switch (posMode) {
			case TInterfacePositionEnum::kDockTopStacked:
				if (margin > 0) {
					y = accumY;
					remainingHeight -= margin;
					accumY += margin;
				} else {
					int h = interface->GetWorktopHeight();
					y = accumY;
					remainingHeight -= h;
					accumY += h;
				}
				break;
			case TInterfacePositionEnum::kDockBottomStacked:
				if (margin > 0) {
					y = (accumY + remainingHeight) - interface->GetWorktopHeight();
					remainingHeight -= margin;
				} else {
					int h = interface->GetWorktopHeight();
					remainingHeight -= h;
					y = remainingHeight + accumY;
				}
				break;
			case TInterfacePositionEnum::kDockTopRow:
				if (margin > 0) {
					x = accumX;
					remainingWidth -= margin;
					accumX += margin;
				} else {
					int w = interface->GetWorktopWidth();
					x = accumX;
					remainingWidth -= w;
					accumX += w;
				}
				break;
			case TInterfacePositionEnum::kFixedReserveWidth: {
				remainingWidth -= (margin > 0) ? margin : interface->GetWorktopWidth();
				const wxPoint *pt = interface->GetRef().GetPoint(kInterfaceOffset);
				x = pt->x;
				y = pt->y;
				break;
			}
			case TInterfacePositionEnum::kFixed: {
				const wxPoint *pt = interface->GetRef().GetPoint(kInterfaceOffset);
				x = pt->x;
				y = pt->y;
				break;
			}
			case TInterfacePositionEnum::kDraggableClamped: {
				const wxPoint *pt = interface->GetRef().GetPoint(kInterfaceOffset);
				if (force && interface == scene) {
					x = GetMousePos().x - pt->x;
					y = GetMousePos().y - pt->y;
				} else {
					const wxPoint &origin = interface->GetOrigin();
					x = origin.x;
					y = origin.y;
				}
				if (x < 0)
					x = 0;
				else if (windowWidth < interface->GetWorktopWidth() + x)
					x = windowWidth - interface->GetWorktopWidth();
				if (y < 0)
					y = 0;
				else if (windowHeight < interface->GetWorktopHeight() + y)
					y = windowHeight - interface->GetWorktopHeight();
				break;
			}
			}

			wxPoint pos{x, y};
			interface->GetRef().SetValue(kInterfacePosition, pos, TSendEventEnum::kSendEvent);
			interface->SetOrigin(x, y);

			int worktopHeight = interface->GetWorktopHeight();
			int worktopWidth = interface->GetWorktopWidth();
			interface->SetWorktopSize(worktopWidth, worktopHeight);

			int visibleWidth = (windowWidth < worktopWidth + x) ? (windowWidth - x) : worktopWidth;
			int visibleHeight = (windowHeight < worktopHeight + y) ? (windowHeight - y) : worktopHeight;
			interface->SetVisibleSize(visibleWidth, visibleHeight);
		}
	}

	ownedScene->SetOrigin(accumX, accumY);
	ownedScene->SetVisibleSize(remainingWidth, remainingHeight);

	const FloatPoint &scrollPos = ownedScene->GetFloatScrollPos();
	ownedScene->AdjustWindowHorizontal(scrollPos.x);
	ownedScene->AdjustWindowVertical(scrollPos.y);

	TVisObjRef game = _visionaire->GetGame();
	game.SetValue(kGameScrollPosition, wxPoint{static_cast<int>(scrollPos.x), static_cast<int>(scrollPos.y)},
	              TSendEventEnum::kNoEvent);
}

void TGameControl::SetInterfaces() {
	// Rebuilds _activeInterfaces from the current character's own interface list, calling
	// RemoveSpritesAndAnimations() on any interface that's leaving the active set (not present in the new list)
	// before replacing the list wholesale.
	Std::list<TGInterface *> newInterfaces = _currentCharacter->GetInterfaces();

	for (TGInterface *active : _activeInterfaces) {
		bool stillActive = false;
		for (TGInterface *candidate : newInterfaces) {
			if (candidate->GetRef() == active->GetRef()) {
				stillActive = true;
				break;
			}
		}
		if (!stillActive)
			active->RemoveSpritesAndAnimations();
	}

	_activeInterfaces.clear();
	for (TGInterface *interface : newInterfaces) {
		interface->SetObjectsActive(false);
		_activeInterfaces.push_back(interface);
	}
}

void TGameControl::SetCharacterActiveCommand() {
	if (_currentCharacter == nullptr)
		return;

	for (TGInterface *interface : _currentCharacter->GetInterfaces()) {
		TVisObjRef link = interface->GetRef().GetLink(kInterfaceActiveCommand);
		if (link.IsEmpty())
			continue;

		TVisObjRef commandLink = _currentCharacter->GetRef().GetLink(kCharacterActiveCommand);
		if (commandLink == link) {
			TVisObjRef game = _visionaire->GetGame();
			game.SetLink(kGameActiveCommand, link, true);
		} else {
			_currentCharacter->GetRef().SetLink(kCharacterActiveCommand, link, true);
		}
		return;
	}
}

void TGameControl::ChangeCharacter(const TVisObjRef &character, bool immediate, const TVisObjRef &scene) {
	if (!(_currentCharacter->GetRef() == character)) {
		TGCharacter *newChar = GetCharacter(character);
		for (TGCharacter *candidate : _characters) {
			if (candidate->GetRef() == newChar->GetRef()) {
				_currentCharacter->SetRandomTime();
				_currentCharacter = candidate;
				_previousCharacter = candidate;

				TVisObjRef game = _visionaire->GetGame();
				game.SetLink(kGameCurrentCharacter, candidate->GetRef(), false);
				TVisObjRef game2 = _visionaire->GetGame();
				game2.SetLink(kGameScrollCharacter, candidate->GetRef(), false);

				_currentCharacter->SetRandomTime();
				ResetState();
				SetInterfaces();
				SetCharacterActiveCommand();
				break;
			}
		}
	}

	TVisObjRef targetScene = scene.IsEmpty() ? _currentCharacter->GetRef().GetLink(kCharacterScene) : scene;

	TGScene *currentScene = _ownedSceneControl.GetScene();
	if (targetScene == currentScene->GetRef()) {
		AdjustInterfacesOnScreen(false, nullptr);
		ScrollToCharacterIfNeeded(character);
	} else {
		_ownedSceneControl.ShowScene(targetScene, immediate, false);
	}

	if (_lastMousePos.x != -1 || _lastMousePos.y != -1)
		HandleMouseMove(_lastMousePos, false);
}

Std::list<TGInterface *> TGameControl::GetActiveInterfaces() const {
	return _activeInterfaces;
}

Std::list<TGInterface *> TGameControl::GetAllInterfaces() const {
	return _allInterfaces;
}

bool TGameControl::InitCharacters() {
	// Every character is put where its start object is, with the direction of it
	TVList characterList;
	_visionaire->GetList(0, characterList, false);
	if (characterList.empty()) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("There must be at least one character for a valid game.");
		return false;
	}

	for (TVisionaireObject *object : characterList) {
		// (the place and the direction are those of the object the character starts at, not of the character)
		TVisObjRef ref(object);
		TVisObjRef startObject = ref.GetLink(kCharacterStartObject);
		TVisObjRef parent = startObject.GetParent();
		THCharacter *character = new THCharacter(ref, parent);

		wxPoint pos = *startObject.GetPoint(kObjectPosition);
		int direction = startObject.GetInt(kObjectDirection);
		if (direction == -1)
			direction = 0x10E;

		character->Init();
		character->AssignToScene(parent, pos, direction);

		_characters.push_back(character);
		_charactersByHash[PackVisId(character->GetRef().GetId())] = character;
	}

	TVisObjRef startingLink = _visionaire->GetGame().GetLink(kGameFirstCharacter);
	TGCharacter *starting = nullptr;
	for (TGCharacter *candidate : _characters) {
		if (candidate->GetRef() == startingLink) {
			starting = candidate;
			break;
		}
	}

	if (starting != nullptr) {
		_currentCharacter = starting;
		_previousCharacter = starting;

		_visionaire->GetGame().SetLink(kGameCurrentCharacter, starting->GetRef(), false);
		_visionaire->GetGame().SetLink(kGameScrollCharacter, starting->GetRef(), false);
		_visionaire->GetGame().SetLink(kGameActiveCommand, starting->GetRef().GetLink(kCharacterActiveCommand), false);
	}

	if (_currentCharacter == nullptr) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("An active character must be defined for a valid game.");
		return false;
	}

	_startingCharacter = _currentCharacter;
	UpdateCurrentObject();
	return true;
}

void TGameControl::InitGameActions() {
	// The key code of an action, plus 10000 for the release of the key
	_gameActions.clear();

	TVList links;
	_visionaire->GetGame().GetLinks(kGameActions, TypeOrder::kValue0, links);

	// A fixed table of "special" key codes - everything an action can be bound to besides a plain digit, letter,
	// or controller-button pseudo-code (ConvertControllerButtonToSymKey's 1000001-1000015 range).
	static const int kSpecialActionKeyCodes[] = {
		' ', '\r', WXK_ESCAPE, WXK_BACK, ',', '.', '+', '-',
		SDLK_F1, SDLK_F2, SDLK_F3, SDLK_F4, SDLK_F5, SDLK_F6,
		SDLK_F7, SDLK_F8, SDLK_F9, SDLK_F10, SDLK_F11, SDLK_F12,
		SDLK_LEFT, SDLK_RIGHT, SDLK_UP, SDLK_DOWN,
	};
	Std::vector<int> validKeyCodes;
	for (int keyCode : kSpecialActionKeyCodes)
		validKeyCodes.push_back(keyCode);
	for (int c = '0'; c <= '9'; c++)
		validKeyCodes.push_back(c);
	for (int c = 'a'; c <= 'z'; c++)
		validKeyCodes.push_back(c);
	for (int c = 1000001; c <= 1000015; c++)
		validKeyCodes.push_back(c);

	for (TVisionaireObject *object : links) {
		TVisObjRef actionRef(object);
		int keyCode = actionRef.GetInt(kActionExecutionType);

		if (g_engineVersion == EngineVersion::k2009) {
			const int release = (keyCode >= 10000 && keyCode < 1000000) ? 10000 : 0;
			keyCode = release + keyCodeFromSdl12(keyCode - release);
		}

		// The message of the action: kControllerButtonHit if it is a
		// controller-button pseudo-code, else kKeyDown; or, if (keyCode - 10000)
		// names a valid key/button instead, kControllerButtonRelease/kKeyUp.
		bool isControllerCode = keyCode >= 1000001 && keyCode <= 1000015;
		int msg = isControllerCode ? static_cast<int>(TKeyboardMessageEnum::kControllerButtonHit)
		          : static_cast<int>(TKeyboardMessageEnum::kKeyDown);
		for (int validCode : validKeyCodes) {
			if (keyCode != validCode + 10000)
				continue;
			bool shiftedControllerCode = validCode >= 1000001 && validCode <= 1000015;
			msg = shiftedControllerCode ? static_cast<int>(TKeyboardMessageEnum::kControllerButtonRelease) : static_cast<int>(TKeyboardMessageEnum::kKeyUp);
			// the action keeps the key itself: the 10000 only says that it is the release of the key
			keyCode = validCode;
			break;
		}

		bool flag = false;
		TVList conditions;
		actionRef.GetList(kActionActionParts, conditions);
		for (TVisionaireObject *condition : conditions) {
			int type = condition->GetInt(kActionPartCommand);
			if (type == 0x6B) {
				flag = true;
				break;
			}
			if (type == 0x99 && condition->GetInt(kActionPartInt) == 1) {
				flag = true;
				break;
			}
		}

		SGameAction action;
		action.a = keyCode;
		action.flag = flag;
		action.msg = msg;
		action.target = actionRef;
		_gameActions.push_back(action);
	}
}

bool TGameControl::Init() {
	TVisObjRef startScene = _visionaire->GetGame().GetLink(kGameFirstScene);
	_ownedSceneControl.Set(startScene);

	_visionaire->GetGame().SetLink(kGameCurrentScene, startScene, false);
	_visionaire->GetGame().SetValue(kGameScrollCenterCharacter, true, TSendEventEnum::kNoEvent);
	_visionaire->GetGame().SetValue(kGameScrollTo, false, TSendEventEnum::kNoEvent);
	_visionaire->GetGame().SetValue(kGameScrollPosition, wxPoint{}, TSendEventEnum::kNoEvent);
	_visionaire->GetGame().SetValue(kGameScrollDirectionHorizontal, 0, TSendEventEnum::kNoEvent);
	_visionaire->GetGame().SetValue(kGameScrollDirectionVertical, 0, TSendEventEnum::kNoEvent);

	_sceneControl = &_ownedSceneControl;
	_currentCharacter = nullptr;
	_savegameClickPos = wxPoint{-1, -1};
	_lastMousePos = wxPoint{-1, -1};

	TGScene::InitActionAreas();

	TTimer timer;
	timer.SetTime();

	if (!InitCharacters())
		return false;

	InitInterfaces();
	for (TGCharacter *character : _characters)
		character->SetInterfaces();

	SetInterfaces();
	SetCharacterActiveCommand();

	if (wxLog::loglevel > 1)
		wxLog::logexpanded("Interfaces loaded. Needed time: %ld ms", timer.GetTime());

	timer.SetTime();
	TVList fontList;
	_visionaire->GetList(3, fontList, true);
	GetFontManager()->Initialize(fontList);

	InitGameActions();
	InitScripts();

	if (wxLog::loglevel > 1)
		wxLog::logexpanded("Scripts loaded. Needed time: %ld ms", timer.GetTime());

	timer.SetTime();
	_console.Init();

	return true;
}

bool TGameControl::LoadAndInitGame(wxString &filePath, const wxString &extra, wxString language, bool isEditor) {
	TVisObjRef game = _visionaire->GetGame();
	graphics->SetFilters(static_cast<TInterpolationEnum>(game.GetInt(kGameMinificationFilter)),
	                     static_cast<TInterpolationEnum>(game.GetInt(kGameMagnificationFilter)));
	graphics->PreallocateTextures(game.GetInt(kGamePreallocatedTextures));

	const wxPoint *aspectPoint = game.GetPoint(kGameWindowResolution);
	if (g_unlockAspect) {
		_windowWidth = renderSize.width;
		_windowHeight = renderSize.height;
	} else {
		_windowWidth = aspectPoint->x;
		_windowHeight = aspectPoint->y;
	}
	InitControl(_windowWidth, _windowHeight);
	_loadingControl->InitControl(_windowWidth, _windowHeight);
	if (isEditor)
		ShowLoadingScreen();

	TDiagnostic::BeginFixedRegion(wxString("Struktur"));
	wxFileName resolvedFile(filePath.ToU32String());
	resolvedFile.NormalizePath();
	TSignalSlot *slot = isEditor ? this : nullptr;
	bool loaded = _visionaire->LoadDataGame(resolvedFile, extra, TLoadingTypeEnum::kValue1, false, slot, nullptr);

	if (!loaded) {
		if (wxLog::loglevel >= 0) {
			wxString fmt;
			toUTF(&fmt, "Error loading game data from file '%s'");
			wxString gameDirPath = _gamePath.GetFullPath();
			wxLog::logexpanded(fmt.mb_str().c_str(), gameDirPath.mb_str().c_str());
		}
		return false;
	}

	TDiagnostic::EndFixedRegion();
	graphics->SetCacheSize(game.GetInt(kGamePictureCacheSize));

	// the mixer busses of the game
	if (_soundManager != nullptr)
		_soundManager->LoadMixers(_visionaire->GetGame());

	if (language.ToU32String().empty()) {
		TVisObjRef link = game.GetLink(kGameStandardLanguage);
		language = link.GetName().GetFullPath();
	}

	TVList languageList;
	_visionaire->GetList(kNewId, languageList, false);
	if (!languageList.empty()) {
		TVisionaireObject *match = nullptr;
		for (TVisionaireObject *obj : languageList) {
			if (obj->GetName() == language) {
				match = obj;
				break;
			}
		}
		TVisObjRef languageRef(match != nullptr ? match : languageList.front());
		TTText::SetLanguage(languageRef);
	}

	TVList cursorDefs;
	_visionaire->GetList(kLink, cursorDefs, false);
	for (TVisionaireObject *obj : cursorDefs) {
		TVisObjRef ref(obj);
		if (!ref.IsEmpty())
			GetCursorControl()->LoadCursor(ref);
	}

	TVList buttonList;
	_visionaire->GetList(2, buttonList, false);
	for (TVisionaireObject *obj : buttonList) {
		TVisObjRef linkedRef(obj->GetLink(kButtonCursor));
		if (!linkedRef.IsEmpty())
			GetCursorControl()->LinkButtonCursor(PackVisId(linkedRef.GetId()), PackVisId(obj->GetId()));
	}

	TVisObjRef game2 = _visionaire->GetGame();
	_timingValueSeconds = static_cast<float>(game2.GetInt(kGameScrollSpeed)) / 1000.0f;

	if (!Init()) {
		if (wxLog::loglevel >= 0) {
			wxString fmt;
			toUTF(&fmt, "Failed to initialize game.");
			wxLog::logexpanded(fmt.mb_str().c_str());
		}
		return false;
	}

	_sceneControl = &_ownedSceneControl;
	if (isEditor)
		_loadingControl->EndLoading(_soundManager);
	return true;
}

bool TGameControl::ReplaceGame(wxFileName file, bool isEditor) {
	Common::U32String prefix = _gamePath.GetPath() + "/";
	wxFileName resolved(prefix + file.GetFullPath().ToU32String());
	resolved.NormalizePath();
	file = resolved;

	if (!file.Exists()) {
		if (wxLog::loglevel >= 0) {
			wxString fmt;
			toUTF(&fmt, "game file does not exists %s");
			wxString fullPath = file.GetFullPath();
			wxLog::logexpanded(fmt.mb_str().c_str(), fullPath.mb_str().c_str());
		}
		return false;
	}

	wxString fullPath = file.GetFullPath();
	TVisObjRef game = _visionaire->GetGame();
	TVisObjRef link = game.GetLink(kGameStandardLanguage);
	wxString warning = link.GetName().GetFullPath();
	wxString emptyFile;

	auto *gameControl = static_cast<TGameControl *>(g_pGameControl);
	gameControl->GetCursorControl()->Clear();
	TId id(-1, -1);
	UnrefLuaFieldsCache(id, -1);

	if (!gameControl->PreLoad(fullPath, emptyFile, false))
		return false;

	if (!gameControl->LoadAndInitGame(fullPath, emptyFile, warning, false))
		return false;

	static_cast<THGameControl *>(gameControl)->RegisterEventHandler();
	if (!isEditor)
		return true;

	gameControl->InitAfterLoadingScreen();
	TVisObjRef game2 = _visionaire->GetGame();
	TVisObjRef target = game2.GetLink(kGameStartAction);
	TGAction::AddRunningAction(target);
	return true;
}

void TGameControl::HandleEngineEvent(const Common::String &name, const Common::String &arg) {
	// Each function registered for the engine events (RegisterEngineEventHandler) is called with the name of the
	// event and its argument ("EngineEventHandler").
	if ((g_traceFlags & 8) && wxLog::loglevel > 1) {
		wxLog::logexpanded("Engine event \"%s\" for %d functions", name.c_str(),
		                   static_cast<int>(_engineEventHandlerNames.size()));
	}

	for (size_t i = 0; i < _engineEventHandlerNames.size(); i++) {
		wxString convertedName;
		toUTF(&convertedName, name.c_str());
		TArgument nameArg;
		nameArg.Set(convertedName);

		wxString convertedArg;
		toUTF(&convertedArg, arg.c_str());
		TArgument argArg;
		argArg.Set(convertedArg);

		Std::vector<TArgument *> arguments = {&nameArg, &argArg};
		Std::vector<TArgument *> results;

		LuaDebugName("EngineEventHandler");
		LuaExecuteFunction(_engineEventHandlerNames[i], arguments, results);
	}

	// The protected handler (set with system.protectedEngineEventHandler, kept over a loaded game) is called
	// last, with the same two arguments.
	if (!protectedEngineEventHandler->empty()) {
		wxString convertedName;
		toUTF(&convertedName, name.c_str());
		TArgument nameArg;
		nameArg.Set(convertedName);

		wxString convertedArg;
		toUTF(&convertedArg, arg.c_str());
		TArgument argArg;
		argArg.Set(convertedArg);

		Std::vector<TArgument *> arguments = {&nameArg, &argArg};
		Std::vector<TArgument *> results;

		LuaDebugName("ProtectedEngineEventHandler");
		LuaExecuteFunction(*protectedEngineEventHandler, arguments, results);
	}
}

void TGameControl::HandleKeyEvent(TKeyboardMessageEnum msg, const wxString &key, int a, unsigned short b) {
	if (_ownedSceneControl.FadingToNewScene())
		return;
	if (_console.HandleKeyEvent(msg, key, a, b))
		return;

	if (g_engineVersion == EngineVersion::k2009 && a == SDLK_KP_PLUS)
		a = '+';
	else if (g_engineVersion == EngineVersion::k2009 && a == SDLK_KP_MINUS)
		a = '-';

	// Each function registered for the keys is called with the message, the name of the key (the text given for
	// the messages 3 and 6, the name SDL has for the key code otherwise), the key code and the modifiers, and a
	// true answer ends the handling.
	bool useKey = msg == TKeyboardMessageEnum::kAxisMove || msg == TKeyboardMessageEnum::kText;
	for (size_t i = 0; i < _keyboardEventHandlers.size(); i++) {
		TArgument msgArg;
		msgArg.Set(static_cast<int>(msg));

		TArgument nameArg;
		if (useKey) {
			nameArg.Set(key);
		} else {
			wxString converted;
			toUTF(&converted, SDL_GetKeyName(a).c_str());
			nameArg.Set(converted);
		}

		TArgument aArg;
		aArg.Set(a);
		TArgument bArg;
		bArg.Set(static_cast<int>(b));
		TArgument result;
		result.SetType(TArgType::kBool);

		Std::vector<TArgument *> arguments = {&msgArg, &nameArg, &aArg, &bArg};
		Std::vector<TArgument *> results = {&result};

		LuaDebugName("KeyEventHandler");

		if (LuaExecuteFunction(Common::String(_keyboardEventHandlers[i].name.mb_str()), arguments, results) &&
		        result.GetBool())
			return;
	}

	// Outside of a cutscene a key starts the game action of the key, unless the cursor is hidden; in a cutscene
	// the escape key (released: 2) skips it.
	TVisObjRef game = _visionaire->GetGame();
	if (game.GetLink(kGameCutsceneAction).IsEmpty()) {
		TVisObjRef game2 = _visionaire->GetGame();
		if (!game2.GetBool(kGameHideCursor)) {
			StartGameAction(msg, key, a, b);
			return;
		}
	} else if (a == 0x1B && static_cast<int>(msg) == 2) {
		TGAction::SkipCutscene();
		return;
	}

	TVisObjRef game3 = _visionaire->GetGame();
	if (!game3.GetBool(kGameAlwaysAllowSkipText))
		return;

	for (const SGameAction &action : _gameActions) {
		if (action.a != a || action.msg != static_cast<int>(msg))
			continue;
		if (!action.flag)
			return;
		if (_currentText != nullptr && _currentText->GetTarget().GetBool(kTextActive))
			return;
		TGAction::AddRunningAction(action.target);
		return;
	}
}

void TGameControl::HandleControllerAxis(SDL_GameControllerAxis axis, int value, int index) {
	wxString axisName = ConvertControllerAxisToUnicode(axis);
	if (!axisName.IsEmpty()) {
		int scaled = value * 100 / 32768;
		HandleKeyEvent(TKeyboardMessageEnum::kAxisMove, axisName, scaled, static_cast<unsigned short>(index));
	}
}

void TGameControl::HandleControllerButtonRelease(SDL_ControllerButtonEvent button, int index) {
	// re-dispatches through HandleKeyEvent with an empty key name, the same symkey lookup as
	// ConvertControllerButtonToSymKey, and msg=ControllerButtonRelease.
	HandleKeyEvent(TKeyboardMessageEnum::kControllerButtonRelease, wxString(),
	               ConvertControllerButtonToSymKey(button), static_cast<unsigned short>(index));
}

void TGameControl::HandleControllerButtonHit(SDL_ControllerButtonEvent button, int index) {
	// Same as ...Release() above but msg=ControllerButtonHit.
	HandleKeyEvent(TKeyboardMessageEnum::kControllerButtonHit, wxString(),
	               ConvertControllerButtonToSymKey(button), static_cast<unsigned short>(index));
}

void TGameControl::PushEngineEvent(const Common::String &name, const Common::String &arg) {
	wxCriticalSectionLocker locker(EngineEventLock);
	EngineEvents->push_back({name, arg});
}

void TGameControl::SetDelay(double seconds, const Common::String &name) {
	_delaysByName.push_back({seconds, name});
}

void TGameControl::SetDelay(double seconds, int id) {
	_delaysById.push_back({seconds, id});
}

void TGameControl::RegisterEventHandlerMainLoop(const wxString &name) {
	for (const Common::U32String &existing : _engineEventHandlerNamesMainLoop) {
		if (existing == name.ToU32String())
			return;
	}
	_engineEventHandlerNamesMainLoop.push_back(name.ToU32String());
}

// A name is kept once.
void TGameControl::RegisterEventHandlerActionArea(const wxString &name) {
	for (const Common::U32String &existing : _engineEventHandlerNamesActionArea) {
		if (existing == name.ToU32String())
			return;
	}
	_engineEventHandlerNamesActionArea.push_back(name.ToU32String());
}

bool TGameControl::UnregisterEventHandlerActionArea(const wxString &name) {
	for (size_t i = 0; i < _engineEventHandlerNamesActionArea.size(); ++i) {
		if (_engineEventHandlerNamesActionArea[i] == name.ToU32String()) {
			_engineEventHandlerNamesActionArea.erase(_engineEventHandlerNamesActionArea.begin() + static_cast<long>(i));
			return true;
		}
	}
	return false;
}

// Each function registered is called (debug name "ActionAreaEvent") with "ENTER" or "LEAVE", the action area and
// the character; what it answers is not used.
void TGameControl::ActionAreaEvent(bool enter, TVisObjRef &area, TVisObjRef &character) {
	for (size_t i = 0; i < _engineEventHandlerNamesActionArea.size(); i++) {
		TArgument kind;
		TArgument areaArgument;
		TArgument characterArgument;

		kind.Set(wxString(enter ? "ENTER" : "LEAVE"));
		areaArgument.Set(area);
		characterArgument.Set(character);

		Std::vector<TArgument *> arguments = {&kind, &areaArgument, &characterArgument};
		Std::vector<TArgument *> results;

		LuaDebugName("ActionAreaEvent");
		LuaExecuteFunction(Common::String(wxString(_engineEventHandlerNamesActionArea[i]).mb_str()), arguments, results);
	}
}

void TGameControl::GetWalkingSounds(Std::vector<wxFileName> &outSounds) {
	TGScene *scene = _ownedSceneControl.GetScene();
	for (TGCharacter *character : _characters) {
		if (!(character->GetRef().GetLink(kCharacterScene) == scene->GetRef()))
			continue;

		wxFileName fileName(character->GetRef().GetPath(kCharacterWalkingSound));
		if (!fileName.IsOk())
			continue;

		fileName.NormalizePath();
		outSounds.push_back(fileName);
	}
}

void TGameControl::StartTween(const TVisObjTween &tween) {
	// Removes any existing tween targeting the same object, then appends the new one.
	for (auto it = _visObjTweens.begin(); it != _visObjTweens.end();) {
		if (it->target == tween.target)
			it = _visObjTweens.erase(it);
		else
			++it;
	}
	_visObjTweens.push_back(tween);
}

// The handlers are saved as "type:names;type:names ...".
void TGameControl::LoadEventHandlers() {
	TVisObjRef game = _visionaire->GetGame();
	wxString handlersStr = game.GetStr(kGameRegisteredEventHandlers);

	wxStringTokenizer entries(handlersStr, ';');
	while (entries.HasMoreTokens()) {
		wxString entry = entries.GetNextToken();
		wxStringTokenizer parts(entry, ':');
		if (parts.CountTokens() != 2)
			continue;

		wxString type = parts.GetNextToken();
		wxString namesStr = parts.GetNextToken();
		const Common::U32String typeName = type.ToU32String();

		if (typeName == Common::U32String("mainLoop")) {
			_engineEventHandlerNamesMainLoop.clear();

			wxStringTokenizer names(namesStr, ',');
			while (names.HasMoreTokens())
				_engineEventHandlerNamesMainLoop.push_back(names.GetNextToken().ToU32String());
		} else if (typeName == Common::U32String("mouseEvent")) {
			_mouseEventHandlers.clear();

			wxStringTokenizer names(namesStr, ',');
			while (names.HasMoreTokens()) {
				wxStringTokenizer fields(names.GetNextToken(), '|');
				TMouseEventHandler handler;

				if (!fields.HasMoreTokens())
					continue;

				handler.name = fields.GetNextToken();

				while (fields.HasMoreTokens()) {
					long value;

					if (fields.GetNextToken().ToLong(&value, 10))
						handler.mouseButtonFilter.push_back(static_cast<unsigned int>(value));
				}

				if (!handler.mouseButtonFilter.empty())
					_mouseEventHandlers.push_back(handler);
			}
		} else if (typeName == Common::U32String("engineEvent")) {
			_engineEventHandlerNames.clear();

			wxStringTokenizer names(namesStr, ',');
			while (names.HasMoreTokens())
				_engineEventHandlerNames.push_back(Common::String(names.GetNextToken().mb_str()));
		} else if (typeName == Common::U32String("keyEvent")) {
			_keyboardEventHandlers.clear();

			wxStringTokenizer names(namesStr, ',');
			while (names.HasMoreTokens()) {
				TKeyboardEventHandler handler;

				handler.name = names.GetNextToken();
				_keyboardEventHandlers.push_back(handler);
			}
		} else if (typeName == Common::U32String("animationStarted")) {
			TGAnimation::RegisterEventHandlerAnimStarted(namesStr);
		} else if (typeName == Common::U32String("animationStopped")) {
			TGAnimation::RegisterEventHandlerAnimStopped(namesStr);
		} else if (typeName == Common::U32String("textStarted")) {
			TGText::RegisterEventHandlerTextStarted(namesStr);
		} else if (typeName == Common::U32String("textStopped")) {
			TGText::RegisterEventHandlerTextStopped(namesStr);
		}
	}
}

bool TGameControl::Load() {
	TVisObjRef game = _visionaire->GetGame();
	s_stopTime->SetTime();
	_timingValueSeconds = game.GetInt(kGameScrollSpeed) / 1000.0f;
	ClearTexts();

	TVisObjRef game2 = _visionaire->GetGame();

	_currentCharacter = GetCharacterPointer(game2.GetLink(kGameCurrentCharacter));

	TVisObjRef sceneRef = game2.GetLink(kGameCurrentScene);
	_dialog.SetDialog(game2.GetLink(kGameDialog));

	TVisObjRef currentTextTarget = game2.GetLink(kGameCurrentText);
	TVList textTargets;
	_visionaire->GetList(24, textTargets, false);  // (table 24: the active texts)
	for (TVisionaireObject *obj : textTargets) {
		TVisObjRef textLink(obj->GetLink(kTextSavedObject));
		if (textLink.IsEmpty())
			continue;

		TVisObjRef objRef(obj);
		THText *newText = new THText(objRef, textLink);
		newText->Load();

		TVisObjRef sceneTarget = newText->GetTarget().GetLink(kTextOwner);
		if (sceneTarget.IsEmpty()) {
			if (currentTextTarget == *obj)
				_currentText = newText;
			else
				_activeTexts.push_back(newText);
			continue;
		}

		_sceneTexts.push_back(newText);
		TManagedObject *managedObj = _ownedSceneControl.GetScene()->GetObject(sceneTarget);
		if (managedObj == nullptr) {
			// The target id's own byte[3] picks which fallback subsystem to search next - a character
			// (byte[3]==0) or an interface (otherwise, or if the character lookup itself misses).
			if (sceneTarget.GetId()[3] == 0)
				managedObj = GetCharacterPointerEx(sceneTarget);
			if (managedObj == nullptr) {
				for (TGInterface *interface : _activeInterfaces) {
					managedObj = interface->GetObject(sceneTarget);
					if (managedObj != nullptr)
						break;
				}
			}
		}
		if (managedObj != nullptr)
			managedObj->SetText(newText);
	}

	for (TGInterface *interface : _allInterfaces)
		interface->RemoveAllItems();

	TGAction::LoadActions();

	for (TGCharacter *character : _characters)
		character->Load();

	for (TGInterface *interface : _allInterfaces)
		interface->Load();

	_objectManager.SavedObjectChanged();
	SetInterfaces();
	TGAnimation::LoadAnimations();

	// FIXME: stand-in for Deponia 2 only. Without it the board of the inventory is missing the first time it is
	// opened after a load, as its button is not joined to the animation that LoadAnimations() makes.
	if (_visionaire->GetGame().GetStr(kGameGameName).Cmp(wxString("Deponia 2")) == 0) {
		for (TGInterface *interface : _allInterfaces)
			interface->ReattachAnimations();
	}

	LoadEventHandlers();
	LoadGlobalScriptVariables(*_visionaireGame);
	// WORKAROUND: the next save writes a fresh set of the variables, so the loaded records must not stay behind
	_visionaire->ResetActiveData(eVisionaireTable::kValue34);

	_isClearingAnimations = false;

	_ownedSceneControl.SetNextStartScrollPos(*game2.GetPoint(kGameScrollPosition));
	// WORKAROUND: in the 2009 release the scene of a loaded game is shown without the fade. Otherwise the
	// "Change scene" of the first scene is refused during the fade and the game stays in 1000_black.
	_ownedSceneControl.ShowScene(sceneRef, g_engineVersion != EngineVersion::k2009, true);

	if (game2.GetBool(kGameScrollTo)) {
		GetMainControl()->SetIsScrollable(false);
	} else {
		TGScene *scene = _ownedSceneControl.GetScene();
		GetMainControl()->SetIsScrollable(scene->GetRef().GetBool(kSceneScrollOnEdges));
	}

	// Same "either branch performs the identical hash lookup" shape as _currentCharacter's own update above.
	_previousCharacter = GetCharacterPointer(game2.GetLink(kGameScrollCharacter));

	// The link is set again for its change to be noticed
	TVisObjRef gameNameLink = game2.GetLink(kGameStandardLanguage);
	game2.ClearLink(kGameStandardLanguage, false);
	game2.SetLink(kGameStandardLanguage, gameNameLink, true);

	if (game2.GetBool(kGameQuake))
		StartEarthquake(game2.GetInt(kGameQuakeForce), game2.GetInt(kGameQuakeSpeed));
	else
		StopEarthquake();

	UpdateCurrentObject();

	return true;
}

bool TGameControl::LoadGame(TMSavegame *savegame) {
	TVisObjRef game = _visionaire->GetGame();
	wxString fileName = wxFileName(game.GetPath(kGameComposedFile)).GetFullName();

	wxString composedFile = savegame->GetSavegameComposedFile();
	bool namesDiffer = !composedFile.IsEmpty() && fileName.Cmp(composedFile) != 0;

	TTimer unusedTimer1;
	unusedTimer1.SetTime();
	TComposedFile unusedComposedFile;

	wxString containerId("SAVEGAMEPWD30");
	wxFileName normalizedName(savegame->GetFileName().ToU32String());
	normalizedName.NormalizePath();

	if (!TComposedFileManager::SetSavegameFile(normalizedName, containerId)) {
		HandleEngineEvent("LoadingSavegameFailed",
		                  Common::String(static_cast<const char *>(savegame->GetFileName().mb_str())));
		return false;
	}

	wxFileName saveDataFile;
	if (namesDiffer) {
		saveDataFile = wxFileName(composedFile.ToU32String());
		ReplaceGame(saveDataFile, false);
	}
	saveDataFile.SetFullName("vtp_savedata.xml#g#-01#00000#");

	TTimer unusedTimer2;
	unusedTimer2.SetTime();
	if (!_visionaire->LoadSaveGame(saveDataFile, containerId)) {
		HandleEngineEvent("LoadingSavegameFailed",
		                  Common::String(static_cast<const char *>(savegame->GetFileName().mb_str())));
		return false;
	}

	Load();

	// the time played goes on from that of the save
	Common::ScopedPtr<Common::InSaveFile> in(g_system->getSavefileManager()->openForLoading(
	            wxFile::GetSaveFileName(savegame->GetFileName())));
	ExtendedSavegameHeader header;

	if (in && MetaEngine::readSavegameHeader(in.get(), &header))
		g_engine->setTotalPlayTime(header.playtime);

	HandleEngineEvent("LoadingSavegameSuccess",
	                  Common::String(static_cast<const char *>(savegame->GetFileName().mb_str())));
	return true;
}

bool TGameControl::LoadGame(int slot) {
	// slot==-1 loads the scene's currently-selected savegame; any other slot constructs a numbered TMSavegame
	// first. _isClearingAnimations is toggled around the actual load in both cases (same field used elsewhere -
	// see ~TGameControl/IsClearingAnimations).
	if (slot == -1) {
		TMSavegame *selected = _ownedSceneControl.GetScene()->GetSelectedSavegame(false);
		if (selected == nullptr)
			return false;
		_isClearingAnimations = true;
		bool result = LoadGame(selected);
		_isClearingAnimations = false;
		return result;
	}

	TMSavegame save(true, slot, 0, 0, _visionaireGame);
	save.CheckVisPaths();
	_isClearingAnimations = true;
	bool result = LoadGame(&save);
	_isClearingAnimations = false;
	return result;
}

// A tween a script names replaces the one that has the same name.
void TGameControl::StartTween(const Tween &tween, const Common::String &name) {
	for (auto it = _pendingTweens.begin(); it != _pendingTweens.end();) {
		if (it->name == name)
			it = _pendingTweens.erase(it);
		else
			++it;
	}

	_pendingTweens.push_back(tween);
	_pendingTweens.back().name = name;
}

void initGameControlStatics() {
	EngineEvents = new Std::vector<Std::pair<Common::String, Common::String>>();
	fieldsForCurrentPlugin = new Std::map<Common::String, int>();
}

void deinitGameControlStatics() {
	delete fieldsForCurrentPlugin;
	fieldsForCurrentPlugin = nullptr;
	delete EngineEvents;
	EngineEvents = nullptr;
}

void TGameControl::initStatics() {
	TGameControl::s_stopTime = new TTimer();
}

void TGameControl::deinitStatics() {
	delete TGameControl::s_stopTime;
	TGameControl::s_stopTime = nullptr;
}

} // End of namespace Visionnaire
