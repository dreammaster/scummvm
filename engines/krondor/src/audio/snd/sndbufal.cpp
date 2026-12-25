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
#include "krondor/src/audio/sfx/sfxplay.h"
#include "krondor/src/audio/snd/sndbufal.h"
#include "krondor/src/audio/res/pool.h"
#include "krondor/src/audio/snd/sndbuffr.h"

namespace Krondor {
namespace Src {

int audio_buffers_alloc_all(void) {
	AudioTrackHandle far *buf;
	int i;

	if (g_apSfxSlotPool[0] == 0) {
		for (i = 0; i < 7; i++) {
			if ((g_apSfxSlotPool[i] = (AudioTrackHandle far *)pool_acquire_buffer(
					 sizeof(AudioTrackHandle), 2)) == 0) {
				audio_buffers_release_all();
				return 0;
			}
			buf = g_apSfxSlotPool[i];
			buf->bActive = 0xff;
			buf->pSubBuffer = (unsigned char far *)&buf->pPosition;
		}
		return 1;
	}
	return 0;
}

} // namespace Src
} // namespace Krondor
