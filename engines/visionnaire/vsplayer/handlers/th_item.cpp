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

#include "visionnaire/vsplayer/handlers/th_item.h"

#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

THItem::THItem(const TVisObjRef &ref, bool animated) : TGItem(ref, animated) {
	if (!_objRef.IsEmpty())
		_objRef.RegisterEventHandler(this, TEventEnum::kChanged);
}

THItem::~THItem() {
	if (!_objRef.IsEmpty())
		_objRef.UnRegisterEventHandler(this);
}

void THItem::OnEvent(TEventEnum /*event*/, int field, TVisionaireObject * /*object*/) {
	switch (field) {
	case kObjectScale:
		// (one scale for both directions)
		_objRef.SetValue(kObjectScaleX, _objRef.GetFloat(kObjectScale), TSendEventEnum::kSendEvent);
		_objRef.SetValue(kObjectScaleY, _objRef.GetFloat(kObjectScale), TSendEventEnum::kSendEvent);
		break;
	case kObjectScaleX:
		_sprite.SetScaleX(_objRef.GetFloat(kObjectScaleX));
		break;
	case kObjectScaleY:
		_sprite.SetScaleY(_objRef.GetFloat(kObjectScaleY));
		break;
	case kObjectVisibility: {
		// the visibility is shown at once (a fade that was going on ends); it is kept
		// between 0 and 100, also in the data
		int visibility = _objRef.GetInt(kObjectVisibility);

		if (visibility < 0) {
			visibility = 0;
			_objRef.SetValue(kObjectVisibility, 0, TSendEventEnum::kNoEvent);
		} else if (visibility > 100) {
			visibility = 100;
			_objRef.SetValue(kObjectVisibility, 100, TSendEventEnum::kNoEvent);
		}

		_alpha = (float)visibility / 100.0f;
		_alphaTarget = _alpha;
		break;
	}
	case kObjectDestVisibility:
		SetDestAlpha(_objRef.GetInt(kObjectDestVisibility), _objRef.GetInt(kObjectTimeToDestVisibility));
		break;
	default:
		break;
	}
}

} // End of namespace Visionnaire
