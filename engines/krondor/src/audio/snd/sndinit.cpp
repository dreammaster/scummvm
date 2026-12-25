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
#include "krondor/src/audio/snd/sndinit.h"
#include "krondor/src/audio/driver/musdisp.h"
#include "krondor/src/input/timer.h"
#include "krondor/src/audio/snd/sndbufal.h"
#include "krondor/src/audio/driver/midi.h"
#include "krondor/src/audio/snd/sndinst.h"
#include "krondor/src/audio/res/audresin.h"

namespace Krondor {
namespace Src {

int audio_driver_init(int driver_id, int music_driver, unsigned int p3, char *fileName) {
	int install;

	install = 1;

	if (g_pSfxDriver != 0 || g_pMusicDriver != 0)
		return 1;

	if (driver_id == -1) {
		driver_id = SNDDRV_ADL;
		install = 0;
	}

	if (sndinst_drivers(driver_id, music_driver, p3, fileName) != 0) {
		if (install && !g_timer_installed) {
			timer_install(0xd);
			g_bAudioTimerInstalled = 1;
		}
		if (install) {
			if ((g_nSfxSampleSlot = registry_slot_alloc(midi_task_scheduler_tick, 4)) != 0)
				goto LAB_0087;
		}
		if (!install) {
		LAB_0087:
			if (install && g_pMusicDriver != 0) {
				g_nSfxWorkSlot = registry_slot_alloc(audio_music_tick, 2);
			}
			audio_buffers_alloc_all();
			return 1;
		}
	}
	return 0;
}

} // namespace Src
} // namespace Krondor
