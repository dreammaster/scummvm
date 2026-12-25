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

#include "krondor/src/audio/res/audresin.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/audio/sfx/sfxplay.h"
#include "krondor/src/audio/driver/midi.h"
#include "krondor/src/audio/res/pascrec.h"

namespace Krondor {
namespace Src {

AudioTrackHandle far *g_apSfxSlotPool[7];

AudioTrackHandle far *sfx_play_in_slot(unsigned char far *script_data, int sfx_id, unsigned char loop) {
	int i;
	AudioTrackHandle far *h = 0;

	if (script_data != 0) {
		for (i = 0; i < 7; i++) {
			h = g_apSfxSlotPool[i];
			if (h->bActive == 0xff) {
				h->pScript = script_data;
				h->pPosition = advance_pascal_record(script_data);
				if (g_pSfxLoopPriorityTable != 0) {
					h->bLoop = g_pSfxLoopPriorityTable[sfx_id].bLoop;
					h->bPriority = g_pSfxLoopPriorityTable[sfx_id].bPriority;
					h->bVolume = 0x7f;
				} else {
					h->bLoop = loop;
					h->bPriority = 1;
					h->bVolume = (unsigned char)sfx_id;
				}
				midi_track_init_thunk(h, 0);
				return h;
			}
		}
	}
	return 0;
}

} // namespace Src
} // namespace Krondor
