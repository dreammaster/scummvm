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
#include "krondor/src/audio/engine/audstpnd.h"
#include "krondor/src/audio/engine/auditer.h"
#include "krondor/src/audio/engine/audstart.h"

namespace Krondor {
namespace Src {

int audio_start_pending(int filter) {
	AudioListNode far *node;

	if (filter > 0) {
		return 0;
	}

	if (filter == 0 || filter == g_nAudioFilterMode) {
		g_nAudioFilterMode = -4;
	} else if (g_nAudioFilterMode == 0) {
		if (filter == -1) {
			g_nAudioFilterMode = -2;
		} else {
			g_nAudioFilterMode = -1;
		}
	}

	node = audio_iter(filter);
	while (node != 0) {
		if ((node->wFlags & 0x10) != 0) {
			node->wFlags &= ~0x10;
			audio_start_by_id(node->wId);
		}
		node = audio_iter(-3);
	}
	return 1;
}

} // namespace Src
} // namespace Krondor
