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

#include "krondor/src/audio/res/audresin.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/audio/chan/audsetin.h"
#include "krondor/src/audio/chan/sfxchan.h"
#include "krondor/src/audio/driver/midi.h"

namespace Krondor {
namespace Src {

int audio_set_intensity(int id, int intensity) {
	AudioTrackHandle far *track;

	intensity = intensity > 0x3f ? 0x3f : intensity;
	intensity = intensity < 0 ? 0 : intensity;

	if ((track = sfxchan_apply_to_channels(id)) != 0) {
		while (track != 0) {
			midi_track_apply_intensity(track->pHeader, g_abIntensityCurve[intensity]);
			track = sfxchan_apply_to_channels(-3);
		}
		return 1;
	}
	return 0;
}

} // namespace Src
} // namespace Krondor
