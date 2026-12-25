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

#ifndef BAK_WIDGET_H
#define BAK_WIDGET_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern ImageRecord **g_pButtonSpriteUp;
extern ImageRecord **g_pBtnSpriteDownSheet;
extern short g_nScrollTrackOffset;
extern unsigned char g_saved_clip_enabled;
extern unsigned short g_saved_clip_ymax;
extern unsigned short g_saved_clip_xmin;
extern unsigned short g_saved_clip_xmax;
extern unsigned short g_saved_clip_ymin;

extern void widget_load_button_sprite_pair(char *filename);
extern void widget_free_button_sprite_pair(void);
extern void widget_blit_button_sprite(unsigned int sprite_idx, int x, int y, int palette, int center,
									  int rect_w, int rect_h);
extern int widget_hit_test(MenuEntry *widget, int x, int y, int *out_region);
extern void widget_dispatch_by_type(MenuEntry *widget, int x, int y, int hover_flag);
extern void widget_toggle_state(MenuEntry *widget);
extern void widget_list_scroll(MenuEntry *widget, int dir);
extern void widget_scrollbar_update(MenuEntry *widget);
extern void widget_menu_draw(MenuEntry *widget, int x, int y, int hover_flag);
extern void widget_button_render_full(MenuEntry *button, int x, int y, int pressed, int sprite_set);
extern void widget_draw_text_button(MenuEntry *widget, int x, int y, int pressed);
extern void widget_draw_iconbox(MenuEntry *widget, int x, int y, int pressed, int sprite_flags);
extern void widget_draw_scrollbar(MenuEntry *widget, int x, int y, int pressed_part);
extern void widget_render_button(MenuEntry *widget, int x_off, int y_off, int hover_flag);
extern void widget_push_clip_rect(short xmin, short ymin, short xmax, short ymax);
extern void widget_pop_clip_rect(void);

} // namespace Src
} // namespace Krondor

#endif
