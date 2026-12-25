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
#include "krondor/src/audio/music/musstop.h"
#include "krondor/src/audio/driver/midi.h"
#include "krondor/src/audio/music/sndladv.h"

namespace Krondor {
namespace Src {

void music_handle_stop(AudioTrackHandle far *pRecord, int n) {

	if ((pRecord = sound_list_advance_n(pRecord, n)) != 0) {
		midi_active_release_thunk(pRecord);
	}
}

} // namespace Src
} // namespace Krondor
