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

#ifndef VISIONNAIRE_VSPLAYER_HANDLERS_TH_ITEM_H
#define VISIONNAIRE_VSPLAYER_HANDLERS_TH_ITEM_H

#include "visionnaire/datastruct/event_handler.h"
#include "visionnaire/vsplayer/tg_item.h"

namespace Visionnaire {

class THItem : public TGItem, public TEventHandlerInterface {
public:
	THItem(const TVisObjRef &ref, bool animated);
	~THItem() override;

	/** A change of a field of the item. */
	void OnEvent(TEventEnum event, int field, TVisionaireObject *object) override;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_HANDLERS_TH_ITEM_H
