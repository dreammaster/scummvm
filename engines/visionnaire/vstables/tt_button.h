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

#ifndef VISIONNAIRE_VSTABLES_TT_BUTTON_H
#define VISIONNAIRE_VSTABLES_TT_BUTTON_H

#include "visionnaire/datastruct/type_grp.h"

#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

class TTButton : public TVisObjRef {
public:
	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);

	TTButton() = default;
	explicit TTButton(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	// This button's parent object's own "standard command" link (field 0x12A) points back at this button itself.
	bool IsStandardCommand() const {
		return GetParent().GetLink(kInterfaceStandardCommand) == *this;
	}
	// Its own "type" field (0x129) is one of two specific values - real meaning of 3/6 not resolved.
	bool IsCommand() const {
		int type = GetInt(kButtonType);
		return type == 6 || type == 3;
	}
	// The button's condition (true if it has none) differs from its "negate" flag.
	bool IsActive() const;
	// The text of the button's name / conjunction in the current language (empty without one).
	wxString GetLanguageName() const;
	wxString GetLanguageConjunctionName() const;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSTABLES_TT_BUTTON_H
