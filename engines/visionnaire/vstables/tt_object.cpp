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

#include "visionnaire/vstables/records.h"

#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

// The sort function of the scene's objects - by their order (despite the name).
bool TTObject::cmpY(const TVisionaireObject *a, const TVisionaireObject *b) {
	return a->GetOrder() < b->GetOrder();
}

wxString TTObject::GetLanguageName() const {
	if (IsEmpty())
		return wxString();

	TTText name(GetLink(kObjectName));
	wxString text = name.GetTextString();

	if (text.IsEmpty())
		text = wxString(GetName());

	return text;
}

} // End of namespace Visionnaire
