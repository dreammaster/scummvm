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

#include <dos.h>
#include "krondor/src/gen/gfxctx.h"
#include "krondor/src/game/maindata.h"
#include "krondor/src/r3d/scene/worldhit.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/gfx/sprite/blitaa.h"
#include "krondor/src/gfx/sprite/resblit.h"
#include "krondor/src/gfx/sprite/palblend.h"
#include "krondor/src/gfx/raster/pixel.h"

namespace Krondor {
namespace Src {

unsigned long g_pAaPaletteBuf;

void blit_sprite_aa_edges(ImageRecord *sprite, int dst_x, int dst_y, unsigned char far *palette) {
	unsigned char far *src;
	int y;
	int cur;
	int color;
	int x;
	int prev;

	g_graphics_context.wGfxBlitSrcPage = g_graphics_context.wGfxBlitDstPage;
	*(unsigned char far **)&g_pAaPaletteBuf = palette;
	resblit_sprite(sprite, dst_x, dst_y);
	src = g_pMainScratchBuf;
	y = 0;
	while (sprite->nHeight > y) {
		x = 0;
		prev = 0;
		while (x < sprite->nWidth) {
			cur = (char)*((unsigned char far *)MK_FP(FP_SEG(src), x * sprite->nHeight + y) + FP_OFF(src));
			if (prev == 0 && cur != 0) {
				if (0 < (color = palette_blend_lookup(getpixel(dst_x + x + -2, dst_y), cur))) {
					putpixel(dst_x + x + -1, dst_y, color);
				}
			} else if (prev != 0 && cur == 0) {
				if (0 < (color = palette_blend_lookup(getpixel(dst_x + x + 1, dst_y), prev))) {
					putpixel(dst_x + x, dst_y, color);
				}
			}
			x = x + 1;
			prev = cur;
		}
		y++;
		dst_y++;
	}
}

} // namespace Src
} // namespace Krondor
