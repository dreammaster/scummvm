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

#ifndef VISIONNAIRE_VSPLAYER_TG_CHARACTER_H
#define VISIONNAIRE_VSPLAYER_TG_CHARACTER_H

#include "common/std/list.h"
#include "common/std/vector.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vsplayer/tg_way_system.h"
#include "visionnaire/vsplayer/managed/tm_character.h"
#include "visionnaire/vstables/records.h"

namespace Visionnaire {

class TGInterface;
class TGItem;
class TSceneActionArea;

/** The kinds of animation a character plays (the values of kCharacterAnimState and
 *  the kind the Start/StopCharacterAnim functions take; 0 is none). */
enum class TCharacterAnimEnum {
	kNone = 0,
	kWalk = 1,
	kTalk = 2,
	kStand = 3,
	kCharacterAnim = 4,  // an animation started by a script (IsCharacterAnimRunning())
	kRandom = 5,
	kTurn = 6
};

/** The comments of a comment set that are for one command (an empty one: for any). */
struct SCommentSetEntries {
	TVisObjRef set;
	TVList entries;
};

/** The position (a debugging aid) of the last place SetFreeDestination() could not
 *  find a way to. */
extern wxPoint failedPoint;

/** The difference of two directions in degrees (0 to 180). */
int diff(int first, int second);
/** The direction mirrored at the vertical axis. */
int mirror(int direction);

class TGCharacter : public TMCharacter {
public:
	TGCharacter(const TVisObjRef &ref, const TVisObjRef &scene);
	~TGCharacter() override;

	// Virtuals (see TManagedObject for the slots).
	void AnimationStopped(TGAnimation *animation) override;
	void ExecuteEvent(TGEventInfo &info) override;
	bool IsReached(const TVisObjRef &target) const override;
	void AlignCharacter(TVisObjRef &character) const override;
	void ClickedWithoutReach(TGCharacter *character, TMouseEventEnum event) override;
	void Draw() override;
	void Load() override;
	void Save() override;
	void SetAlpha() override;
	bool ReceiveItem(TGEventInfo &info) override;
	wxRect GetCurrentSpriteRect() const override;

	const TVisObjRef &GetRef() const {
		return _objRef;
	}
	TVisObjRef &GetRef() {
		return _objRef;
	}

	// `direction` is a 0-359 compass value, and the result wraps the same way.
	static int GetOppositeDirection(int direction) {
		int sum = direction + 180;
		return sum >= 360 ? direction - 180 : sum;
	}
	/** The registered name of the Lua function that chooses the animation index for a
	 *  direction ("CharacterDirectionHook"). */
	static void RegisterHookFunctionGetCharacterAnimationIndex(const wxString &name);
	/** (Night of the Rabbit) The Lua function that finds a way for the character (`system.waysystemHook`): called with the character, the
	 *  destination and whether the triangles are to be used, it answers a list of points (the way) or nothing. */
	static void RegisterHookFunctionCalcWay(const wxString &name);

	// Setting a character up.
	/** Takes the outfit, comment set, walking sound and random time from the data. */
	void Init();
	/** Puts the character in a scene at a position (and turns it to `direction` unless
	 *  that is -1); runs the actions of the action areas it is in. */
	void AssignToScene(const TVisObjRef &scene, const wxPoint &position, int direction);
	/** Makes the character wear an outfit: its animations of each kind (and the
	 *  directions they are for) are collected. */
	void SetCurrentOutfit(const TVisObjRef &outfit);
	void SetCurrentCommentSet(const TVisObjRef &commentSet);
	/** Sets the way system the character walks on (from a scene's way system object). */
	void SetWaySystem(const TVisObjRef &waySystem, bool init);
	/** Sets the way system's size scaling up and works out the character's size at its position. */
	void InitWaySystem(int spriteHeight);
	/** Moves the character into the walkable area if it is not in it. */
	void CheckCharacterPosition();
	TGWaySystem &GetWaySystem() {
		return _waySystem;
	}
	void SetInterfaces();
	Std::list<TGInterface *> GetInterfaces() const;

