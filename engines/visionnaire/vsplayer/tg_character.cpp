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

#include "visionnaire/vsplayer/tg_character.h"
#include "visionnaire/visionnaire.h"

#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vsplayer/actions/tg_action.h"
#include "visionnaire/vsplayer/tg_interface.h"
#include "visionnaire/vsplayer/tg_object_manager.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vsplayer/t_scene_action_area.h"
#include "visionnaire/soundengine/t_sound_manager.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/datastruct/visionaire.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vscommon/scripting/argument.h"
#include "visionnaire/vscommon/scripting/lua.h"
#include "visionnaire/vscommon/scripting/vis_lua.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/visionaire_game.h"

namespace Visionnaire {

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

// Field ids that are shared by several record types, named here for what they are
// in a comment set (see field_ids.h for kButtonType/kButtonGroup).
static const int kCommentSetKind = 0x129;      // 5 and 6: the set holds the comments of a list of commands
static const int kCommentSetCommands = 0x248;  // the commands such a set is for

// The action execution types of an area action (see tg_action_info.h): 29 when the
// character enters the area, 30 when it leaves it.
static const int kExecuteEnterArea = 0x1D;
static const int kExecuteLeaveArea = 0x1E;

wxPoint failedPoint;

wxString *TGCharacter::HookFunctionGetCharacterAnimationIndex = nullptr;
wxString *TGCharacter::HookCalculateWay = nullptr;

// The smallest of the three ways round the circle.
int diff(int first, int second) {
	int delta = first - second;
	int best = abs(delta);

	best = MIN(best, abs(delta - 360));
	best = MIN(best, abs(delta + 360));
	return best;
}

int mirror(int direction) {
	int mirrored = 180 - direction;

	if (mirrored < 0)
		mirrored = 540 - direction;
	return mirrored;
}

void TGCharacter::RegisterHookFunctionGetCharacterAnimationIndex(const wxString &name) {
	*HookFunctionGetCharacterAnimationIndex = name;
}

void TGCharacter::RegisterHookFunctionCalcWay(const wxString &name) {
	*HookCalculateWay = name;
}

TGCharacter::TGCharacter(const TVisObjRef &ref, const TVisObjRef &scene) : TMCharacter(ref) {
	_state = 2;
	_previousState = 2;
	_directionIndex = -1;
	_hasWalkingSound = false;
	_walkingSoundPlaying = false;
	_walkFrame = 0;
	_allowUnloadingOutfitAnimations = true;
	_randomTime = 0;
	_followReach = 0;
	_hasWaySystem = false;
	_lastWalkIndex = 0;
	_lastWalkIndex2 = 0;
	_harmonizeWalk = false;

	_objRef.SetValue(kCharacterState, _state, TSendEventEnum::kNoEvent);
	_objRef.SetLink(kCharacterScene, scene, false);
	_objRef.SetValue(kCharacterAnimState, 0, TSendEventEnum::kNoEvent);

	// the kind of the animation shown (the first one: there is one in this version)
	_animKinds.push_back(TCharacterAnimEnum::kNone);
}

TGCharacter::~TGCharacter() {
	_currentAnimation = nullptr;
	StopCharacterAnim(TCharacterAnimEnum::kNone, false);
	ClearSprites();
	UnloadAnimations();

	_interfaces.clear();

	for (SCommentSetEntries *entries : _commentSets)
		delete entries;
	_commentSets.clear();
	_activeAreas.clear();
}

void TGCharacter::SetAlpha() {
	_objRef.SetValue(kCharacterVisibility, (int)(100.0f * _alpha), TSendEventEnum::kNoEvent);
}

void TGCharacter::Save() {
	_objRef.SetValue(kCharacterFollowReachDistance, _followReach, TSendEventEnum::kNoEvent);
	_objRef.SetValue(kCharacterPosition, _position, TSendEventEnum::kNoEvent);
}

// TODO: the rectangle of a 3D model or Spine animation.
wxRect TGCharacter::GetCurrentSpriteRect() const {
	if (_currentAnimation) {
		TPictureIO *sprite = _currentAnimation->GetCurrentSprite();

		if (sprite)
			return sprite->GetDestRect();
	}

	if (_picture)
		return _picture->GetDestRect();

	return wxRect();
}

void TGCharacter::ExecuteEvent(TGEventInfo &info) {
	TManagedObject::ExecuteEvent(info);
}

// Turns another character to face this one.
void TGCharacter::AlignCharacter(TVisObjRef &character) const {
	if (_objRef == character)
		return;

	wxPoint delta = _position - *character.GetPoint(kCharacterPosition);

	character.SetValue(kCharacterDirection, GetAngle((float)delta.x, (float)delta.y), TSendEventEnum::kSendEvent);
}

// TODO: the original moves its animation sprite through a matrix (kCharacterMatrixId) here.
void TGCharacter::Draw() {
	SetSpritePosition();

	// a character that is not shown through a matrix is drawn without them
	bool savedMatrices = false;

	if (_objRef.GetInt(kCharacterMatrixId) == 0) {
		savedMatrices = matricesActive;
		matricesActive = false;
	}

	int tint = _objRef.GetInt(kCharacterTint);

	if (tint & 0xFF000000) {
		if (_objRef.GetBool(kCharacterLightmapActive))
			_color = gameControl()->GetScene()->GetTint(_objRef, _position);
		else
			_color = 0xFFFFFFFF;
	} else {
		_color = tint;
	}

	TManagedObject::Draw();

	if (_objRef.GetInt(kCharacterMatrixId) == 0)
		matricesActive = savedMatrices;
}

// The item is taken from the character that brings it, when this character has an interface to show it in.
bool TGCharacter::ReceiveItem(TGEventInfo &info) {
	if (_objRef == info.character->GetRef())
		return false;

	TVList interfaces;

	_objRef.GetLinks(kCharacterInterfaces, TypeOrder::kValue0, interfaces);

	if (interfaces.empty())
		return false;

	if (_objRef.IsEmpty() || info.action.IsEmpty())
		return false;

	TTCharacter giver(info.character->GetRef());
	TTCharacter receiver(_objRef);

	giver.RemoveItem(info.action);
	receiver.AddItem(info.action, false);
	return true;
}

// Sets the way system's number of size lines and works out the character's size at its position.
void TGCharacter::InitWaySystem(int spriteHeight) {
	_waySystem.SetNoLines(spriteHeight);
	SetCurrentSize();
}

void TGCharacter::AlignToObject(const TVisObjRef &object) {
	int direction = object.GetInt(kObjectDirection);

	if (direction != -1)
		_objRef.SetValue(kCharacterDirection, direction, TSendEventEnum::kSendEvent);
}

void TGCharacter::CheckCharacterPosition() {
	_position = _waySystem.CheckPosition(_position);
}

void TGCharacter::AllowUnloadingOutfitAnimations(bool allow) {
	_allowUnloadingOutfitAnimations = allow;
}

// Keeps the pictures of the outfit's walk, talk and standing animations loaded.
void TGCharacter::PreloadAnimations() {
	TVList *lists[3] = {&_walkAnimations, &_talkAnimations, &_standAnimations};

	for (TVList *list : lists) {
		for (size_t i = 0; i < list->size(); i++) {
			TVisObjRef animation(*list->at((int)i));

			TGAnimation::PreloadAnimation(animation);
		}
	}
}

// The state is zeroed meanwhile (the animations that are unloaded stop, which must not make the character start
// others).
void TGCharacter::UnloadAnimations() {
	int savedState = _state;

	_state = 0;

	TVList *lists[3] = {&_walkAnimations, &_talkAnimations, &_standAnimations};

	for (TVList *list : lists) {
		for (size_t i = 0; i < list->size(); i++) {
			TVisObjRef animation(*list->at((int)i));

			TGAnimation::UnloadAnimation(animation);
		}
	}

	_state = savedState;
}

bool TGCharacter::IsSpineAnimation() const {
	return _currentAnimation && _currentAnimation->IsBonesAnimation();
}

bool TGCharacter::GiveItemTo(TVisObjRef &receiver, const TVisObjRef &item) {
	if (receiver.IsEmpty() || item.IsEmpty())
		return false;

	TTCharacter giver(_objRef);
	TTCharacter taker(receiver);

	giver.RemoveItem(item);
	taker.AddItem(item, false);
	return true;
}

void TGCharacter::GiveAllItemsTo(TVisObjRef &receiver) {
	if (receiver.IsEmpty())
		return;

	TTCharacter taker(receiver);
	TVList items;

	_objRef.GetList(kCharacterItems, items);
	taker.AddItems(items);

	items.clear();
	_objRef.SetValue(kCharacterItems, items, true);
}

// The character says one of the texts of the comment set for the command (the first set when none is for it).
void TGCharacter::ShowComment(const TVisObjRef &command) {
	if (_commentSets.empty())
		return;

	SCommentSetEntries *chosen = nullptr;

	for (SCommentSetEntries *entries : _commentSets) {
		if (entries->set == command) {
			chosen = entries;
			break;
		}

		// a set of the kinds 5 and 6 is for a list of commands
		int kind = entries->set.GetInt(kCommentSetKind);

		if (kind == 5 || kind == 6) {
			TVList commands;
			bool found = false;

			entries->set.GetList(kCommentSetCommands, commands);

			for (TVisionaireObject *item : commands) {
				if (command == *item) {
					found = true;
					break;
				}
			}

			if (found) {
				chosen = entries;
				break;
			}
		}
	}

	if (!chosen)
		chosen = _commentSets.front();

	int count = (int)chosen->entries.size();

	if (count <= 0)
		return;

	TVisObjRef text(chosen->entries.at(g_engine->getRandomNumber(count - 1)));
	int alignment = gameControl()->GetGameSystem()->GetGame().GetInt(kGameTextAlignment);

	gameControl()->StartText(text, this, (TextAlignmentEnum)alignment, TVisObjRef(), wxPoint());
}

// The size (percent) of the character at its position.
void TGCharacter::SetCurrentSize() {
	float size = 100.0f;

	if (_objRef.GetBool(kCharacterScale)) {
		size = _waySystem.GetCalculatedSize(_position);

		int factor = _objRef.GetInt(kCharacterScaleFactor);

		if (factor != 100)
			size = size * (float)factor / 100.0f;
	}

	_objRef.SetValue(kCharacterSize, size, TSendEventEnum::kNoEvent);
}

wxSize TGCharacter::GetCurrentDimension() const {
	const TSprite *sprite = nullptr;

	if (_currentAnimation && _currentAnimation->IsSpriteIndexValid())
		sprite = _currentAnimation->GetCurrentSprite();

	if (!sprite)
		sprite = _picture;

	wxSize size;

	if (sprite) {
		size.width = (int)sprite->GetSizedWidth();
		size.height = (int)sprite->GetSizedHeight();
	}
	return size;
}

int TGCharacter::GetStandingDirection() const {
	if (_directionIndex < 0 || _directionIndex >= (int)_standDirections.size())
		return -1;

	return _standDirections[_directionIndex];
}

TTPoint TGCharacter::GetPointNextTo(wxPoint &position) {
	return TTPoint(_waySystem.GetPointNextTo(position));
}

bool TGCharacter::StandingAt(const wxPoint &position) const {
	if (_state == 0)
		return true;
	if (_state == 2)
		return _position == position;
	return false;
}

// Walking or playing an animation, not standing.
bool TGCharacter::IsWalking() const {
	return (_state & ~2) != 0;
}

// TODO: position 3D model and Spine animations.
void TGCharacter::SetSpritePosition() {
	_picture = nullptr;

	float size = _objRef.GetFloat(kCharacterSize);

	if (_currentAnimation && _currentAnimation->IsSpriteIndexValid())
		_currentAnimation->SetPosition(_position, size);
}

// In the shown scene the animation gets its position (and the scene becomes the one painted to).
void TGCharacter::UpdateSpriteRect() {
	TVisObjRef shownScene = gameControl()->GetVisionaire()->GetGame().GetLink(kGameCurrentScene);

	if (!(_objRef.GetLink(kCharacterScene) == shownScene))
		return;

	gameControl()->GetScene()->SetCurrent();
	SetSpritePosition();
}

bool TGCharacter::IsWalkingToWayPoint() const {
	return _waySystem.IsWalkingToWayPoint();
}

wxFileName TGCharacter::GetWalkingSound() const {
	wxFileName sound = _walkingSound;

	sound.NormalizePath();
	return sound;
}

bool TGCharacter::IsWalkingSoundPlaying() const {
	return _walkingSoundPlaying;
}

// While the character walks in the scene that is shown, its walking sound is played, looping, with the volume of
// its size and panned to where it is on the screen.
void TGCharacter::CheckWalkingSound() {
	if (_state != 3 || !_hasWalkingSound || _walkingSoundPlaying)
		return;

	TVisObjRef shownScene = gameControl()->GetVisionaire()->GetGame().GetLink(kGameCurrentScene);

	if (!(_objRef.GetLink(kCharacterScene) == shownScene))
		return;

	TSoundManager *sounds = g_pGameControl->GetSoundManager();

	if (!sounds)
		return;

	int scrollX = gameControl()->GetScene()->GetScrollPos().x;
	int width = 0, height = 0;

	g_pGameControl->GetWindowSize(&width, &height);

	int x = _position.x - scrollX;

	if (x < 0)
		x = 0;
	else
		x = MIN(x, width);

	int pan = (int)(((double)((float)x / (float)width)) * 200.0 - 100.0);

	float size = _objRef.GetFloat(kCharacterSize);
	int volume = 100;

	if (!(size > 100.0f))
		volume = (0.0f > size) ? 0 : (int)size;

	// (Night of the Rabbit passes the percent that it works out as the volume, which is in decibels: a number above 0 is full volume)
	if (g_engineVersion >= EngineVersion::k503)
		sounds->Play(_walkingSound, TVisObjRef(), volume, pan, true, TSoundTypeEnum::kSound2, 0, 0);
	else
		sounds->Play(_walkingSound, volume, pan, true, TSoundTypeEnum::kSound2, true, 0);
	_walkingSoundPlaying = true;
}

void TGCharacter::SetCurrentWalkingSound(const wxFileName &file) {
	if (_walkingSoundPlaying) {
		TSoundManager *sounds = g_pGameControl->GetSoundManager();

		if (sounds)
			sounds->Stop(_walkingSound);
		_walkingSoundPlaying = false;
	}

	_walkingSound = file;
	_hasWalkingSound = _walkingSound.IsOk();
	CheckWalkingSound();
}

void TGCharacter::StopWalkingSound() {
	if (!_walkingSoundPlaying)
		return;

	TSoundManager *sounds = g_pGameControl->GetSoundManager();

	if (sounds)
		sounds->Stop(_walkingSound);
	_walkingSoundPlaying = false;
}

bool TGCharacter::IsCharacterAnimRunning() const {
	return _objRef.GetInt(kCharacterAnimState) == (int)TCharacterAnimEnum::kCharacterAnim;
}

TVisObjRef TGCharacter::GetCharacterAnim() {
	TVisObjRef anim;

	if (_currentAnimation)
		anim = _currentAnimation->GetState();
	return anim;
}

// Always false.
bool TGCharacter::TurnCharacter() {
	return false;
}

// The time until the random animation is picked between the minimum and maximum of the outfit (10 and 30 seconds
// when it has none).
void TGCharacter::SetRandomTime() {
	TVisObjRef outfit = _objRef.GetLink(kCharacterCurrentOutfit);
	int maxTime = outfit.GetInt(kOutfitRandomMaxTime);
	int minTime = outfit.GetInt(kOutfitRandomMinTime);

	if (maxTime <= 0)
		maxTime = 30000;
	if (minTime <= 0)
		minTime = 10000;

	int span = maxTime + (maxTime == minTime ? 1 : 0) - minTime;

	// (the original divides by zero for a maximum one below the minimum)
	if (span == 0)
		span = 1;

	_randomTime = minTime + (int)g_engine->getRandomNumber(ABS(span) - 1);
	_randomTimer.SetTime();
}

// Whether the character stands near enough to another one (in the same scene).
bool TGCharacter::IsReached(const TVisObjRef &target, bool strict) const {
	if (!(target.GetLink(kCharacterScene) == _objRef.GetLink(kCharacterScene)))
		return false;

	const wxPoint *targetPosition = target.GetPoint(kCharacterPosition);
	int distance = abs(_position.x - targetPosition->x) + abs(_position.y - targetPosition->y);
	int reach;

	if (!strict) {
		// a character that is to be reached at an exact place
		const wxPoint *destination = _objRef.GetPoint(kCharacterActionDestPosition);

		if (*destination != wxPoint{-1, -1})
			return *destination == *targetPosition;

		// else it is near enough when it is within one and a half sprite widths
		const TSprite *sprite = _picture;

		if (!sprite && _currentAnimation && _currentAnimation->IsSpriteIndexValid())
			sprite = _currentAnimation->GetCurrentSprite();

		reach = sprite ? (int)(sprite->GetSizedWidth() * 1.5f) : 50;
	} else {
		float followReach = (float)_followReach;
		float mySize = _objRef.GetFloat(kCharacterSize);
		float itsSize = target.GetFloat(kCharacterSize);

		reach = (int)((itsSize + mySize) * followReach / 200.0f);
	}

	if (reach < distance)
		return false;

	return !_waySystem.CheckCrossBorders(_position, _position);
}

bool TGCharacter::IsReached(const TVisObjRef &target) const {
	return IsReached(target, false);
}

// This character is to act on another one: it walks to it (when it is in the same scene), and the event is kept
// to be run on arrival.
void TGCharacter::SetActionCharacter(TGCharacter &other, TMouseEventEnum event) {
	_objRef.SetLink(kCharacterActionCharacter, other._objRef, false);
	_objRef.ClearLink(kCharacterFollowCharacter, true);

	if (other._objRef.GetLink(kCharacterScene) == _objRef.GetLink(kCharacterScene)) {
		wxPoint destination = *other._objRef.GetPoint(kCharacterActionDestPosition);

		if (destination == wxPoint{-1, -1})
			destination = other.GetPosition();

		_objRef.SetValue(kCharacterDestination, destination, TSendEventEnum::kSendEvent);
		gameControl()->GetObjectManager()->SaveEventInfo(event);
	}

	_followTimer.SetTime();
}

void TGCharacter::ClickedWithoutReach(TGCharacter *character, TMouseEventEnum event) {
	character->SetActionCharacter(*this, event);
}

// After the game was stopped (a menu) the timers are moved on by the time it was stopped.
void TGCharacter::AdjustTimers() {
	long stopped = TGameControl::GetStopTime().GetTime();

	_idleTimer.AdjustTimer(stopped);
	_walkTimer.AdjustTimer(stopped);
	_timer.AdjustTimer(stopped);

	if (_idleTimer.GetTime() < 0)
		_idleTimer.SetTime();
	if (_walkTimer.GetTime() < 0)
		_walkTimer.SetTime();
	if (_timer.GetTime() < 0)
		_timer.SetTime();
}

// The interfaces the character's data lists, as the ones the game has.
void TGCharacter::SetInterfaces() {
	Std::list<TGInterface *> all = gameControl()->GetAllInterfaces();
	TVList links;

	_objRef.GetLinks(kCharacterInterfaces, TypeOrder::kValue1, links);
	_interfaces.clear();

	for (TVisionaireObject *link : links) {
		for (TGInterface *candidate : all) {
			if (candidate->GetRef() == *link) {
				_interfaces.push_back(candidate);
				break;
			}
		}
	}
}

Std::list<TGInterface *> TGCharacter::GetInterfaces() const {
	return _interfaces;
}

// Runs the actions of an area (with the execution type given) that are for this character.
static void runAreaActions(TSceneActionArea &area, const TVisObjRef &character, int executionType) {
	TVList actions;

	area.GetLinks(kActionAreaActions, TypeOrder::kValue0, actions);

	for (TVisionaireObject *item : actions) {
		TVisObjRef areaAction(item);
		TVisObjRef actionCharacter = areaAction.GetLink(kAreaActionCharacter);

		// (an action for any character, or for this one)
		if (actionCharacter.IsAnyObject() || actionCharacter.IsEmpty() || actionCharacter == character) {
			TVisObjRef action = areaAction.GetLink(kAreaActionAction);

			if (action.GetInt(kActionExecutionType) == executionType)
				TGAction::AddRunningAction(action);
		}
	}
}

// WORKAROUND: in Deponia 1's scene `2004 - Viaduct`, Rufus's scripted walk into the dark tunnel enters the
// action area `steg`, which un-hides him while he speaks. Entering that area by this walk is ignored.
static bool isScriptedWalkIntoTheTunnel(const TSceneActionArea &area, const TVisObjRef &character) {
	TVisObjRef game = gameControl()->GetVisionaire()->GetGame();

	if (game.GetStr(kGameGameName).Cmp(wxString("Deponia")) != 0)
		return false;

	if (!(area.GetName() == TCharHolder("steg")) || !(character.GetName() == TCharHolder("Rufus")) ||
	        !(character.GetLink(kCharacterScene).GetName() == TCharHolder("2004 - Viaduct")))
		return false;

	for (TGAction *action : TGAction::GetRunningActions()) {
		if (action->IsFinished())
			continue;

		TVisObjRef data = action->GetDataObject();

		if (data.GetName() == TCharHolder("'com_walk' angewandt") && data.GetParent().GetName() == TCharHolder("e2007-|23|"))
			return true;
	}

	return false;
}

// The actions of the action areas of the scene that the character enters or leaves by walking run.
void TGCharacter::UpdateActionAreas() {
	Std::list<TSceneActionArea *> *areas = TGScene::GetActionAreas(_objRef.GetLink(kCharacterScene));

	if (!areas)
		return;

	Std::list<TSceneActionArea *> inside;

	for (TSceneActionArea *area : *areas) {
		if (area->CanTrigger(_objRef) && area->IsInside(_position))
			inside.push_back(area);
	}

	// the areas it is still in stay; the ones it has left run their "leave" actions
	for (Std::list<TSceneActionArea *>::iterator it = _activeAreas.begin(); it != _activeAreas.end();) {
		Std::list<TSceneActionArea *>::iterator found = Common::find(inside.begin(), inside.end(), *it);

		if (found != inside.end()) {
			inside.erase(found);
			++it;
		} else {
			// (Night of the Rabbit: the scripts that registered for the area events are told first)
			gameControl()->ActionAreaEvent(false, **it, _objRef);
			runAreaActions(**it, _objRef, kExecuteLeaveArea);
			it = _activeAreas.erase(it);
		}
	}

	// the ones it has entered
	for (TSceneActionArea *area : inside) {
		if (!isScriptedWalkIntoTheTunnel(*area, _objRef)) {
			gameControl()->ActionAreaEvent(true, *area, _objRef);
			runAreaActions(*area, _objRef, kExecuteEnterArea);
		}
		_activeAreas.push_back(area);
	}
}

// The comments of the set, sorted by the command they are for (the ones without a command go to the first,
// default, entry).
void TGCharacter::SetCurrentCommentSet(const TVisObjRef &commentSet) {
	TVList entries;

	commentSet.GetLinks(kCommentSetEntries, TypeOrder::kValue0, entries);

	for (SCommentSetEntries *old : _commentSets)
		delete old;
	_commentSets.clear();

	// the default
	_commentSets.push_back(new SCommentSetEntries());

	for (TVisionaireObject *item : entries) {
		TVisObjRef entry(item);
		TVisObjRef command = entry.GetLink(kCommentSetEntryCommand);
		TTText text(entry.GetLink(kCommentSetEntryText));
		bool found = false;

		for (SCommentSetEntries *set : _commentSets) {
			if (set->set == command) {
				set->entries.push_back(text);
				found = true;
				break;
			}
		}

		if (!found) {
			SCommentSetEntries *set = new SCommentSetEntries();

			set->set = command;
			set->entries.push_back(text);
			_commentSets.push_back(set);
		}
	}
}

// The nearest-direction search of GetDirectionIndex(): the index of the first
// animation of the group that has `variants` further animations in it (the animation
// of a variant is chosen by the character's animation index), or of the group's start.
static int groupIndex(int start, int size, int variants) {
	return (size > variants) ? start + variants : start;
}

// How many of the values from `index` on are equal to the one at `index`.
static int countEqualUp(const Std::vector<int> &values, int index) {
	int count = 0;

	for (int i = index; i < (int)values.size() && values[i] == values[index]; i++)
		count++;
	return count;
}

// How many of the values from `index` down are equal to the one at `index`.
static int countEqualDown(const Std::vector<int> &values, int index) {
	int count = 0;

	for (int i = index; i >= 0 && values[i] == values[index]; i--)
		count++;
	return count;
}

// The index of the animation (of the kind; 0 is the kind that is shown) whose direction is nearest to
// `direction`.
int TGCharacter::GetDirectionIndex(int direction, TCharacterAnimEnum kind) {
	if (kind == TCharacterAnimEnum::kNone)
		kind = (TCharacterAnimEnum)_objRef.GetInt(kCharacterAnimState);

	if (!HookFunctionGetCharacterAnimationIndex->IsEmpty()) {
		TArgument character;
		TArgument kindArgument;
		TArgument directionArgument;
		TArgument result;

		character.Set(_objRef);
		kindArgument.Set(static_cast<int>(kind));
		directionArgument.Set(direction);
		result.SetType(TArgType::kInt);

		Std::vector<TArgument *> arguments = {&character, &kindArgument, &directionArgument};
		Std::vector<TArgument *> results = {&result};

		LuaDebugName("CharacterDirectionHook");

		int index = -1;

		if (LuaExecuteFunction(Common::String(HookFunctionGetCharacterAnimationIndex->mb_str()), arguments, results))
			index = result.GetInt();

		if (index != -1)
			return index;
	}

	const Std::vector<int> *list = &_walkDirections;

	if (kind == TCharacterAnimEnum::kTalk)
		list = &_talkDirections;
	else if (kind == TCharacterAnimEnum::kStand)
		list = &_standDirections;

	const Std::vector<int> &directions = *list;
	int count = (int)directions.size();
	int variants = MAX(0, _objRef.GetInt(kCharacterAnimIndex));

	if (count == 0)
		return -1;

	// the group of equal directions at the start
	if (direction < directions[0]) {
		// (below the first: the nearer of the first and, round the circle, the last)
		int toFirst = directions[0] - direction;
		int toLast = direction + 360 - directions[count - 1];

		if (toFirst >= toLast) {
			int size = countEqualDown(directions, count - 1);

			return groupIndex(count - size, size, variants);
		}
		return groupIndex(0, countEqualUp(directions, 0), variants);
	}

	// the last direction that is not above
	int below = 0;

	while (below + 1 < count && directions[below + 1] <= direction)
		below++;

	if (below + 1 < count) {
		int above = below + 1;
		int toAbove = directions[above] - direction;
		int toBelow = direction - directions[below];

		if (toAbove < toBelow)
			return groupIndex(above, countEqualUp(directions, above), variants);

		int size = countEqualDown(directions, below);

		return groupIndex(below - size + 1, size, variants);
	}

	// above the last: the nearer of the last and, round the circle, the first
	int toLast = direction - directions[below];
	int toFirst = directions[0] + 360 - direction;

	if (toLast >= toFirst)
		return groupIndex(0, countEqualUp(directions, 0), variants);

	if (count == 1 || directions[count - 2] != directions[count - 1])
		return count - 1;

	// (the original compares with one less than the size of this group: the last
	// variant of it is never chosen)
	int size = countEqualDown(directions, count - 1);
	int start = count - size;

	return (variants < size - 1) ? start + variants : start;
}

// The walk animation for the direction it is walking in. With harmonized walk animations a change only starts
// after the direction was the same for three updates.
void TGCharacter::StartWalkAnim() {
	int index = GetDirectionIndex(_objRef.GetInt(kCharacterDirection), TCharacterAnimEnum::kWalk);
	bool start = true;

	if (_harmonizeWalk)
		start = (_lastWalkIndex2 == _lastWalkIndex && index == _lastWalkIndex);

	if (start && index >= 0 && index < (int)_walkAnimations.size()) {
		TVisObjRef animation(_walkAnimations.at(index));

		if (!_currentAnimation || memcmp(animation.GetId(), _currentAnimation->GetDataObject().GetId(), 4) != 0) {
			StopCharacterAnim(TCharacterAnimEnum::kNone, false);
			StartCharacterAnim(animation, TCharacterAnimEnum::kWalk, false);
			_walkFrame = 0;
		}
	}

	_lastWalkIndex2 = _lastWalkIndex;
	_lastWalkIndex = index;
}

// The walk is over where the character is.
void TGCharacter::StopWalking(bool restartAnim) {
	_state = 2;
	_objRef.SetValue(kCharacterState, 2, TSendEventEnum::kNoEvent);
	_objRef.SetValue(kCharacterDestination, *_objRef.GetPoint(kCharacterPosition), TSendEventEnum::kNoEvent);
	_objRef.ClearLink(kCharacterDestinationObject, false);

	if (_objRef.GetInt(kCharacterAnimState) == (int)TCharacterAnimEnum::kWalk || IsSpineAnimation())
		StopCharacterAnim(TCharacterAnimEnum::kWalk, true);

	_harmonizeWalk = false;
	_walkFrame = 0;

	StopWalkingSound();

	_objRef.ClearLink(kCharacterActionCharacter, false);

	if (restartAnim) {
		if (_state == 2) {
			if (gameControl()->IsTalking(_objRef))
				StartTalkAnim();
			else
				StartStandingAnim();
		} else if (_state == 3) {
			StartWalkAnim();
		}
	}
}

// Without the branches for the characters shown as Spine skeletons. Starts the animation `data` as one of `kind`
// and makes it the one shown; `flag` plays it backwards.
TGAnimation *TGCharacter::StartCharacterAnim(TVisObjRef &data, TCharacterAnimEnum kind, bool flag) {
	TVisObjRef shownScene = gameControl()->GetVisionaire()->GetGame().GetLink(kGameCurrentScene);
	bool inShownScene = (_objRef.GetLink(kCharacterScene) == shownScene);

	if (!inShownScene && kind != TCharacterAnimEnum::kCharacterAnim)
		return nullptr;

	TCharacterAnimEnum previousKind = _animKinds[0];

	if (_objRef.GetInt(kCharacterAnimState) != 0)
		StopCharacterAnim(TCharacterAnimEnum::kNone, false);

	if (_currentAnimation) {
		TGAnimation::HideAnimation(_currentAnimation, this);
		_currentAnimation = nullptr;
	}

	data.SetValue(kAnimationPosition, _position, TSendEventEnum::kSendEvent);

	// a walk animation that follows another one goes on from its frame
	int frame = -1;

	if (kind == TCharacterAnimEnum::kWalk && previousKind == TCharacterAnimEnum::kWalk &&
	        _objRef.GetBool(kCharacterHarmonizeWalkAnimations))
		frame = _walkFrame;

	TGAnimation *animation = TGAnimation::StartAnimation(data, this, flag, _objRef.GetFloat(kCharacterSize), frame);

	UpdateSpriteRect();

	// (a state other than standing, walking and playing an animation: back to standing)
	if (_state < 2 || _state > 4)
		StopWalking(false);

	if (animation)
		_objRef.SetValue(kCharacterAnimState, (int)kind, TSendEventEnum::kNoEvent);

	_animKinds[0] = kind;
	_currentAnimation = animation;
	return animation;
}

// In its scene the standing character shows the standing animation for the direction it looks to.
void TGCharacter::StartStandingAnim() {
	if (_state != 2)
		return;

	TVisObjRef shownScene = gameControl()->GetVisionaire()->GetGame().GetLink(kGameCurrentScene);

	if (!(_objRef.GetLink(kCharacterScene) == shownScene))
		return;

	int index = GetDirectionIndex(_objRef.GetInt(kCharacterDirection), TCharacterAnimEnum::kStand);

	_directionIndex = index;

	if (index < 0 || index >= (int)_standAnimations.size())
		return;

	TVisObjRef animation(_standAnimations.at(index));

	StartCharacterAnim(animation, TCharacterAnimEnum::kStand, false);
}

// Without the branches for the characters shown as Spine skeletons: ends the animation that is shown; with
// `restart` a fitting one for the state starts (the standing animation is not restarted by it).
void TGCharacter::StopCharacterAnim(TCharacterAnimEnum /*kind*/, bool restart) {
	_randomTimer.SetTime();

	if (_currentAnimation && !_currentAnimation->GetState().IsEmpty()) {
		TGAnimation *animation = _currentAnimation;

		_currentAnimation = nullptr;
		TGAnimation::HideAnimation(animation, this);
	}

	int previous = _objRef.GetInt(kCharacterAnimState);

	_objRef.SetValue(kCharacterAnimState, 0, TSendEventEnum::kNoEvent);

	if (previous == (int)TCharacterAnimEnum::kStand || !restart)
		return;

	if (_state == 2)
		StartStandingAnim();
	else if (_state == 3)
		StartWalkAnim();
}

void TGCharacter::StopTalkAnim() {
	if (_objRef.GetInt(kCharacterAnimState) == (int)TCharacterAnimEnum::kTalk || IsSpineAnimation())
		StopCharacterAnim(TCharacterAnimEnum::kTalk, true);
}

void TGCharacter::StopWalkAnim() {
	if (_objRef.GetInt(kCharacterAnimState) == (int)TCharacterAnimEnum::kWalk || IsSpineAnimation())
		StopCharacterAnim(TCharacterAnimEnum::kWalk, true);

	_harmonizeWalk = false;
	_walkFrame = 0;
}

void TGCharacter::StopStandingAnim() {
	if (_objRef.GetInt(kCharacterAnimState) == (int)TCharacterAnimEnum::kStand || IsSpineAnimation())
		StopCharacterAnim(TCharacterAnimEnum::kNone, true);
}

// An animation has ended. The one that is shown is replaced by a fitting one; after a turn (state 4) the
// character goes on with what it did before.
void TGCharacter::AnimationStopped(TGAnimation *animation) {
	if (gameControl()->IsClearingAnimations() || !animation) {
		if (_currentAnimation == animation)
			_currentAnimation = nullptr;
	} else if (_currentAnimation && animation == _currentAnimation) {
		_currentAnimation = nullptr;
		StopCharacterAnim(_animKinds[0], true);
	}

	// (the animations shown besides the first one, each with its kind.) Every entry of the animation is taken
	// out, and each time the SECOND of the kinds, whichever entry it was - the original does it that way.
	for (size_t i = 0; i < _animations.size();) {
		if (_animations[i] != animation) {
			i++;
			continue;
		}

		_animations.erase(_animations.begin() + i);

		if (_animKinds.size() > 1)
			_animKinds.erase(_animKinds.begin() + 1);
	}

	if (_state == 4) {
		_idleTimer.SetTime();

		if (_previousState == 3) {
			_walkTimer.SetTime();
			_state = 3;
			_objRef.SetValue(kCharacterState, 3, TSendEventEnum::kNoEvent);
			StartWalkAnim();
			CheckWalkingSound();
		}

		_previousState = 2;
	}
}

// Forgets the outfit's animations (turn animations stay).
void TGCharacter::ClearSprites() {
	StopCharacterAnim(TCharacterAnimEnum::kNone, false);

	_walkAnimations.clear();
	_talkAnimations.clear();
	_talkDirections.clear();
	_standAnimations.clear();
	_standDirections.clear();
	_picture = nullptr;
	_walkDirections.clear();
}

void TGCharacter::StartTalkAnim() {
	if (_objRef.GetInt(kCharacterAnimState) == (int)TCharacterAnimEnum::kTalk)
		return;

	int index = GetDirectionIndex(_objRef.GetInt(kCharacterDirection), TCharacterAnimEnum::kTalk);

	if (index < 0 || index >= (int)_talkAnimations.size())
		return;

	TVisObjRef animation(_talkAnimations.at(index));

	StartCharacterAnim(animation, TCharacterAnimEnum::kTalk, false);
}

void TGCharacter::StartFittingAnimation() {
	if (_state == 3) {
		StartWalkAnim();
	} else if (_state == 2) {
		if (gameControl()->IsTalking(_objRef))
			StartTalkAnim();
		else
			StartStandingAnim();
	}
}

// One of the random animations of the outfit that is for the direction the character stands to (or for any),
// picked at random.
void TGCharacter::StartRandomAnim() {
	TVisObjRef outfit = _objRef.GetLink(kCharacterCurrentOutfit);
	TVList candidates;

	outfit.GetLinks(kOutfitRandomAnimations, TypeOrder::kValue1, candidates);

	if (candidates.empty())
		return;

	int standing = GetStandingDirection();
	int fitting = 0;

	for (TVisionaireObject *item : candidates) {
		int direction = item->GetInt(kAnimationDirection);

		if (direction == -1 || direction == standing)
			fitting++;
	}

	if (fitting == 0)
		return;

	int pick = g_engine->getRandomNumber(fitting - 1);

	for (TVisionaireObject *item : candidates) {
		int direction = item->GetInt(kAnimationDirection);

		if (direction != standing && direction != -1)
			continue;

		if (pick == 0) {
			TVisObjRef animation(item);

			StartCharacterAnim(animation, TCharacterAnimEnum::kRandom, false);
			return;
		}
		pick--;
	}
}

// While the character does nothing the random timer runs; when it is out an animation starts.
void TGCharacter::CheckRandomTimer() {
	int kind = _objRef.GetInt(kCharacterAnimState);

	if (kind == (int)TCharacterAnimEnum::kRandom)
		return;

	bool idle = (_state != 3 && gameControl()->IsNoTextDisplayed() &&
	             (kind == (int)TCharacterAnimEnum::kStand || kind == (int)TCharacterAnimEnum::kNone));

	if (!idle)
		_randomTimer.SetTime();

	if (_randomTimer.GetTime() > _randomTime) {
		StartRandomAnim();
		SetRandomTime();
	}
}

// The character looks to a new direction; one of the outfit's turn animations is played when it has one from the
// old to the new direction (within 30 degrees of both).
void TGCharacter::CheckTurning(int direction) {
	int oldDirection = _objRef.GetInt(kCharacterDirection);

	_objRef.SetValue(kCharacterDirection, direction, TSendEventEnum::kNoEvent);

	size_t turns = _turnFrom.size();

	for (size_t i = 0; i < turns * 4; i++) {
		size_t turn = i / 4;

		if (diff(_turnFrom[turn], oldDirection) > 29 || diff(_turnTo[turn], direction) > 29)
			continue;

		_state = 4;

		TVisObjRef animation(_turnAnimations.at((int)turn));
		Std::vector<TSprite> sprites;
		bool mirrored = (i & 3) > 1;

		animation.GetSprites(kAnimationSprites, sprites);

		for (TSprite &sprite : sprites)
			sprite.SetMirrored(mirrored);

		animation.SetValue(kAnimationSprites, sprites, TSendEventEnum::kSendEvent);
		animation.SetValue(kAnimationReplay, (int)(i & 1), TSendEventEnum::kSendEvent);
		StartCharacterAnim(animation, TCharacterAnimEnum::kTurn, false);
		return;
	}
}

// Per frame: a character that is to act on another one does so when it has reached it; a character that follows
// another one stays near it.
void TGCharacter::UpdateCharacter() {
	TVisObjRef actionCharacter = _objRef.GetLink(kCharacterActionCharacter);

	if (!actionCharacter.IsEmpty() && *actionCharacter.GetPoint(kCharacterActionDestPosition) == wxPoint{-1, -1}) {
		TGCharacter *other = gameControl()->GetCharacterPointerEx(actionCharacter);

		if (other && other->IsReached(_objRef, false)) {
			gameControl()->GetObjectManager()->ObjectReached(other);
			StopWalking(true);
		}
	}

	TVisObjRef followed = _objRef.GetLink(kCharacterFollowCharacter);

	if (followed.IsEmpty())
		return;

	// (only in the same scene)
	if (!(followed.GetLink(kCharacterScene) == _objRef.GetLink(kCharacterScene)))
		return;

	if (IsReached(followed, true)) {
		StopWalking(true);

		TVisObjRef followAction = _objRef.GetLink(kCharacterFollowAction);

		if (!followAction.IsEmpty())
			TGAction::AddRunningAction(_objRef.GetLink(kCharacterFollowAction));

		_followTimer.SetTime();
	} else if (_followTimer.GetTime() > 999) {
		// (once a second the way is searched again)
		_objRef.SetValue(kCharacterDestination, *followed.GetPoint(kCharacterPosition), TSendEventEnum::kSendEvent);
		_followTimer.SetTime();
	}
}

// The character is put on the end of its way at once.
void TGCharacter::SetOnDestination() {
	if (_state == 3) {
		_position = _waySystem.GetDestination();
		_objRef.SetValue(kCharacterPosition, _position, TSendEventEnum::kNoEvent);
		_realPosition.x = (float)_position.x;
		_realPosition.y = (float)_position.y;
	}

	TVisObjRef destinationObject = _objRef.GetLink(kCharacterDestinationObject);

	if (!destinationObject.IsEmpty()) {
		int direction = destinationObject.GetInt(kObjectDirection);

		if (direction != -1)
			_objRef.SetValue(kCharacterDirection, direction, TSendEventEnum::kSendEvent);

		_objRef.ClearLink(kCharacterDestinationObject, true);
	}

	SetCurrentSize();
	StopWalking(true);
}

// One step along the way (the step: the speed of the outfit, or of the animation's frame, scaled with the
// character's size).
void TGCharacter::WalkWay() {
	if (_state != 3)
		return;

	float elapsed = (float)_walkTimer.GetTime();

	if (elapsed > 500.0f)
		elapsed = 500.0f;

	float speed = (float)_outfit.GetInt(kOutfitCharacterSpeed);
	bool perSecond = true;

	if (_currentAnimation) {
		Std::vector<float> steps;
		int frame = _currentAnimation->GetCurrentSpriteIndexOrTick();

		_currentAnimation->GetDataObject().GetFloats(kAnimationWalkSteps, steps);

		if (_outfit.GetBool(kOutfitSlideWalkAnimation)) {
			// (the steps are speeds per second)
			if (frame >= 0 && frame < (int)steps.size())
				speed = steps[frame];
			_walkFrame = frame;
		} else {
			// (the steps are the distance to move when the animation goes on to the next frame)
			if (frame == _walkFrame)
				return;

			int previous = _walkFrame;

			_walkFrame = frame;

			if (previous < 0 || previous >= (int)steps.size())
				return;

			speed = steps[previous];

			if (speed == 0.0f)
				return;

			perSecond = false;
		}
	}

	float step = _objRef.GetFloat(kCharacterSize) / 100.0f * speed;

	if (perSecond)
		step = step / 1000.0f * elapsed;

	if ((g_traceFlags & 16) && wxLog::loglevel > 1) {
		Std::vector<float> traceSteps;

		if (_currentAnimation)
			_currentAnimation->GetDataObject().GetFloats(kAnimationWalkSteps, traceSteps);

		wxLog::logexpanded("WalkWay: speed %f, step %f, elapsed %f, size %f, animation %d, per second %d, outfit speed %d, slide %d, "
		                   "frame %d, steps %d (first %f)",
		                   speed, step, elapsed, _objRef.GetFloat(kCharacterSize), _currentAnimation ? 1 : 0, perSecond ? 1 : 0,
		                   _outfit.GetInt(kOutfitCharacterSpeed), (int)_outfit.GetBool(kOutfitSlideWalkAnimation),
		                   _currentAnimation ? _currentAnimation->GetCurrentSpriteIndexOrTick() : -2, (int)traceSteps.size(),
		                   traceSteps.empty() ? 0.0f : traceSteps[0]);
	}

	_walkTimer.SetTime();

	int angle = -1;
	bool arrived = _waySystem.GetNextPosition(_realPosition, &angle, step);

	_position.x = (int)_realPosition.x;
	_position.y = (int)_realPosition.y;
	_objRef.SetValue(kCharacterPosition, _position, TSendEventEnum::kNoEvent);

	if (!arrived) {
		if (angle != -1) {
			_objRef.SetValue(kCharacterDirection, angle, TSendEventEnum::kNoEvent);
			StartWalkAnim();
		}
	} else {
		TVisObjRef destinationObject = _objRef.GetLink(kCharacterDestinationObject);

		if (!destinationObject.IsEmpty()) {
			// (an object to walk to: it is reached, and the character looks to its direction)
			int direction = destinationObject.GetInt(kObjectDirection);

			if (direction != -1)
				_objRef.SetValue(kCharacterDirection, direction, TSendEventEnum::kSendEvent);

			StopWalking(true);
			gameControl()->GetObjectManager()->ObjectReached(*this, destinationObject);
			_objRef.ClearLink(kCharacterDestinationObject, true);
		} else {
			// (a character to act on)
			TVisObjRef actionCharacter = _objRef.GetLink(kCharacterActionCharacter);

			if (!actionCharacter.IsEmpty() && *actionCharacter.GetPoint(kCharacterActionDestPosition) != wxPoint{-1, -1}) {
				TGCharacter *other = gameControl()->GetCharacterPointerEx(actionCharacter);

				if (other && other->IsReached(_objRef, false))
					gameControl()->GetObjectManager()->ObjectReached(other);
			}

			StopWalking(true);
		}
	}

	SetCurrentSize();
	UpdateActionAreas();
}

// Takes the scene's way system; a walk that was going on ends. `init` also sets the way system's number of size
// lines again and the character's size.
void TGCharacter::SetWaySystem(const TVisObjRef &waySystem, bool init) {
	_hasWaySystem = _waySystem.SetWaySystem(waySystem);

	if (init) {
		_waySystem.SetNoLines(_waySystem.GetNoLines());
		SetCurrentSize();
	}

	if (IsWalking())
		StopWalking(true);
}

// The character looks to a new direction; the animation that is shown changes to the one for it.
void TGCharacter::SetCurrentDirection(int direction) {
	int previous = _directionIndex;

	_directionIndex = GetDirectionIndex(direction, TCharacterAnimEnum::kNone);

	if (previous == _directionIndex)
		return;

	switch ((TCharacterAnimEnum)_objRef.GetInt(kCharacterAnimState)) {
	case TCharacterAnimEnum::kRandom:
		StopCharacterAnim(TCharacterAnimEnum::kRandom, true);
		break;
	case TCharacterAnimEnum::kWalk:
		StopWalking(true);
		break;
	case TCharacterAnimEnum::kTalk:
		StopCharacterAnim(TCharacterAnimEnum::kTalk, false);
		StartTalkAnim();
		break;
	case TCharacterAnimEnum::kStand:
		StopCharacterAnim(TCharacterAnimEnum::kStand, false);
		StartStandingAnim();
		break;
	default:
		break;
	}
}

// Puts the character in a scene, at a position, looking to `direction` (unless that is -1), and takes the
// scene's way system. The action areas that it is in count as entered.
void TGCharacter::AssignToScene(const TVisObjRef &scene, const wxPoint &position, int direction) {
	_objRef.SetLink(kCharacterScene, scene, false);

	_position = position;
	_objRef.SetValue(kCharacterPosition, _position, TSendEventEnum::kNoEvent);
	_realPosition.x = (float)_position.x;
	_realPosition.y = (float)_position.y;

	if (direction != -1) {
		_directionIndex = GetDirectionIndex(direction, TCharacterAnimEnum::kNone);
		_objRef.SetValue(kCharacterDirection, direction, TSendEventEnum::kNoEvent);
	}

	StopWalking(false);
	_objRef.SetValue(kCharacterState, _state, TSendEventEnum::kNoEvent);
	StopCharacterAnim(TCharacterAnimEnum::kNone, true);

	TVisObjRef waySystem = scene.GetLink(kSceneCurrentWaySystem);

	_hasWaySystem = _waySystem.SetWaySystem(waySystem);

	if (IsWalking())
		StopWalking(true);

	_activeAreas.clear();

	Std::list<TSceneActionArea *> *areas = TGScene::GetActionAreas(scene);

	if (!areas)
		return;

	for (TSceneActionArea *area : *areas) {
		if (area->CanTrigger(_objRef) && area->IsInside(_position)) {
			_activeAreas.push_back(area);
			runAreaActions(*area, _objRef, kExecuteEnterArea);
		}
	}
}

// Walks to `destination`.
void TGCharacter::SetFreeDestination(wxPoint destination, bool keepDestinationObject, bool noWayPoints,
                                     bool useTriangles) {
	if (!keepDestinationObject)
		_objRef.ClearLink(kCharacterDestinationObject, false);

	// (a scene without a way system: the way point that is nearest)
	if (!_hasWaySystem) {
		TTPoint nearest(_waySystem.GetPointNextTo(destination));

		destination = *nearest.GetPoint(kPointPosition);
		_objRef.SetValue(kCharacterDestination, destination, TSendEventEnum::kNoEvent);
	}

	if (_position == destination) {
		StopWalking(true);
		return;
	}

	int previousDirection = _directionIndex;

	// When a script has registered a function for the way, it is asked first (debug name
	// "CharacterCalculateWay"): with the answer, a list of points, that is the way; with none the way is found
	// as always.
	bool hooked = false;

	if (!HookCalculateWay->IsEmpty()) {
		TArgument characterArgument;
		TArgument destinationArgument;
		TArgument trianglesArgument;
		TArgument answer;

		characterArgument.Set(_objRef);
		destinationArgument.Set(destination);
		trianglesArgument.Set(useTriangles);
		answer.SetType(TArgType::kPointList);

		Std::vector<TArgument *> arguments = {&characterArgument, &destinationArgument, &trianglesArgument};
		Std::vector<TArgument *> results = {&answer};

		LuaDebugName("CharacterCalculateWay");

		if (LuaExecuteFunction(Common::String(HookCalculateWay->mb_str()), arguments, results)) {
			// (an empty list: the script does not let the character walk)
			if (answer.GetPointList().empty())
				return;

			_waySystem.SetPath(answer.GetPointList());
			_objRef.SetValue(kCharacterDestination, _waySystem.GetDestination(), TSendEventEnum::kSendEvent);

			int angle = _waySystem.GetDirectionToNextDestination(_position);

			_directionIndex = GetDirectionIndex(angle, TCharacterAnimEnum::kNone);
			CheckTurning(angle);
			hooked = true;
		}
	}

	if (hooked) {
		// (the rest is as after a way that was found here)
	} else if (useTriangles) {
		if (_waySystem.CalculateWayTriangles(_position, destination)) {
			_objRef.SetValue(kCharacterDestination, _waySystem.GetDestination(), TSendEventEnum::kNoEvent);
			CheckTurning(_waySystem.GetDirectionToNextDestination(_position));
		} else {
			// no way: the character turns to the destination and stays
			int angle = GetAngle((float)(destination.x - _position.x), (float)(destination.y - _position.y));

			_directionIndex = GetDirectionIndex(angle, TCharacterAnimEnum::kNone);
			_objRef.SetValue(kCharacterDirection, angle, TSendEventEnum::kNoEvent);
			_objRef.SetValue(kCharacterDestination, _position, TSendEventEnum::kNoEvent);
			StopWalking(true);
			return;
		}
	} else if (!_waySystem.CheckCrossBorders(_position, destination)) {
		// the way is a straight line
		_waySystem.SetDestination(destination);

		int angle = _waySystem.GetDirectionToNextDestination(_position);

		_directionIndex = GetDirectionIndex(angle, TCharacterAnimEnum::kNone);
		CheckTurning(angle);
	} else {
		// the way along the way points
		TTPoint wayPoint;

		wayPoint = TTPoint(_waySystem.GetPointNextTo(destination));

		if (!wayPoint.IsEmpty() && _waySystem.CalculateWay(wayPoint, _position, destination) && !noWayPoints) {
			_objRef.SetValue(kCharacterDestination, _waySystem.GetDestination(), TSendEventEnum::kNoEvent);

			int angle = _waySystem.GetDirectionToNextDestination(_position);

			_directionIndex = GetDirectionIndex(angle, TCharacterAnimEnum::kNone);
			CheckTurning(angle);
		} else {
			// no way
			failedPoint = destination;
			_objRef.SetValue(kCharacterDestination, _position, TSendEventEnum::kNoEvent);
			StopWalking(true);
			return;
		}
	}

	_idleTimer.SetTime();

	if (_state == 4) {
		// (a turn animation is playing: the walk starts after it)
		_previousState = 3;
	} else if (_state == 3) {
		if (_directionIndex != previousDirection)
			StartWalkAnim();
	} else {
		_walkTimer.SetTime();
		_state = 3;
		_objRef.SetValue(kCharacterState, 3, TSendEventEnum::kNoEvent);
		StartWalkAnim();
		CheckWalkingSound();
	}
}

// The character wears an outfit; its walk, talk and standing animations are collected with the directions they
// are for (and are set to move the character and to play once), and so are the turn animations (with the
// directions they turn from and to).
void TGCharacter::SetCurrentOutfit(const TVisObjRef &outfit) {
	if (outfit == _outfit)
		return;

	StopCharacterAnim(TCharacterAnimEnum::kNone, false);

	if (_allowUnloadingOutfitAnimations)
		UnloadAnimations();

	_outfit = outfit;

	ClearSprites();

	// (the lists of walk, talk and standing animations with the directions they are for;
	// each animation moves the character and runs once)
	TVList links;
	TVisObjRef animation;

	outfit.GetLinks(kOutfitTalkAnimations, TypeOrder::kValue1, links);

	for (TVisionaireObject *item : links) {
		animation.Set(item);
		_talkDirections.push_back(animation.GetInt(kAnimationDirection));
		animation.SetValue(kAnimationMove, true, TSendEventEnum::kSendEvent);
		animation.SetValue(kAnimationNumberOfLoops, 0, TSendEventEnum::kSendEvent);
		_talkAnimations.push_back(animation);
	}

	links.clear();
	outfit.GetLinks(kOutfitStandingAnimations, TypeOrder::kValue1, links);

	for (TVisionaireObject *item : links) {
		animation.Set(item);
		_standDirections.push_back(animation.GetInt(kAnimationDirection));
		animation.SetValue(kAnimationMove, true, TSendEventEnum::kSendEvent);
		animation.SetValue(kAnimationNumberOfLoops, 0, TSendEventEnum::kSendEvent);
		_standAnimations.push_back(animation);
	}

	links.clear();
	outfit.GetLinks(kOutfitWalkAnimations, TypeOrder::kValue1, links);

	for (TVisionaireObject *item : links) {
		animation.Set(item);
		_walkDirections.push_back(animation.GetInt(kAnimationDirection));
		animation.SetValue(kAnimationMove, true, TSendEventEnum::kSendEvent);
		animation.SetValue(kAnimationNumberOfLoops, 0, TSendEventEnum::kSendEvent);
		_walkAnimations.push_back(animation);
	}

	// the turn animations play once
	links.clear();
	outfit.GetLinks(kOutfitTurnAnimations, TypeOrder::kValue1, links);

	for (TVisionaireObject *item : links) {
		animation.Set(item);
		animation.SetValue(kAnimationNumberOfLoops, 1, TSendEventEnum::kSendEvent);
		_turnFrom.push_back(animation.GetInt(kAnimationDirection));
		_turnTo.push_back(animation.GetInt(kAnimationEndDirection));
		_turnAnimations.push_back(animation);
	}

	// in the scene that is shown the new animations are loaded and the character shows
	// the one that fits
	TVisObjRef shownScene = gameControl()->GetVisionaire()->GetGame().GetLink(kGameCurrentScene);
	bool inShownScene = (_objRef.GetLink(kCharacterScene) == shownScene);

	if (inShownScene)
		PreloadAnimations();

	_directionIndex = GetDirectionIndex(_objRef.GetInt(kCharacterDirection), TCharacterAnimEnum::kNone);

	if (inShownScene) {
		if (_state == 2) {
			if (gameControl()->IsTalking(_objRef))
				StartTalkAnim();
			else
				StartStandingAnim();
		} else if (_state == 3) {
			StartWalkAnim();
		}
	}
}

void TGCharacter::Init() {
	SetCurrentOutfit(_objRef.GetLink(kCharacterCurrentOutfit));
	SetCurrentCommentSet(_objRef.GetLink(kCharacterCurrentCommentSet));

	_walkingSound = _objRef.GetPath(kCharacterWalkingSound);
	_hasWalkingSound = _walkingSound.IsOk();

	SetRandomTime();
	_idleTimer.SetTime();
	_walkTimer.SetTime();
}

// Restores the character from its saved data.
void TGCharacter::Load() {
	SetLifetime(0);

	TVisObjRef outfit = _objRef.GetLink(kCharacterCurrentOutfit);

	if (_outfit == outfit) {
		_directionIndex = GetDirectionIndex(_objRef.GetInt(kCharacterDirection), TCharacterAnimEnum::kNone);
		TGAnimation::ReattachAnimations(*this);
	} else {
		SetCurrentOutfit(outfit);
	}

	SetCurrentCommentSet(_objRef.GetLink(kCharacterCurrentCommentSet));

	_active = _objRef.GetBool(kCharacterActive);

	_position = *_objRef.GetPoint(kCharacterPosition);
	_realPosition.x = (float)_position.x;
	_realPosition.y = (float)_position.y;

	TVisObjRef scene = _objRef.GetLink(kCharacterScene);

	_hasWaySystem = _waySystem.SetWaySystem(scene.GetLink(kSceneCurrentWaySystem));
	_waySystem.SetNoLines((int)scene.GetSprite(kSceneSprite).GetSizedHeight());

	_followReach = _objRef.GetInt(kCharacterFollowReachDistance);
	_state = _objRef.GetInt(kCharacterState);

	_walkingSound = _objRef.GetPath(kCharacterWalkingSound);
	_hasWalkingSound = _walkingSound.IsOk();
	_walkingSoundPlaying = false;

	// a walk goes on to where it was going
	if (_state == 3)
		SetFreeDestination(*_objRef.GetPoint(kCharacterDestination), false, false, false);

	// (a random animation does not come back: the standing one does)
	if (_objRef.GetInt(kCharacterAnimState) == (int)TCharacterAnimEnum::kRandom)
		_objRef.SetValue(kCharacterAnimState, (int)TCharacterAnimEnum::kStand, TSendEventEnum::kSendEvent);

	_alpha = (float)_objRef.GetInt(kCharacterVisibility) / 100.0f;
	_timer.SetTime();
	SetDestAlpha(_objRef.GetInt(kCharacterDestVisibility), _objRef.GetInt(kCharacterTimeToDestVisibility));

	TVList items;

	_objRef.GetLinks(kCharacterItems, TypeOrder::kValue0, items);

	for (TGInterface *shown : _interfaces)
		shown->UpdateItems(items);

	_activeAreas.clear();
	UpdateActionAreas();

	SetRandomTime();
}

void TGCharacter::initStatics() {
	TGCharacter::HookCalculateWay = new wxString();
	TGCharacter::HookFunctionGetCharacterAnimationIndex = new wxString();
}

void TGCharacter::deinitStatics() {
	delete TGCharacter::HookFunctionGetCharacterAnimationIndex;
	TGCharacter::HookFunctionGetCharacterAnimationIndex = nullptr;
	delete TGCharacter::HookCalculateWay;
	TGCharacter::HookCalculateWay = nullptr;
}

} // End of namespace Visionnaire
