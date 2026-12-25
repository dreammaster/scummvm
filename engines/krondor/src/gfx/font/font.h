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

#ifndef BAK_FONT_H
#define BAK_FONT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned char g_abFontColorRemap[5];
extern unsigned char g_saved_text_fg_color;
extern unsigned char g_font_underline_offset[20];
extern int *g_font_glyph_offset_table[20];
extern unsigned char *g_font_width_table[20];
extern unsigned char *g_font_bitmap_data[20];
extern unsigned char g_font_format[20];

extern int font_activate(int slot);
extern int font_get_line_height(int slot);
extern int font_height_get(int slot);
extern int font_slot_in_use(int slot);
extern int font_text_width_ds(char *text);
extern int font_text_pixel_width(char *str);
extern unsigned int font_draw_char(unsigned char ch, int x, int y);
extern int font_render_glyph_or_ctrl(char ch, int x, int y);
extern void font_draw_text_ds(char *text, int x, int y);
extern void font_draw_text_far(char *text, int x, int y);
extern int font_glyph_metrics(int ch, unsigned int *out_width, unsigned int *out_height);

} // namespace Src
} // namespace Krondor

#endif
