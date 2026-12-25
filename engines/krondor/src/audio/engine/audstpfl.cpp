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
#include "krondor/src/audio/engine/audstpfl.h"
#include "krondor/src/audio/engine/auditer.h"
#include "krondor/src/audio/chan/sfxchan.h"
#include "krondor/src/audio/engine/auddrvst.h"

namespace Krondor {
namespace Src {

int audio_stop_filter(int filter_mode) {
	AudioListNode far *node;
	short prev_mode;

	prev_mode = g_nAudioFilterMode;
	if (filter_mode > 0)
		return 0;
	if (filter_mode != -1) {
		audio_driver_stop(-2);
	}
	if (g_nAudioFilterMode == -4 || filter_mode == 0) {
		g_nAudioFilterMode = filter_mode;
	} else if (filter_mode != g_nAudioFilterMode) {
		g_nAudioFilterMode = 0;
	}
	if (prev_mode != g_nAudioFilterMode && (node = audio_iter(filter_mode)) != 0) {
		while (node != 0) {
			if (sfxchan_handle_channel(node) != 0) {
				audio_driver_stop(node->wId);
				if ((node->wFlags & 1) || (node->wFlags & 2))
					node->wFlags |= 0x10;
			}
			node = audio_iter(-3);
		}
	}
	return 1;
}

} // namespace Src
} // namespace Krondor
