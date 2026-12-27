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

#ifndef VISIONNAIRE_VSPLAYER_HANDLERS_TH_ACTION_H
#define VISIONNAIRE_VSPLAYER_HANDLERS_TH_ACTION_H

// The running action the game creates (see TGAction): it also listens to the changes of its record (the handler
// does nothing).

#include "visionnaire/datastruct/event_handler.h"
#include "visionnaire/vsplayer/actions/tg_action.h"

namespace Visionnaire {

class THAction : public TGAction, public TEventHandlerInterface {
public:
	THAction(const TVisObjRef &active, const TVisObjRef &data);
	~THAction() override;

	void OnEvent(TEventEnum event, int field, TVisionaireObject *object) override;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_HANDLERS_TH_ACTION_H
