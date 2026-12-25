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

#ifndef BAK_MUSDISP_H
#define BAK_MUSDISP_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern int audio_driver_disp_seg1000_alt(int a, int b);
extern void FUN_1000_13d7();
extern void audio_music_tick(void);
extern void FUN_1000_13e9();
extern void FUN_1000_13f0();
extern void FUN_1000_13f7();
extern void audio_driver_disp_seg1000_far(void);
extern void FUN_1000_1405(void);
extern int audio_driver_dispatch_seg1000(void);

} // namespace Src
} // namespace Krondor

#endif
