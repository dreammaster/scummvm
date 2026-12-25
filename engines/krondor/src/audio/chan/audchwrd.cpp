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
#include "krondor/src/audio/chan/audchwrd.h"
#include "krondor/src/audio/chan/sfxchan.h"
#include "krondor/src/audio/driver/midi.h"

namespace Krondor {
namespace Src {

int audio_channel_set_word_bc(int channel, int word_val, int voice_slot) {
	AudioTrackHandle far *handle_fp;

	if ((handle_fp = sfxchan_apply_to_channels(channel)) != 0) {
		midi_track_set_word_bc_far(handle_fp->pHeader, word_val, voice_slot);
		return 1;
	}
	return 0;
}

} // namespace Src
} // namespace Krondor
