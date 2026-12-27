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

#ifndef VISIONNAIRE_VSPLAYER_CONTROL_TH_GAME_CONTROL_H
#define VISIONNAIRE_VSPLAYER_CONTROL_TH_GAME_CONTROL_H

#include "visionnaire/datastruct/event_handler.h"
#include "visionnaire/vsplayer/control/game_control.h"

namespace Visionnaire {

class THGameControl : public TGameControl, public TEventHandlerInterface {
public:
	THGameControl();
	~THGameControl() override;

	/** Registers for the changes of the game object's fields. Does nothing while
	 *  there is no game. */
	void RegisterEventHandler();

	void OnEvent(TEventEnum event, int field, TVisionaireObject *object) override;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_CONTROL_TH_GAME_CONTROL_H
