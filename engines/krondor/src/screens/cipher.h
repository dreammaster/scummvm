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

#ifndef BAK_CIPHER_H
#define BAK_CIPHER_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned char *g_pCipherTextEnd;
extern char *g_pCipherTextBase;
extern char *g_apCipherDialRows[10];
extern int *g_pCipherLetterSlots;
extern int g_nCipherRowCount;
extern int g_nCipherRowWidth;

extern int cipher_dial_puzzle_run(int nPuzzleId);
extern void cipher_puzzle_parse_table(unsigned char *pTableData);
extern void cipher_puzzle_layout_letters(MenuPage *page);
extern int cipher_puzzle_is_solved(void);
extern void cipher_anim_bevel_text_dropin(MenuEntry *pEntry, int nCol);
extern void cipher_menu_draw_hotkey_labels(MenuPage *page);
extern void cipher_draw_bevelled_box(int x, int y, int w, int h);

} // namespace Src
} // namespace Krondor

#endif
