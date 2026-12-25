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

#ifndef BAK_CDAUDIO_H
#define BAK_CDAUDIO_H

namespace Krondor {
namespace Src {

#ifdef V102CD
extern int v102_cdaudio_mscdex_request(void);
extern void v102_cdaudio_set_track_msf(int track, long msf_bias, long frame_offset);
extern void v102_cdaudio_play(void);
extern void v102_cdaudio_stop(void);
extern int v102_cddrive_detect(char drive_letter);
#endif

} // namespace Src
} // namespace Krondor

#endif
