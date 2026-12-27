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

#include "visionnaire/vsplayer/handlers/th_text.h"

#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

THText::THText(const TVisObjRef &active, const TVisObjRef &object, TGCharacter *character, const TVisObjRef &text,
               TextAlignmentEnum alignment, const TVisObjRef &font, const wxPoint &pos, bool background, bool speech)
	: TGText(active, object, character, text, alignment, font, pos, background, speech) {
	_active.RegisterEventHandler(this, TEventEnum::kChanged);
}

THText::THText(const TVisObjRef &active, const TVisObjRef &object) : TGText(active, object) {
	_active.RegisterEventHandler(this, TEventEnum::kChanged);
}

THText::~THText() {
	_active.UnRegisterEventHandler(this);
}

void THText::OnEvent(TEventEnum /*event*/, int field, TVisionaireObject * /*object*/) {
	if (field == kTextPosition)
		_positionSet = true;
}

} // End of namespace Visionnaire
