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
#include "krondor/src/audio/engine/auddrvst.h"
#include "krondor/src/stream/resload/relbuf.h"
#include "krondor/src/audio/engine/auditer.h"
#include "krondor/src/audio/sfx/sfxstpal.h"
#include "krondor/src/audio/music/musstop.h"
#include "krondor/src/audio/sfx/sfxstop.h"

namespace Krondor {
namespace Src {

int audio_driver_stop(int id) {
	AudioListNode far *p;

	switch (id) {
	case -1:
	case 0:

		p = audio_iter(-1);
		while (p != 0) {
			p->wFlags &= 0xffef;
			if (p->pHandle != 0) {
				music_handle_stop(p->pHandle, 0);
				while (p->pHandle->bActive != 0xff)
					;
				release_buffer(p->pHandle, 2);
				p->pHandle = 0;
				p = 0;
			} else {
				p = audio_iter(-3);
			}
		}
		if (id == -1)
			return 1;

	case -2:

		p = audio_iter(-2);
		while (p != 0) {
			p->wFlags &= 0xffef;
			p = audio_iter(-3);
		}
		sfx_stop_all();
		return 1;
	default:

		if ((p = audio_iter(id)) != 0) {
			p->wFlags &= 0xffef;
			if (p->wFlags & 1) {
				if (p->pHandle != 0) {
					music_handle_stop(p->pHandle, 0);
					while (p->pHandle->bActive != 0xff)
						;
					release_buffer(p->pHandle, 2);
					p->pHandle = 0;
				}
			} else {
				sfx_stop_in_slot(p->pData);
			}
			return 1;
		}
		return 0;
	}
}

} // namespace Src
} // namespace Krondor
