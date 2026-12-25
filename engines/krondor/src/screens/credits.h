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

#ifndef BAK_CREDITS_H
#define BAK_CREDITS_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_nCreditsPassCount;
extern unsigned char *g_pCreditsBlob;
extern char **g_credits_strings;
extern short g_credits_pair_count;
extern short g_credits_scroll_y;

extern void credits_load(void);
extern void credits_free(void);
extern int credits_draw_scroll_pass(int x_left, int width, int reset);
extern int credits_run(void);

} // namespace Src
} // namespace Krondor

#endif
