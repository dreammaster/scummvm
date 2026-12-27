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

#ifndef VISIONNAIRE_VSPLAYER_TG_ITEM_H
#define VISIONNAIRE_VSPLAYER_TG_ITEM_H

#include "visionnaire/vsplayer/managed/tm_object.h"

namespace Visionnaire {

class TGItem : public TMObject {
public:
	TGItem(const TVisObjRef &ref, bool animated);
	~TGItem() override = default;

	/** Draws the item centred at its position. */
	void Draw() override;
	/** Passes the event on to the place holder of the interface that has the item. */
	void HandlePreExecution(TGEventInfo &info) override;
	/** A click that no action was run for picks the item up (see the class comment). */
	void HandlePostExecution(TGEventInfo &info, const TGActionInfo &actionInfo) override;

	/** Shows the item's animation again (when the item is active and has one that is not
	 *  shown yet). */
	void StartAnimation();

	/** The position the item is drawn centred on. */
	void SetCenteredPosition(const wxPoint &position) {
		_centeredPosition = position;
	}
	/** The position next to the right edge of the item, as high as its centre (where the
	 *  cursor is put to hold it). */
	wxPoint GetPositionNextToItem() const;

private:
	wxPoint _centeredPosition;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_ITEM_H
