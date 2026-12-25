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

#include "krondor/src/gen/gfxctx.h"
#include "krondor/src/combat/spell/cspell.h"
#include "krondor/src/combat/stats/cbstat.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/combat/spell/hexanim.h"
#include "krondor/src/gfx/raster/drawline.h"
#include "krondor/src/gfx/driver/vidinit.h"
#include "krondor/src/gfx/screen/screen.h"

namespace Krondor {
namespace Src {

static void far hexanim_draw_hexagon_outline(int *xs, int *ys, int color) {
	int i;

	g_graphics_context.bGfx_outline_color = color;
	i = 0;
	do {
		draw_line(xs[i], ys[i], xs[i + 1], ys[i + 1]);
		i = i + 1;
	} while (i < 5);
	draw_line(*xs, *ys, xs[5], ys[5]);
}

void far hexanim_move_tiles(int srcSchool, int dstSchool) {
	int divisor;
	int outer;
	int *ptr_ax;
	int *ptr_ay;
	int *ptr_bx;
	int *ptr_by;
	int curX[6];
	int curY[6];
	int stepX[6];
	int stepY[6];
	int x_anim[7][6];
	int y_anim[7][6];
	register int j;
	int k;

	ptr_ax = g_apHexVertexX[srcSchool];
	ptr_ay = g_apHexVertexY[srcSchool];
	ptr_bx = g_apHexVertexX[dstSchool];
	ptr_by = g_apHexVertexY[dstSchool];
	outer = 0;
	do {
		curX[outer] = ptr_ax[outer];
		curY[outer] = ptr_ay[outer];
		j = 0;
		do {
			x_anim[j][outer] = curX[outer];
			y_anim[j][outer] = curY[outer];
			j = j + 1;
		} while (j < 7);
		outer++;
	} while (outer < 6);
	if (srcSchool != dstSchool) {
		outer = 0;
		do {
			divisor = 0x1e - outer;
			j = 0;
			do {
				if (0 < divisor) {
					stepX[j] = (ptr_bx[j] - curX[j]) / divisor;
					stepY[j] = (ptr_by[j] - curY[j]) / divisor;
				}
				for (k = 1; k < 7; k = k + 1) {
					x_anim[k - 1][j] = x_anim[k][j];
					y_anim[k - 1][j] = y_anim[k][j];
				}
				x_anim[6][j] = curX[j];
				y_anim[6][j] = curY[j];
				j = j + 1;
			} while (j < 6);
			g_graphics_context.wGfxBlitDstPage = g_graphics_context.wVgaPage2Base;
			cga_rect_paste_from_buffer(g_pSpellScreenBuffer, 0x12, 0xf, 0x6f, 0x5d);
			j = 0;
			do {
				hexanim_draw_hexagon_outline(x_anim[j], y_anim[j], j + 0x83);
				j = j + 1;
			} while (j < 7);
			if (outer < 0x1e) {
				j = 0;
				do {
					curX[j] += stepX[j];
					curY[j] += stepY[j];
					j = j + 1;
				} while (j < 6);
			}
			screen_frame_present();
			outer++;
		} while (outer < 0x25);
	} else {
		g_graphics_context.wGfxBlitDstPage = g_graphics_context.wVgaPage2Base;
		cga_rect_paste_from_buffer(g_pSpellScreenBuffer, 0x12, 0xf, 0x6f, 0x5d);
		hexanim_draw_hexagon_outline(ptr_bx, ptr_by, 0x89);
		screen_frame_present();
	}
	g_graphics_context.wGfxBlitDstPage = g_graphics_context.wVgaPage2Base;
	cga_rect_paste_from_buffer(g_pSpellScreenBuffer, 0x12, 0xf, 0x6f, 0x5d);
	hexanim_draw_hexagon_outline(ptr_bx, ptr_by, 0x89);
	screen_frame_present();
}

} // namespace Src
} // namespace Krondor
