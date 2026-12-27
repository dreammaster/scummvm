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

#include "visionnaire/vsplayer/managed/tm_object.h"

#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/objectManaged.cpp";

// The sprite of the object's sprite record is shown at its own position moved by the object's offset; an object
// starts inactive.
TMObject::TMObject(const TVisObjRef &ref, bool animated) : TManagedObject(ref) {
	TVisObjRef spriteRecord = _objRef.GetLink(kObjectSprite);

	_sprite.Set(spriteRecord.GetSprite(kSpriteSprite));
	_spritePosition = _sprite.GetPosition();
	_sprite.SetPosition(_spritePosition + *_objRef.GetPoint(kObjectOffset), -1.0f);

	_picture = &_sprite;
	_active = false;
	_currentAnimation = nullptr;
	_animated = animated || spriteRecord.IsEmpty();

	int visibility = std::max(std::min(_objRef.GetInt(kObjectVisibility), 100), 0);

	_alpha = (float)visibility / 100.0f;
	SetDestAlpha(_objRef.GetInt(kObjectDestVisibility), _objRef.GetInt(kObjectTimeToDestVisibility));
}

void TMObject::SetAlpha() {
	_objRef.SetValue(kObjectVisibility, (int)(100.0f * _alpha), TSendEventEnum::kNoEvent);
}

void TMObject::GetActionList(TVList &actions) const {
	_objRef.GetList(kObjectActions, actions);
}

wxString TMObject::GetLanguageName() const {
	TTText name(_objRef.GetLink(kObjectName));

	return name.GetTextString();
}

void TMObject::SetActive(bool active) {
	if (_active == active)
		return;

	if (!active) {
		if (_currentAnimation)
			TGAnimation::HideAnimation(_currentAnimation, this);

		_sprite.RemoveSprite();
		_currentAnimation = nullptr;
		_active = active;
		return;
	}

	x_assert(_currentAnimation == nullptr, "m_pAnimationLink == NULL", kSourceFile, 0x47);

	if (_currentAnimation)
		TGAnimation::HideAnimation(_currentAnimation, this);

	_currentAnimation = nullptr;

	// the animation the object shows is the one of its list that its data names
	TVisObjRef animation = _objRef.GetLink(kObjectAnimation);

	if (_animated && !animation.IsEmpty()) {
		TVList animations;

		_objRef.GetLinks(kObjectAnimations, TypeOrder::kValue0, animations);

		for (TVisionaireObject *item : animations) {
			if (animation == *item) {
				_currentAnimation = TGAnimation::StartAnimation(animation, this, false, 100.0f, -1);
				break;
			}
		}
	}

	_active = active;
}

} // End of namespace Visionnaire
