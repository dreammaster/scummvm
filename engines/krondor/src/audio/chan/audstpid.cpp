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
#include "krondor/src/audio/chan/audstpid.h"
#include "krondor/src/audio/chan/sfxchan.h"
#include "krondor/src/audio/driver/midi.h"

namespace Krondor {
namespace Src {

int audio_stop_sfx_all_with_id(int sfx_id) {
	AudioTrackHandle far *ptr;

	if ((ptr = sfxchan_apply_to_channels(sfx_id)) != 0) {
		while (ptr != 0) {
			midi_event_callback_thunk_0a8b((void far *)ptr, 0);
			ptr = sfxchan_apply_to_channels(-3);
		}
		return 1;
	}
	return 0;
}

} // namespace Src
} // namespace Krondor
