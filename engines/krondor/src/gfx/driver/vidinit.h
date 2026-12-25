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

#ifndef BAK_VIDINIT_H
#define BAK_VIDINIT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned char g_bSavedBiosVideoMode;
extern unsigned char g_bRequestedVideoMode;
extern void *g_pfnVideoDriverInit;

extern void cga_rect_paste_from_buffer(unsigned char *pDest, int x, int row, int width, int height);
extern int video_init(int mode, int b, char *driver_name);

} // namespace Src
} // namespace Krondor

#endif
