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

#ifndef VISIONNAIRE_VSPLAYER_MANAGED_TM_CHARACTER_H
#define VISIONNAIRE_VSPLAYER_MANAGED_TM_CHARACTER_H

#include "visionnaire/vsplayer/managed/t_managed_object.h"

namespace Visionnaire {

class TMCharacter : public TManagedObject {
public:
	explicit TMCharacter(const TVisObjRef &ref);

	/** The object's own centre (the base's own field). */
	int GetCenter() const override;
	/** The list of the character's actions (kCharacterActions). */
	void GetActionList(TVList &actions) const override;
	/** The character's direction (kCharacterDirection). */
	int GetDirection() const override;
	/** The character's name in the current language. */
	wxString GetLanguageName() const override;

	/** Takes the animation to show (hiding the one shown before, if another). */
	void SetAnimation(TGAnimation *animation) override;

	/** Whether the point is on an opaque pixel of the character's sprite. */
	bool IsInside(const wxPoint &position) const override;
	/** The same, but only when the object detecting it (the character in `info`) is not this
	 *  character and detects characters at all. */
	bool IsInside(const wxPoint &position, const TGDetectInfo &info) const override;

	/** The rectangle the character's sprite is shown in. */
	virtual wxRect GetCurrentSpriteRect() const = 0;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MANAGED_TM_CHARACTER_H
