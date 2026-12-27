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

#include "visionnaire/vsplayer/handlers/th_object.h"

#include "visionnaire/vsplayer/handlers/condition_listener.h"

#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"

namespace Visionnaire {

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

THObject::THObject(const TVisObjRef &ref) : TGObject(ref) {
	if (!_objRef.IsEmpty())
		_objRef.RegisterEventHandler(this, TEventEnum::kChanged);

	// (5.3: the condition and the variable the object is compared with, BasicEntity::RegisterCondVal)
	RegisterConditionAndValue(this, _objRef, kObjectCondition, kObjectValue, _conditions);
}

THObject::~THObject() {
	if (!_objRef.IsEmpty())
		_objRef.UnRegisterEventHandler(this);

	UnRegisterConditions();
}

void THObject::UnRegisterConditions() {
	UnRegisterConditionHandlers(this, _conditions);
}

// See condition_listener.h.
void THObject::RegisterConditions(TVisObjRef &condition, TVList &path) {
	RegisterConditionHandlers(this, condition, path, _conditions);
}

void THObject::OnEvent(TEventEnum /*event*/, int field, TVisionaireObject * /*object*/) {
	switch (field) {
	case kObjectDestVisibility:
		SetDestAlpha(_objRef.GetInt(kObjectDestVisibility), _objRef.GetInt(kObjectTimeToDestVisibility));
		break;
	case kObjectVisibility:
		SetDestAlpha(_objRef.GetInt(kObjectVisibility), 0);
		break;
	case kObjectPosition:
		_position = *_objRef.GetPoint(kObjectPosition);
		break;
	case kObjectOffset:
		_sprite.SetPosition(_spritePosition + *_objRef.GetPoint(kObjectOffset), -1.0f);
		break;
	case kObjectScrollFactorX:
	case kObjectScrollFactorY:
		// (a negative factor is set to 0, also in the data)
		_scrollX = _objRef.GetInt(kObjectScrollFactorX);

		if (_scrollX < 0) {
			_scrollX = 0;
			_objRef.SetValue(kObjectScrollFactorX, 0, TSendEventEnum::kNoEvent);
		}

		_scrollY = _objRef.GetInt(kObjectScrollFactorY);

		if (_scrollY < 0) {
			_scrollY = 0;
			_objRef.SetValue(kObjectScrollFactorY, 0, TSendEventEnum::kNoEvent);
		}

		_scrolls = (_scrollX != 100 || _scrollY != 100);
		_scrollX -= 100;
		_scrollY -= 100;
		_sprite.SetParallax(_scrollX, _scrollY);

		if (_currentAnimation)
			_currentAnimation->SetParallax(_scrollX, _scrollY);
		break;
	case kObjectScale:
		// (one scale for both directions)
		_objRef.SetValue(kObjectScaleX, _objRef.GetFloat(kObjectScale), TSendEventEnum::kSendEvent);
		_objRef.SetValue(kObjectScaleY, _objRef.GetFloat(kObjectScale), TSendEventEnum::kSendEvent);
		break;
	case kObjectScaleY:
	case kObjectScaleX:
		_sprite.SetScale(_objRef.GetFloat(kObjectScaleX), _objRef.GetFloat(kObjectScaleY));
		break;
	case kObjectRotationCenter:
		_sprite.SetRotationCenter(*_objRef.GetPoint(kObjectRotationCenter));
		// (the original goes on to read the matrix id too)
		_sprite.SetMatrixId(_objRef.GetInt(kObjectMatrixId));
		break;
	case kObjectMatrixId:
		_sprite.SetMatrixId(_objRef.GetInt(kObjectMatrixId));
		break;
	case kObjectRotation:
		_sprite.SetRotation(_objRef.GetFloat(kObjectRotation));
		break;
	case kValueInt:
	case kConditionValue: {
		// the value of a variable of the condition changed
		SetActive(IsActiveWithValue(_objRef, kObjectCondition, kObjectConditionNegate, kObjectValue, kObjectValueInt, kObjectValueOperator));
		gameControl()->UpdateCurrentObject();
		break;
	}
	case kObjectValue:
	case kObjectCondition:
		// the condition itself was replaced, or the variable it is compared with
		RegisterConditionAndValue(this, _objRef, kObjectCondition, kObjectValue, _conditions);
		break;
	default:
		break;
	}
}

} // End of namespace Visionnaire
