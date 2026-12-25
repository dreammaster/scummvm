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

#ifndef BAK_SKY_H
#define BAK_SKY_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern void sky_horizon_strip_compute_slope(SkyStrip *pStrip);
extern void sky_horizon_strips_init(int a);
extern void sky_draw_ground_band(void);
extern void sky_polygon_draw_dispatch(unsigned int vcount, int *xs, int *ys);

} // namespace Src
} // namespace Krondor

#endif
