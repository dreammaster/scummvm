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
#include "krondor/src/audio/chan/sfxchan.h"
#include "krondor/src/audio/engine/auditer.h"
#include "krondor/src/audio/sfx/sfxfind.h"

namespace Krondor {
namespace Src {

AudioTrackHandle far *sfxchan_apply_to_channels(int channel_or_mode) {
	AudioListNode far *handle;
	AudioTrackHandle far *result;

	handle = audio_iter(channel_or_mode);

	if (channel_or_mode > 0) {
		return sfxchan_handle_channel(handle);
	}

	while (handle != 0) {
		if ((result = sfxchan_handle_channel(handle)) != 0) {
			return result;
		}
		handle = audio_iter(-3);
	}
	return 0;
}

AudioTrackHandle far *sfxchan_handle_channel(AudioListNode far *node) {
	if ((node->wFlags & 1) != 0) {
		return node->pHandle;
	}
	return sfx_find_active(node->pData);
}

} // namespace Src
} // namespace Krondor
