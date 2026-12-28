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

#include "visionnaire/vsplayer/control/game_controller.h"

#include "visionnaire/vsplayer/main/app_globals.h"

namespace Visionnaire {

void TGameController::ControllerAxisMouseMove(wxPoint pos, int threshold, int scaleAdjust) {
	int divisor = threshold - scaleAdjust;
	movex = (ABS(pos.x) > threshold) ? (pos.x / divisor) : 0;
	movey = (ABS(pos.y) > threshold) ? (pos.y / divisor) : 0;
}

void TGameController::ControllerAxisCharacterMove(wxPoint pos, int threshold) {
	int xMagnitude;
	int xRaw;

	if (ABS(pos.x) > threshold) {
		charmovex = pos.x;
		xMagnitude = ABS(pos.x);
		xRaw = pos.x;
	} else {
		int oldX = charmovex;
		int oldY = charmovey;
		charmovex = 0;
		if (oldY == 0 && oldX != 0) {
			stopped_char = 1;
		}
		xMagnitude = 0;
		xRaw = 0;
	}

	if (ABS(pos.y) > threshold) {
		charmovey = pos.y;
		return;
	}

	int oldCharmovey = charmovey;
	charmovey = 0;
	if (xMagnitude + ABS(oldCharmovey) == 0)
		return;
	if (xRaw != 0)
		return;
	stopped_char = 1;
}

} // End of namespace Visionnaire
