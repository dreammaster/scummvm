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

#ifndef VISIONNAIRE_VSPLAYER_MANAGED_TM_OBJECT_H
#define VISIONNAIRE_VSPLAYER_MANAGED_TM_OBJECT_H

#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/vsplayer/managed/t_managed_object.h"

namespace Visionnaire {

class TMObject : public TManagedObject {
public:
	/** `animated`: the object is shown by its animation also when it has a sprite (an object
	 *  without a sprite is always). */
	TMObject(const TVisObjRef &ref, bool animated);
	~TMObject() override = default;

	/** The object's visibility, in percent, is saved to its data. */
	void SetAlpha() override;
	/** The list of the object's actions (kObjectActions). */
	void GetActionList(TVList &actions) const override;
	/** The object's name in the current language. */
	wxString GetLanguageName() const override;
	/** Activating starts the object's animation (when it is shown by one); deactivating hides
	 *  the animation and the sprite. */
	void SetActive(bool active) override;

protected:
	TPictureIO _sprite;
	bool _animated;
	wxPoint _spritePosition;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MANAGED_TM_OBJECT_H
