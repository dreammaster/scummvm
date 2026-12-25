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

#ifndef BAK_MENULBL_H
#define BAK_MENULBL_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_nCreditsScrollYOffset;
extern short g_nCreditsMaxLabelHeight;

extern void menulbl_calc_max_label_width(void);
extern void menulbl_scroll_step_and_draw(int a, int b, int c);

} // namespace Src
} // namespace Krondor

#endif
