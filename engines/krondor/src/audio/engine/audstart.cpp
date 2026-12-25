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
#include "krondor/src/audio/engine/audstart.h"
#include "krondor/src/audio/music/muscreat.h"
#include "krondor/src/audio/sfx/sfxfind.h"
#include "krondor/src/audio/engine/auddrvst.h"
#include "krondor/src/audio/music/musstart.h"
#include "krondor/src/audio/sfx/sfxplay.h"

namespace Krondor {
namespace Src {

int audio_start_by_id(int id) {
	AudioListNode far *node;
	AudioListNode far *other;
	int loop_flag;

	node = g_pActiveAudioListHead;
	while (node != 0 && node->wId != id)
		node = node->pNext;

	if (node == 0) {
		return 0;
	}

	if ((node->wFlags & 0x10) != 0 || node->pData == 0 || node->pHandle != 0) {
		return 1;
	}

	if ((node->wFlags & 1) != 0) {

		for (other = g_pActiveAudioListHead; other != 0; other = other->pNext) {
			if ((other->wFlags & 1) != 0 && other->pHandle != 0 && other->wId != id) {
				audio_driver_stop(other->wId);
			}
		}

		if (g_nAudioFilterMode == 0 || g_nAudioFilterMode == -1) {

			node->wFlags |= 0x10;
			return 1;
		}

		if ((node->pHandle = music_handle_create(node->pData)) != 0) {

			node->pHandle->bLoop = (node->wFlags & 2) != 0;
			node->pHandle->bPriority = node->bPriority;

			if (music_handle_start(node->pHandle, 0, 0x7f) != 0) {
				return 1;
			}
		}
	} else {
		if (sfx_find_active(node->pData) == 0) {
			if (g_nAudioFilterMode == 0 || g_nAudioFilterMode == -2) {

				if ((node->wFlags & 2) != 0) {
					node->wFlags |= 0x10;
					return 1;
				}
				return 1;
			}

			loop_flag = (node->wFlags & 2) != 0;
			sfx_play_in_slot(node->pData, 0x7f, loop_flag);
			return 1;
		}
		return 1;
	}
	return 0;
}

} // namespace Src
} // namespace Krondor
