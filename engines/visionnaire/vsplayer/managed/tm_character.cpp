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

#include "visionnaire/vsplayer/managed/tm_character.h"

#include <cstring>

#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vscommon/c_animation.h"
#include "visionnaire/vsplayer/tg_detect_info.h"
#include "visionnaire/vsplayer/tg_scene.h"
#include "visionnaire/vsplayer/animation_game.h"
#include "visionnaire/vsplayer/control/game_control.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vsplayer/characterManaged.cpp";

TMCharacter::TMCharacter(const TVisObjRef &ref) : TManagedObject(ref) {
	_bypassReachCheck = false;
	_skipFinalPostExecution = false;
}

int TMCharacter::GetCenter() const {
	return _position.y;
}

void TMCharacter::GetActionList(TVList &actions) const {
	_objRef.GetList(kCharacterActions, actions);
}

int TMCharacter::GetDirection() const {
	return _objRef.GetInt(kCharacterDirection);
}

wxString TMCharacter::GetLanguageName() const {
	TTText name(_objRef.GetLink(kCharacterName));

	return name.GetTextString();
}

void TMCharacter::SetAnimation(TGAnimation *animation) {
	x_assert(_currentAnimation == nullptr, "m_pAnimationLink == NULL", kSourceFile, 0x32);

	if (_currentAnimation && _currentAnimation != animation)
		TGAnimation::HideAnimation(_currentAnimation, this);
	_currentAnimation = animation;
}

// TGameControl implements everything used from it here, but g_pGameControl is only
// declared as TMasterControl* (app_globals.h) - the same cast the other classes use.
static TGameControl *gameControl() {
	return static_cast<TGameControl *>(g_pGameControl);
}

bool TMCharacter::IsInside(const wxPoint &position, const TGDetectInfo &info) const {
	if (!info.flagB)
		return false;
	if (std::memcmp(info.character.GetId(), _objRef.GetId(), 4) == 0)
		return false;
	return IsInside(position);
}

// A character that is drawn through a matrix (kCharacterMatrixId 1, while invMatrix1 is set) has the point moved
// back through it first, round the scroll position of the scene.
bool TMCharacter::IsInside(const wxPoint &point) const {
	if (!_active)
		return false;

	wxPoint position = point;

	if (hasInverseMatrix() && _objRef.GetInt(kCharacterMatrixId) == 1) {
		position -= gameControl()->GetScene()->GetScrollPos();
		position = transformByInverseMatrix(position);
		position += gameControl()->GetScene()->GetScrollPos();
	}

	wxRect rect = GetCurrentSpriteRect();

	if (!rect.Contains(position))
		return false;

	// the sprite shown: the animation's current one, or the character's own picture
	TPictureIO *sprite = _picture;

	if (_currentAnimation && _currentAnimation->IsSpriteIndexValid())
		sprite = _currentAnimation->GetCurrentSprite();

	// (a character without a sprite, or an empty one, is hit anywhere in its rectangle)
	if (!sprite || sprite->IsEmpty())
		return true;

	// the point in the unscaled sprite, to look at its pixel
	wxPoint delta = position - wxPoint{rect.GetLeft(), rect.GetTop()};
	float scale = sprite->GetSize() / 100.0f;
	wxPoint inSprite = {(int)((float)delta.x / scale), (int)((float)delta.y / scale)};

	return !sprite->IsTransparent(inSprite);
}

} // End of namespace Visionnaire
