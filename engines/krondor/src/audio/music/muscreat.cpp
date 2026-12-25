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
#include "krondor/src/audio/music/muscreat.h"
#include "krondor/src/audio/res/pool.h"
#include "krondor/src/audio/res/pascrec.h"

namespace Krondor {
namespace Src {

AudioTrackHandle far *music_handle_create(unsigned char far *track_data) {
	AudioTrackHandle far *handle;

	if ((handle = (AudioTrackHandle far *)pool_acquire_buffer(sizeof(AudioTrackHandle), 2)) != 0) {

		handle->pScript = track_data;
		handle->pPosition = advance_pascal_record(track_data);
		handle->pSubBuffer = (unsigned char far *)&handle->pPosition;
		handle->bVolume = 0x7f;
		handle->pNext = 0;

		return handle;
	}

	return 0;
}

} // namespace Src
} // namespace Krondor
