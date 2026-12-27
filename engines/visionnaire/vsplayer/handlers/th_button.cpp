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

#include "visionnaire/vsplayer/handlers/th_button.h"

#include "visionnaire/vsplayer/tg_interface.h"
#include "visionnaire/vsplayer/handlers/condition_listener.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

THButton::THButton(const TVisObjRef &ref, TGInterface *owner) : TMButton(ref), _owner(owner) {
	if (!_objRef.IsEmpty())
		_objRef.RegisterEventHandler(this, TEventEnum::kChanged);

	// (5.3: the condition and the variable the button is compared with, BasicEntity::RegisterCondVal)
	RegisterConditionAndValue(this, _objRef, kButtonCondition, kButtonValue, _conditions);
}

THButton::~THButton() {
	if (!_objRef.IsEmpty())
		_objRef.UnRegisterEventHandler(this);

	UnRegisterConditions();
}

// See condition_listener.h.
void THButton::RegisterConditions(TVisObjRef &condition, TVList &path) {
	RegisterConditionHandlers(this, condition, path, _conditions);
}

void THButton::UnRegisterConditions() {
	UnRegisterConditionHandlers(this, _conditions);
}

void THButton::OnEvent(TEventEnum /*event*/, int field, TVisionaireObject * /*object*/) {
	TPictureIO *pictures[2] = {&_activePicture, &_inactivePicture};

	switch (field) {
	case kButtonShaderSet:
		for (TPictureIO *picture : pictures)
			picture->SetShader(_objRef.GetInt(kButtonShaderSet));
		break;
	case kButtonRotation:
		for (TPictureIO *picture : pictures)
			picture->SetRotation(_objRef.GetFloat(kButtonRotation));
		break;
	case kButtonRotationCenter:
		for (TPictureIO *picture : pictures)
			picture->SetRotationCenter(*_objRef.GetPoint(kButtonRotationCenter));
		// (the original goes on to read the matrix id too)
		for (TPictureIO *picture : pictures)
			picture->SetMatrixId(_objRef.GetInt(kButtonMatrixId));
		break;
	case kButtonMatrixId:
		for (TPictureIO *picture : pictures)
			picture->SetMatrixId(_objRef.GetInt(kButtonMatrixId));
		break;
	case kButtonScale:
		// (one scale for both directions)
		_objRef.SetValue(kButtonScaleX, _objRef.GetFloat(kButtonScale), TSendEventEnum::kSendEvent);
		_objRef.SetValue(kButtonScaleY, _objRef.GetFloat(kButtonScale), TSendEventEnum::kSendEvent);
		break;
	case kButtonScaleX:
		for (TPictureIO *picture : pictures)
			picture->SetScaleX(_objRef.GetFloat(kButtonScaleX));
		break;
	case kButtonScaleY:
		for (TPictureIO *picture : pictures)
			picture->SetScaleY(_objRef.GetFloat(kButtonScaleY));
		break;
	case kValueInt:
	case kConditionValue:
		// the value of a variable of the condition changed: the interface has to show or hide it
		if (_owner)
			_owner->SetObjectsActive(true);
		break;
	case kButtonValue:
	case kButtonCondition:
		// the condition itself was replaced, or the variable it is compared with
		RegisterConditionAndValue(this, _objRef, kButtonCondition, kButtonValue, _conditions);
		break;
	default:
		break;
	}
}

} // End of namespace Visionnaire
