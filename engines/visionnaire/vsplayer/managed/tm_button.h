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

#ifndef VISIONNAIRE_VSPLAYER_MANAGED_TM_BUTTON_H
#define VISIONNAIRE_VSPLAYER_MANAGED_TM_BUTTON_H

#include "visionnaire/graphicslib/picture.h"
#include "visionnaire/vsplayer/managed/t_managed_object.h"

namespace Visionnaire {

class TMButton : public TManagedObject {
public:
	explicit TMButton(const TVisObjRef &ref);
	~TMButton() override = default;

	/** Chooses which of the two pictures is the one shown. */
	void SetActiveSprite(bool active) override;
	/** Lets go of both pictures and of the animation. */
	void RemoveSprites() override;
	/** Activating starts the button's animation; deactivating hides it and the pictures. */
	void SetActive(bool active) override;
	/** The list of the button's actions (kButtonActions). */
	void GetActionList(TVList &actions) const override;
	/** The animation shown is the one the button's data names; other animations go to the
	 *  list of the ones shown besides it. */
	void SetAnimation(TGAnimation *animation) override;

	/** Shows the button's animation again (when the button is active and has one that is
	 *  not shown yet). */
	void StartAnimation();

protected:
	TPictureIO _activePicture;
	TPictureIO _inactivePicture;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_MANAGED_TM_BUTTON_H
