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

#ifndef BAK_POLYRAST_H
#define BAK_POLYRAST_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern void polyrast_edge_init_step(long *edge, unsigned int steps);
extern void polyrast_gouraud_blit_clipped(unsigned int *page_ptr, int *xs, int *ys);
extern void polyrast_spr_scaled_blit_planar(void *sprite, int x, int y, unsigned int flags, int w, int h,
											int colour);

} // namespace Src
} // namespace Krondor

#endif
