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

#include "visionnaire/vsplayer/handlers/th_animation.h"

#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vsplayer/main/app_globals.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

THAnimation::THAnimation(const TVisObjRef &active, const TVisObjRef &animation)
	: TGAnimation(active, animation) {
	_state.RegisterEventHandler(this, TEventEnum::kChanged);
}

THAnimation::~THAnimation() {
	_state.UnRegisterEventHandler(this);
}

void THAnimation::OnEvent(TEventEnum /*event*/, int field, TVisionaireObject * /*object*/) {
	int count = (int)_sprites.size();

	switch (field) {
	case kAnimationActive:
		if (!_state.GetBool(kAnimationActive))
			return;

		if ((g_traceFlags & 1) && wxLog::loglevel > 1)
			wxLog::logexpanded(L"Activating preloaded animation: \"%s\" (Id: %d)", _state.GetName().c_str().c_str(),
			                   PackVisId(_data.GetId()));

		Start(false, 100.0f);
		SetCurrentSprite(false);
		break;

	case kAnimationFirstFrame: {
		int first = _state.GetInt(kAnimationFirstFrame);

		if (first <= 0)
			_state.SetValue(kAnimationFirstFrame, 1, TSendEventEnum::kNoEvent);
		else if (first > count)
			_state.SetValue(kAnimationFirstFrame, count, TSendEventEnum::kNoEvent);
		break;
	}

	case kAnimationLastFrame: {
		int last = _state.GetInt(kAnimationLastFrame);

		if (last > count)
			_state.SetValue(kAnimationLastFrame, count, TSendEventEnum::kNoEvent);
		else if (last <= 0)
			_state.SetValue(kAnimationLastFrame, 1, TSendEventEnum::kNoEvent);
		break;
	}

	default:
		break;
	}
}

} // End of namespace Visionnaire
