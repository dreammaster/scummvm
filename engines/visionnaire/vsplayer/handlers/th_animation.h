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

#ifndef VISIONNAIRE_VSPLAYER_HANDLERS_TH_ANIMATION_H
#define VISIONNAIRE_VSPLAYER_HANDLERS_TH_ANIMATION_H

#include "visionnaire/datastruct/event_handler.h"
#include "visionnaire/vsplayer/animation_game.h"

namespace Visionnaire {

class THAnimation : public TGAnimation, public TEventHandlerInterface {
public:
	THAnimation(const TVisObjRef &active, const TVisObjRef &animation);
	~THAnimation() override;

	/** A change of one of the state record's fields: setting the animation active
	 *  (which is how a preloaded animation is shown) starts it, and the first/last
	 *  frame are kept within the sprites. */
	void OnEvent(TEventEnum event, int field, TVisionaireObject *object) override;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_HANDLERS_TH_ANIMATION_H
