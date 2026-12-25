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
#include "krondor/src/audio/engine/audstop.h"
#include "krondor/src/stream/resload/relbuf.h"
#include "krondor/src/audio/sfx/sfxstpal.h"
#include "krondor/src/audio/engine/auddrvst.h"

namespace Krondor {
namespace Src {

int audio_stop(int what) {
	AudioListNode far *prev;
	AudioListNode far *cur;
	AudioListNode sentinel;
	int result;

	result = 0;

	prev = &sentinel;

	cur = g_pActiveAudioListHead;

	if ((what == 0) || (what == -2)) {
		sfx_stop_all();
	}

	while (cur != 0) {

		if ((what == 0) || (cur->wId == what) || (what == -1 && (cur->wFlags & 1) != 0) ||
			(what == -2 && (cur->wFlags & 1) == 0)) {

			result = 1;
			audio_driver_stop(cur->wId);

			if (cur == g_pActiveAudioListHead) {
				g_pActiveAudioListHead = cur->pNext;
			}

			prev->pNext = cur->pNext;

			if ((cur->wFlags & 1) != 0) {
				release_buffer(cur->pData, 4);
			} else {
				release_buffer(cur->pData, 7);
			}

			release_buffer(cur, 3);

			if (result != 0 && what > 0) {
				return result;
			}
		} else {
			prev = cur;
		}

		cur = prev->pNext;
	}

	return result;
}

} // namespace Src
} // namespace Krondor
