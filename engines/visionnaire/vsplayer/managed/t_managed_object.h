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

#ifndef VISIONNAIRE_VSPLAYER_MANAGED_T_MANAGED_OBJECT_H
#define VISIONNAIRE_VSPLAYER_MANAGED_T_MANAGED_OBJECT_H

#include "common/algorithm.h"
#include "common/std/vector.h"
#include "common/util.h"

#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/actions/tg_action_info.h"
#include "visionnaire/vsplayer/tg_event_info.h"
#include "visionnaire/baselib/t_timer.h"
#include "visionnaire/baselib/t_polygon_list.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vscommon/scripting/id.h"

namespace Visionnaire {

class TGCharacter;
class TGText;
class TPictureIO;
class TVList;
class TGDetectInfo;
enum class TMouseEventEnum;

// The direction of the vector (dx, dy) as an angle in degrees, 0 to 359 (see the definition).
int GetAngle(float dx, float dy);

class TManagedObject : public TAnimationOwner {
public:
	/** The Lua function that draws the objects (registered by the script command registerHookFunction("renderObject", ...)). */
	static Common::String *HookFunctionRender;
	TManagedObject() = default;
	explicit TManagedObject(const TVisObjRef &objRef) : _objRef(objRef) {
	}
	virtual ~TManagedObject();

	// Clears _text if it's the one finishing.
	void TextFinished(TGText *text) {
		if (_text == text)
			_text = nullptr;
	}

	virtual wxPoint GetPosition() const {
		return _position;
	}
	const TVisObjRef &GetRef() const {
		return _objRef;
	}
	// The object's name as shown to the player. The base returns an empty string; TMCharacter and TMObject
	// return the language text of the object's name.
	virtual wxString GetLanguageName() const {
		return wxString();
	}
	virtual int GetCenter() const {
		return _center;
	}
	virtual void SetActiveSprite(bool /*active*/) {
	}
	virtual void SetAlpha() {
	}
	virtual void ShowSnoopAnimation(bool /*show*/) {
	}
	// The base always returns -1; Draw() below passes this through as the primary animation's per-frame
	// override.
	virtual int GetDirection() const {
		return -1;
	}

	// active, inside the bounding rect, and inside the hit-test polygon.
	virtual bool IsInside(const wxPoint &pt) const {
		if (!_active)
			return false;
		if (!_boundingRect.Contains(pt))
			return false;
		return IsPointInsidePolygon(pt, _polygons);
	}
	// The base ignores `info` entirely, degenerating to the one-argument overload above (a subclass override of
	// either overload still takes effect normally through virtual dispatch).
	virtual bool IsInside(const wxPoint &pt, const TGDetectInfo &/*info*/) const {
		return IsInside(pt);
	}
	virtual bool IsWalkable() const {
		return false;
	}
	virtual void AlignCharacter(TVisObjRef &/*character*/) const {
	}

	virtual void HandlePreExecution(TGEventInfo &/*info*/) {
	}
	virtual bool ReceiveItem(TGEventInfo &/*info*/) {
		return false;
	}
	virtual void Load() {
	}
	virtual void Save() {
	}
	virtual void GetActionList(TVList &/*outActions*/) const {
	}
	virtual void DrawSnoopAnimation() {
	}

	// Clears the primary animation slot if it matches, and removes `animation` from the secondary list either
	// way.
	void AnimationStopped(TGAnimation *animation) override {
		if (_currentAnimation == animation)
			_currentAnimation = nullptr;
		auto it = Common::find(_animations.begin(), _animations.end(), animation);
		if (it != _animations.end())
			_animations.erase(it);
	}

	// (Needs TGCharacter's full definition, so implemented in the .cpp.)
	virtual void HandlePostExecution(TGEventInfo &info, const TGActionInfo &actionInfo);
	// (Needs TGCharacter's/TTAction's full definitions, so implemented in the .cpp.)
	virtual void ExecuteMatchingAction(TVList &candidates, Std::vector<TypeActionExecution> &types,
	                                   const TGEventInfo &info, TGActionInfo &outAction);
	// (Needs TGCharacter's full definition, so implemented in the .cpp.)
	virtual void GetActionsToTest(TGEventInfo &info, Std::vector<TypeActionExecution> &outTypes,
	                              TGActionInfo &outAction);
	// Calls HandlePreExecution(), gets the candidates to test, optionally aligns the event's own character
	// towards this object, then tries ExecuteMatchingAction() against this object's own action list.
	virtual void ExecuteEvent(TGEventInfo &info);

	// Records this object as the "clicked without being in reach" target and forwards the mouse event to the
	// global object manager.
	virtual void ClickedWithoutReach(TGCharacter *character, TMouseEventEnum event);

	/** Makes the object count as reached whatever the position of the character (see _bypassReachCheck). Used by the
	 *  workaround of the door of the mayor's office (TGObjectManager::ObjectReached). */
	void SetReachBypass(bool bypass) {
		_bypassReachCheck = bypass;
	}

	// The given target's own stored screen position matches this object's GetPosition().
	virtual bool IsReached(const TVisObjRef &target) const {
		const wxPoint *pt = target.GetPoint(kCharacterPosition);
		return pt && *pt == GetPosition();
	}

	// Deactivating hides (and clears) the primary animation; activating just flips the flag.
	virtual void SetActive(bool active) {
		if (_currentAnimation && _active && !active) {
			TGAnimation::HideAnimation(_currentAnimation, this);
			_currentAnimation = nullptr;
		}
		_active = active;
	}
	bool IsActive() const {
		return _active;
	}

	// Releases the picture's sprite and the primary animation's sprites, if present. (Needs TPictureIO's full
	// definition, so implemented in the .cpp.)
	virtual void RemoveSprites();

