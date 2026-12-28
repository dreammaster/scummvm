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

#ifndef VISIONNAIRE_VSPLAYER_CONTROL_GAME_CONTROLLER_H
#define VISIONNAIRE_VSPLAYER_CONTROL_GAME_CONTROLLER_H

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

/** The sticks of a game controller. The controllers themselves are the backend's, which has no haptic effects. */
class TGameController {
public:
	/** A stick moves the mouse: sets movex and movey. */
	static void ControllerAxisMouseMove(wxPoint pos, int threshold, int scaleAdjust);

	/** A stick moves the character: sets charmovex and charmovey, and stopped_char when it is back in the middle. */
	static void ControllerAxisCharacterMove(wxPoint pos, int threshold);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_CONTROL_GAME_CONTROLLER_H
