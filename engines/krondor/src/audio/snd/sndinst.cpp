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
#include "krondor/src/audio/snd/sndinst.h"
#include "krondor/src/sys/farthunk.h"
#include "krondor/src/audio/driver/musdisp.h"
#include "krondor/src/stream/resload/relbuf.h"
#include "krondor/src/stream/bufload/loadchnk.h"
#include "krondor/src/audio/driver/midi.h"
#include "krondor/src/audio/res/audresin.h"
#include "krondor/src/audio/driver/snddrv.h"

namespace Krondor {
namespace Src {

int sndinst_drivers(int sfx_driver, int music_driver, unsigned int p3, char *fileName) {
	int failed;

	failed = 0;

	if (music_driver != -2) {
		my_strcpy(g_szSsmTag + 4, g_apMusicDriverTags[music_driver]);
		if ((g_pMusicDriver = bak_load_chunk(fileName, g_szSsmTag, 0)) != (void far *)0) {
			g_bMusicDriverInstalled = 1;
			snddrv_patch_farptr((unsigned)g_pMusicDriver, ((unsigned *)&g_pMusicDriver)[1]);
			if (audio_driver_disp_seg1000_alt(p3, 1) == 0) {
				g_bMusicDriverInstalled = 0;
				audio_driver_disp_seg1000_far();
				release_buffer(g_pMusicDriver, 1);
				g_pMusicDriver = (void far *)0;
				failed = 1;
			}
		} else {
			failed = 1;
		}
	}

	if (sfx_driver != -2) {
		my_strcpy(g_szSsmTag + 4, g_apSfxDriverTags[sfx_driver]);
		if ((g_pSfxDriver = bak_load_chunk(fileName, g_szSsmTag, 0)) != (void far *)0) {
			g_nSfxResourceId = midi_driver_install_dispatch(
				(unsigned)g_pSfxDriver, (unsigned)((unsigned long)g_pSfxDriver >> 16));
			if (audio_resource_install_by_id(fileName, (int *)&g_nSfxResourceId, 0) == 0) {
				release_buffer(g_pSfxDriver, 1);
				g_pSfxDriver = (void far *)0;
				failed = 1;
			}
		} else {
			failed = 1;
		}
		sfx_driver = (sfx_driver == SNDDRV_NONE) ? SNDDRV_M32 : sfx_driver;
	}

	g_nSfxDriverMode = sfx_driver;
	return !failed;
}

} // namespace Src
} // namespace Krondor
