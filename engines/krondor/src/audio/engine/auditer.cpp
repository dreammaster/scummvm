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
#include "krondor/src/audio/engine/auditer.h"

namespace Krondor {
namespace Src {

short g_nAudioIterFilter;
AudioListNode far *g_pAudioIterCursor;

AudioListNode far *audio_iter(int filter) {
	unsigned int match;
	unsigned int mask;

	match = 0;
	mask = 1;
	if (filter != -3) {
		g_nAudioIterFilter = filter;
		g_pAudioIterCursor = g_pActiveAudioListHead;
	} else {
		if (g_pAudioIterCursor != 0)
			g_pAudioIterCursor = g_pAudioIterCursor->pNext;
	}

	switch (g_nAudioIterFilter) {
	case 0:
		mask = 0;

	case -2:
		match = 1;

	case -1:
		while (g_pAudioIterCursor != 0) {
			if ((g_pAudioIterCursor->wFlags & mask) ^ match)
				return g_pAudioIterCursor;
			g_pAudioIterCursor = g_pAudioIterCursor->pNext;
		}
		break;
	default:
		if (g_pAudioIterCursor != 0 && filter != -3) {
			while (g_pAudioIterCursor != 0 && g_pAudioIterCursor->wId != filter)
				g_pAudioIterCursor = g_pAudioIterCursor->pNext;
		} else {
			g_pAudioIterCursor = 0;
		}
		break;
	}
	return g_pAudioIterCursor;
}

} // namespace Src
} // namespace Krondor
