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

#ifndef BAK_MENUPAGE_H
#define BAK_MENUPAGE_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_nJoyXVel;
extern short g_nJoyYVel;
extern MenuEntry *g_pMenuHoverEntry;
extern MenuEntry *g_pMenuPressAnchor;
extern MenuEntry *g_pMenuClickedEntry;
extern unsigned short g_wMenuDragSubMode;
extern unsigned short g_wMenuDragState;

extern MenuPage *menupage_load(char *filename);
extern void menupage_free(MenuPage *page);
extern void menupage_begin(MenuPage *page);
extern void menupage_end(MenuPage *page);
extern void menupage_draw(MenuPage *page);
extern void menupage_draw_entries(MenuEntry *first, int count, int x, int y);
extern void menupage_cur_set_pos_clamped(int x, int y);
extern void menupage_cursor_joystick_step(void);
extern void menupage_navigate(MenuPage *page, int dx_sign, int dy_sign, int tab_mode);
extern int menupage_run(MenuPage *page, unsigned short *out_consumed);
extern int menupage_input_poll(MenuPage *page, unsigned short *out_consumed);
extern MenuEntry *menupage_state_0e84(void);
extern MenuEntry *menupage_focused_entry(void);
extern MenuEntry *menupage_state_0e80(void);
extern unsigned int menupage_highlight_color(void);
extern unsigned int menupage_state_0e7c(void);
extern unsigned int menupage_input_poll_key(void);

} // namespace Src
} // namespace Krondor

#endif