	// Walking.
	/** Walks to `destination` (a way is searched; none found: stays where it is). */
	/** Whether the walk animation waits for a steady direction. */
	void SetHarmonizeWalk(bool harmonize) {
		_harmonizeWalk = harmonize;
	}
	void SetFreeDestination(wxPoint destination, bool keepDestinationObject, bool noWayPoints,
	                        bool useTriangles);
	/** The per-frame step along the way. */
	void WalkWay();
	/** The per-frame look at who the character follows / who it is to act on. */
	void UpdateCharacter();
	/** Ends the walk where the character is; `restartAnim`: starts the standing
	 *  (or talking) animation. */
	void StopWalking(bool restartAnim);
	/** Puts the character on the end of its way at once. */
	void SetOnDestination();
	/** Whether it stands (or is on its way to) the place of a character; `strict`
	 *  tests for the exact place of a destination. */
	bool IsReached(const TVisObjRef &target, bool strict) const;
	bool IsWalking() const;
	bool IsWalkingToWayPoint() const;
	bool StandingAt(const wxPoint &position) const;
	/** Turns the character to a direction (starting the turn animation if it has
	 *  one for it). */
	void CheckTurning(int direction);
	void SetCurrentDirection(int direction);
	/** Which animation (index into the list of the kind) a direction is for. */
	int GetDirectionIndex(int direction, TCharacterAnimEnum kind);
	int GetStandingDirection() const;
	/** The way point nearest to the position. */
	TTPoint GetPointNextTo(wxPoint &position);
	/** After a click on `other` this character walks to it. */
	void SetActionCharacter(TGCharacter &other, TMouseEventEnum event);
	bool TurnCharacter();

	// Animations.
	void StartWalkAnim();
	void StartStandingAnim();
	void StartTalkAnim();
	void StartRandomAnim();
	void StartFittingAnimation();
	/** Starts the animation `data` as an animation of `kind`; returns it. */
	TGAnimation *StartCharacterAnim(TVisObjRef &data, TCharacterAnimEnum kind, bool flag);
	void StopCharacterAnim(TCharacterAnimEnum kind, bool restart);
	void StopWalkAnim();
	void StopTalkAnim();
	void StopStandingAnim();
	bool IsCharacterAnimRunning() const;
	TVisObjRef GetCharacterAnim();
	bool IsSpineAnimation() const;
	void ClearSprites();
	void PreloadAnimations();
	void UnloadAnimations();
	void AllowUnloadingOutfitAnimations(bool allow);
	/** Works out the character's size (percent) at its position. */
	void SetCurrentSize();
	/** The size of the sprite shown. */
	wxSize GetCurrentDimension() const;
	void UpdateSpriteRect();
	void SetSpritePosition();
	/** The time the random animation starts after the character did nothing. */
	void SetRandomTime();
	void CheckRandomTimer();
	void AdjustTimers();

	// Walking sound.
	bool IsWalkingSoundPlaying() const;
	wxFileName GetWalkingSound() const;
	void SetCurrentWalkingSound(const wxFileName &file);
	void CheckWalkingSound();
	void StopWalkingSound();

	// Items and talking.
	bool GiveItemTo(TVisObjRef &receiver, const TVisObjRef &item);
	void GiveAllItemsTo(TVisObjRef &receiver);
	/** The character says a comment for `command` (one of its comment sets). */
	void ShowComment(const TVisObjRef &command);
	void UpdateActionAreas();
	void AlignToObject(const TVisObjRef &object);

protected:
	Std::list<TGInterface *> _interfaces;
	Std::vector<TGItem *> _items;
	wxRealPoint _realPosition;
	int _state;
	int _previousState;
	int _directionIndex;
	Std::vector<int> _turnFrom;
	Std::vector<int> _turnTo;
	Std::vector<int> _walkDirections;
	TTimer _walkTimer;
	wxFileName _walkingSound;
	bool _hasWalkingSound;
	bool _walkingSoundPlaying;
	TGWaySystem _waySystem;
	TVisObjRef _outfit;
	TTimer _idleTimer;
	int _walkFrame;
	bool _allowUnloadingOutfitAnimations;
	TVList _walkAnimations;
	TVList _talkAnimations;
	Std::vector<int> _talkDirections;
	TVList _standAnimations;
	Std::vector<int> _standDirections;
	TVList _turnAnimations;
	TTimer _randomTimer;
	int _randomTime;
	TTimer _followTimer;
	int _followReach;
	Std::vector<TCharacterAnimEnum> _animKinds;
	Std::vector<SCommentSetEntries *> _commentSets;
	bool _hasWaySystem;
	Std::list<TSceneActionArea *> _activeAreas;
	int _lastWalkIndex;
	int _lastWalkIndex2;
	bool _harmonizeWalk;

	/** The registered name of the Lua function that chooses the animation index for a direction. */
	static wxString *HookFunctionGetCharacterAnimationIndex;
	static wxString *HookCalculateWay;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_CHARACTER_H
