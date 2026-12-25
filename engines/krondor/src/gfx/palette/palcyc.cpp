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

#include "krondor/src/game/gmain.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/gfx/palette/palcyc.h"
#include "krondor/src/gfx/driver/paldrv.h"

namespace Krondor {
namespace Src {

void far palette_cycle_eb_toggle(int enable) {
	if (enable != 0) {
		if (g_bPaletteCycleEbActive == 0) {
			palette_cycle_add(0xeb, 5, -1);
			g_bPaletteCycleEbActive = 1;
		}
	} else {
		g_bPaletteCycleEbActive = 0;
		palette_cycle_add(-1, 0, 0);
	}
}

} // namespace Src
} // namespace Krondor
