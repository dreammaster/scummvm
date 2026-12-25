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

#ifndef BAK_BOOKVIEW_H
#define BAK_BOOKVIEW_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_wTextWrapXAccum;
extern unsigned short g_wTextWrapLinesDrawn;
extern unsigned short g_wTextWrapLinesRemaining;
extern BookViewerState *g_pBookViewer;

extern void bookview_init(void);
extern void bookview_shutdown(void);
extern int bookview_show(char *filename, int page_number);
extern BookPage *bookview_find_page_by_number(PageDirectory *page_directory,
											  int page_number);

} // namespace Src
} // namespace Krondor

#endif