	// Prepares the primary animation (unless it's a bones animation, which is prepared via the
	// secondary-animation loop below instead) or refreshes the plain picture if there's no primary animation;
	// always prepares every sprite-valid secondary animation.
	virtual void Prepare();

	// The id of the game-data reference, copied as the TId it is (its three bytes of id and the byte of the
	// table).
	TId GetOwnerId() const override {
		return TId(PackVisId(_objRef.GetId()), _objRef.GetId()[3]);
	}
	// The game-data reference's own name.
	wxString GetOwnerName() const override {
		return _objRef.GetName();
	}

	// Compares GetCenter() - called polymorphically on both sides, matching GetCenter()'s own virtual-ness
	// above.
	static bool CompObjectCenter(const TManagedObject *a, const TManagedObject *b) {
		return a->GetCenter() < b->GetCenter();
	}

	// Hides the primary animation (if any) and empties the secondary list, keeping its capacity.
	void ClearAnimations() {
		if (_currentAnimation)
			TGAnimation::HideAnimation(_currentAnimation, this);
		_currentAnimation = nullptr;
		_animations.clear();
	}
	virtual bool IsMovingObject() const {
		return _currentAnimation && _currentAnimation->IsMoveAnimation();
	}
	wxRect GetBoundingRect() const {
		return _boundingRect;
	}

	// Clamps target to [0,100], snapshots the current alpha as the fade's "from" value, and either arms a
	// gradual fade (duration != 0, applied frame-by-frame via UpdateAlpha()) or.
	void SetDestAlpha(int targetPercent, int durationMs) {
		int clamped = MAX(MIN(targetPercent, 100), 0);
		_alphaDurationMs = durationMs;
		_alphaFrom = _alpha;
		_alphaTarget = static_cast<float>(clamped) / 100.0f;
		if (durationMs == 0 && _alphaFrom != _alphaTarget) {
			_alpha = _alphaTarget;
			SetAlpha();
		}
		_timer.SetTime();
	}
	// The per-frame fade step - lerps from _alphaFrom to _alphaTarget over _alphaDurationMs, clamping to the
	// target once elapsed time catches up.
	void UpdateAlpha() {
		if (_alphaTarget == _alpha)
			return;
		long elapsed = _timer.GetTime();
		_alpha = (elapsed >= _alphaDurationMs || _alphaDurationMs == 0)
		         ? _alphaTarget
		         : _alphaFrom + (_alphaTarget - _alphaFrom) * (static_cast<float>(elapsed) /
		             static_cast<float>(_alphaDurationMs));
		SetAlpha();
	}
	float GetAlpha() const {
		return _alpha;
	}

	virtual void SetText(TGText *text);

	// Like ClearAnimations(), but hides every secondary animation too rather than just discarding them.
	void RemoveAnimations() {
		if (_currentAnimation)
			TGAnimation::HideAnimation(_currentAnimation, this);
		_currentAnimation = nullptr;
		for (TGAnimation *anim : _animations)
			TGAnimation::HideAnimation(anim, static_cast<TManagedObject *>(nullptr));
		_animations.clear();
	}

	void SetLifetime(int lifetime) {
		_lifetime = lifetime;
	}
	int GetLifetime() const {
		return _lifetime;
	}
	// Floored at 0.
	void DecreaseLifetime() {
		_lifetime = MAX(_lifetime - 1, 0);
	}

	// Rebuilds the hit-test polygon from a raw point list and refreshes the cached bounding rect from it; logs
	// (not byte-exact, see CreatePolygonsFromPointList's own comment) when the point list couldn't be turned
	// into a polygon.
	void SetPolygon(Std::vector<wxPoint> &points) {
		bool ok = CreatePolygonsFromPointList(points, _polygons);
		if (!ok && wxLog::loglevel > 0)
			wxLog::logexpanded("Invalid polygon for object '%s' (id %d)", _objRef.GetNameWithParents(3).mb_str().c_str(),
			                   PackVisId(_objRef.GetId()));
		_boundingRect = GetBoundingBox(_polygons);
	}

	// An animation whose own data object matches this object's "0xAB" link becomes the primary animation (hiding
	// whatever was primary before, if different); anything else is added to the secondary list instead (without
	// duplicating an entry already present).
	virtual void SetAnimation(TGAnimation *animation) {
		if (!animation)
			return;
		if (_objRef.GetLink(kObjectAnimation) == animation->GetDataObject()) {
			if (_currentAnimation && _currentAnimation != animation)
				TGAnimation::HideAnimation(_currentAnimation, this);
			_currentAnimation = animation;
			return;
		}
		if (Common::find(_animations.begin(), _animations.end(), animation) == _animations.end())
			_animations.push_back(animation);
	}

	// Asks the "renderObject" hook of the scripts first (see Draw() in t_managed_object.cpp), then updates the
	// fade and draws the primary animation (or DrawMixed() with the secondary list, for a bones animation) or
	// the picture, then the text, if any.
	virtual void Draw();

protected:
	TVisObjRef _objRef;

	bool _bypassReachCheck = false;
	bool _skipFinalPostExecution = false;
	bool _hasActionTypeFallback = true;

	wxRect _boundingRect;
	bool _active = true;
	wxPoint _position;
	int _center = -1;
	TPictureIO *_picture = nullptr;
	TGAnimation *_currentAnimation = nullptr;

	unsigned int _color = 0xFFFFFFFF;
	int _lifetime = 0;
	Std::vector<TGAnimation *> _animations;
	TGText *_text = nullptr;
	float _alpha = 1.0f;
	float _alphaFrom = 0.0f;
	float _alphaTarget = 1.0f;
	int _alphaDurationMs = 0;
	TTimer _timer;
	TPolygonList _polygons;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MANAGED_T_MANAGED_OBJECT_H
