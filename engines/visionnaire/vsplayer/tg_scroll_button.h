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

#ifndef VISIONNAIRE_VSPLAYER_TG_SCROLL_BUTTON_H
#define VISIONNAIRE_VSPLAYER_TG_SCROLL_BUTTON_H

#include "visionnaire/vsplayer/handlers/th_button.h"

namespace Visionnaire {

class TGScrollButton : public THButton {
public:
	TGScrollButton(const TVisObjRef &ref, TGInterface *owner);

	/** A click moves the scroll position of the interface (then the event goes on as
	 *  usual). */
	void ExecuteEvent(TGEventInfo &info) override;
	/** Does nothing (the scrolling is all that is done for a click). */
	void HandlePostExecution(TGEventInfo &info, const TGActionInfo &actionInfo) override;

private:
	bool _scrollsBack;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_SCROLL_BUTTON_H
