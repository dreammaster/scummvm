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

#ifndef BAK_UIWIDGET_H
#define BAK_UIWIDGET_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_nSkyHorizonRowCached;
extern unsigned short g_bTexturedPolyEnabled;
extern short g_nGlyphColorShift;
extern ImageRecord **g_tile_sprite;
extern ImageRecord **g_pCompassSpriteSheet;

extern void uiwidget_draw_text_shadowed_dflt(char *text, int shadow_color, int color, int x, int y);
extern void uiwidget_draw_text_shadowed(char *text, int shadow_color, int main_color, int x, int y);
extern int uiwidget_midpoint_int(int a, int b);
extern void uiwidget_panel_draw_3edge_bevel(int x, int y, int width, int height, int fill_color,
											int color1, int color2, int color3, int color4);
extern void uiwidget_panel_draw_inset(int x, int y, int width, int height, int color);
extern void uiwidget_tile_sprite_load(void);
extern void uiwidget_tile_sprite_free(void);
extern void uiwidget_panel_inset_inverted(int x, int y, int width, int height, int color_offset);
extern void uiwidget_compass_load(void);
extern void uiwidget_compass_free(void);
extern void uiwidget_compass_draw(void);
extern void uiwidget_draw_beveled_button(int x, int y, int w, int h);

} // namespace Src
} // namespace Krondor

#endif
