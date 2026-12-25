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

#ifndef BAK_BOOKTEXT_H
#define BAK_BOOKTEXT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern char g_szRomanDigits[7];
extern short g_anRomanValues[7];
extern short g_anRomanSubPair[7];

extern int booktext_render_page(PageDirectory *page_directory, BookPage *page,
								int redraw_bg);
extern int booktext_layout_next_run(BookPage *page, int y0, int y1, int y_bot);
extern int booktext_is_break_char(char c);

} // namespace Src
} // namespace Krondor

#endif
