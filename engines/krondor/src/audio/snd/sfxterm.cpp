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
#include "krondor/src/audio/snd/sfxterm.h"
#include "krondor/src/stream/resload/relbuf.h"
#include "krondor/src/input/timer.h"
#include "krondor/src/stream/resload/iffread.h"
#include "krondor/src/audio/snd/sndbuffr.h"
#include "krondor/src/audio/engine/audstop.h"
#include "krondor/src/audio/snd/sndstop.h"

namespace Krondor {
namespace Src {

void sfx_subsystem_teardown(void) {
	if (g_pSfxDriver != 0 || g_pMusicDriver != 0) {
		audio_stop(0);
		if (g_pMusicChunkBuf != 0) {
			release_buffer(g_pMusicChunkBuf, 10);
		}
		if (g_music_archive != 0 && g_music_archive_owned != 0) {
			cached_file_close(g_music_archive);
		}
		if (g_nSfxSampleSlot != 0) {
			registry_slot_free(g_nSfxSampleSlot);
			g_nSfxSampleSlot = 0;
		}
		if (g_nSfxWorkSlot != 0) {
			registry_slot_free(g_nSfxWorkSlot);
			g_nSfxWorkSlot = 0;
		}
		if (g_bAudioTimerInstalled != 0) {
			timer_restore_default();
			g_bAudioTimerInstalled = 0;
		}
		audio_buffers_release_all();
		audioteardown_rel_strm_bufs();
	}
}

} // namespace Src
} // namespace Krondor
