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

#include "visionnaire/vsplayer/managed/tm_button.h"

#include "visionnaire/vsplayer/handlers/condition_listener.h"

#include <algorithm>

#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vstables/field_ids.h"
#include "visionnaire/vstables/records.h"

namespace Visionnaire {

// The pictures take the sprites of the two sprite records of the button, with the draw settings of the button
// (rotation, rotation centre, scale, matrix and shader); the button is shown by what its condition says.
TMButton::TMButton(const TVisObjRef &ref) : TManagedObject(ref) {
	std::vector<wxPoint> polygon;

	_objRef.GetPoints(kButtonPolygon, polygon);
	SetPolygon(polygon);

	_bypassReachCheck = true;
	_skipFinalPostExecution = true;
	_hasActionTypeFallback = false;

	_activePicture.Set(_objRef.GetLink(kButtonActiveSprite).GetSprite(kSpriteSprite));
	_inactivePicture.Set(_objRef.GetLink(kButtonInactiveSprite).GetSprite(kSpriteSprite));

	TPictureIO *pictures[2] = {&_inactivePicture, &_activePicture};

	for (TPictureIO *picture : pictures) {
		picture->SetRotation(_objRef.GetFloat(kButtonRotation));
		picture->SetRotationCenter(*_objRef.GetPoint(kButtonRotationCenter));
		picture->SetScaleX(_objRef.GetFloat(kButtonScaleX));
		picture->SetScaleY(_objRef.GetFloat(kButtonScaleY));
		picture->SetMatrixId(_objRef.GetInt(kButtonMatrixId));
		picture->SetShader(_objRef.GetInt(kButtonShaderSet));
	}

	_picture = &_inactivePicture;
	_active = false;

	TMButton::SetActive(IsActiveWithValue(_objRef, kButtonCondition, kButtonConditionNegate, kButtonValue, kButtonValueInt, kButtonValueOperator));
}

void TMButton::SetActiveSprite(bool active) {
	_picture = active ? &_activePicture : &_inactivePicture;
}

void TMButton::RemoveSprites() {
	_activePicture.RemoveSprite();
	_inactivePicture.RemoveSprite();

	if (_currentAnimation)
		TGAnimation::HideAnimation(_currentAnimation, this);

	_currentAnimation = nullptr;
}

void TMButton::SetActive(bool active) {
	if (_active == active)
		return;

	if (active) {
		if (_currentAnimation)
			TGAnimation::HideAnimation(_currentAnimation, this);

		_currentAnimation = nullptr;

		TVisObjRef animation = _objRef.GetLink(kButtonAnimation);

		if (!animation.IsEmpty())
			_currentAnimation = TGAnimation::StartAnimation(animation, this, false, 100.0f, -1);
	} else {
		if (_currentAnimation)
			TGAnimation::HideAnimation(_currentAnimation, this);

		_activePicture.RemoveSprite();
		_inactivePicture.RemoveSprite();
		_currentAnimation = nullptr;
	}

	_active = active;
}

void TMButton::GetActionList(TVList &actions) const {
	_objRef.GetList(kButtonActions, actions);
}

// TManagedObject::SetAnimation() but for the button's own animation field.
void TMButton::SetAnimation(TGAnimation *animation) {
	if (!animation)
		return;

	if (_objRef.GetLink(kButtonAnimation) == animation->GetDataObject()) {
		if (_currentAnimation && _currentAnimation != animation)
			TGAnimation::HideAnimation(_currentAnimation, this);

		_currentAnimation = animation;
		return;
	}

	if (std::find(_animations.begin(), _animations.end(), animation) == _animations.end())
		_animations.push_back(animation);
}

void TMButton::StartAnimation() {
	if (!IsActive())
		return;

	TVisObjRef animation = _objRef.GetLink(kButtonAnimation);

	if (animation.IsEmpty() || _currentAnimation)
		return;

	SetActive(false);
	SetActive(true);
}

} // End of namespace Visionnaire
