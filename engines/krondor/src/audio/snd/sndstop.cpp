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

#include "krondor/src/include/structs.h"
#include "krondor/src/audio/res/audresin.h"
#include "krondor/src/audio/snd/sndstop.h"
#include "krondor/src/audio/driver/musdisp.h"
#include "krondor/src/stream/resload/relbuf.h"
#include "krondor/src/input/timer.h"
#include "krondor/src/audio/driver/midi.h"

namespace Krondor {
namespace Src {

short g_nSpinWaitTicks;

void audioteardown_rel_strm_bufs(void) {
	if (g_pSfxDriver != 0) {
		midi_init_thunk_0678();
		if (g_nSfxSampleSlot == 0) {
			midi_task_scheduler_tick();
			midi_task_scheduler_tick();
		} else {
			audioteardown_spin_wait_drain();
		}
	}
	if (g_pMusicDriver != 0) {
		audio_driver_disp_seg1000_far();
	}
	if (g_pSfxDriver != 0) {
		release_buffer(g_pSfxDriver, 1);
		g_pSfxDriver = 0;
	}
	if (g_pMusicDriver != 0) {
		release_buffer(g_pMusicDriver, 1);
		g_pMusicDriver = 0;
	}
	return;
}

void audioteardown_spin_wait_drain(void) {
	int slot;

	g_nSpinWaitTicks = 5;
	slot = registry_slot_alloc(audioteardown_drain_sem_dec, 4);
	do {
	} while (g_nSpinWaitTicks > 0);
	registry_slot_free(slot);
	return;
}

void audioteardown_drain_sem_dec(void) {
	--g_nSpinWaitTicks;
}

} // namespace Src
} // namespace Krondor
