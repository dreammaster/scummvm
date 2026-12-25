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

#ifndef BAK_TEXTWRAP_H
#define BAK_TEXTWRAP_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern int textwrap_compute_lines(long text, int max_width, int *out_lines, int max_lines);
extern void textwrap_draw_aligned(long text, int x, int y, int max_width, int max_height,
								  int line_spacing, unsigned int flags, int first_line);

} // namespace Src
} // namespace Krondor

#endif
