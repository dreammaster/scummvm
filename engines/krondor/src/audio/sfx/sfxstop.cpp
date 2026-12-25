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

#include "krondor/src/audio/sfx/sfxplay.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/audio/sfx/sfxstop.h"
#include "krondor/src/audio/driver/midi.h"

namespace Krondor {
namespace Src {

void sfx_stop_in_slot(unsigned char far *script) {
	int i;
	AudioTrackHandle far *h;

	for (i = 0; i < 7; i++) {
		h = g_apSfxSlotPool[i];
		if (h->pScript == script) {
			midi_active_release_thunk(h);
			h->bActive = 0xff;
			return;
		}
	}
}

} // namespace Src
} // namespace Krondor
