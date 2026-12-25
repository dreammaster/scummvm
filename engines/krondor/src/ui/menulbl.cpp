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

#include "krondor/src/include/structs.h"
#include "krondor/src/gen/gfxctx.h"
#include "krondor/src/script/animscr.h"
#include "krondor/src/ui/menulbl.h"
#include "krondor/src/stream/resload/imgload.h"
#include "krondor/src/gfx/sprite/sprthnks.h"
#include "krondor/src/script/adscript.h"

namespace Krondor {
namespace Src {

short g_nCreditsScrollYOffset;
short g_nCreditsMaxLabelHeight;

void menulbl_calc_max_label_width(void) {
	ImageRecord **table;
	int i;

	g_nCreditsMaxLabelHeight = 0;
	g_nCreditsScrollYOffset = 0;
	table = (ImageRecord **)g_pCurScriptObject->pAhPagedImage[g_pCurScriptAnimNode->wFld_14];
	for (i = 0; i < null_terminated_count(table); i++) {
		g_nCreditsMaxLabelHeight = table[i]->nWidth < g_nCreditsMaxLabelHeight
									   ? g_nCreditsMaxLabelHeight
									   : table[i]->nWidth;
	}
	return;
}

void menulbl_scroll_step_and_draw(int a, int b, int c) {
	ImageRecord **table;
	int count;
	int dst_y;
	int h;
	int adv;
	int i;
	unsigned flag;

	table = (ImageRecord **)g_pCurScriptObject->pAhPagedImage[g_pCurScriptAnimNode->wFld_14];
	if (table != 0) {
		count = null_terminated_count(table);
		if (count != 0) {
			dst_y = g_wScreen_height - g_nCreditsScrollYOffset;
			flag = 1;
			for (i = 0; i < count; i++) {
				if (dst_y > (int)g_wScreen_height) {
					break;
				}
				h = table[i]->nWidth;
				adv = table[i]->nHeight;
				if (-g_nCreditsMaxLabelHeight < dst_y) {
					blit_sprite_indirect((unsigned short)table[i], c, dst_y, 0);
					adscript_op_noop(c, dst_y, h, adv);
					flag = 0;
				}
				dst_y += a + adv;
			}
			g_nCreditsScrollYOffset += b;
			g_wScriptFrameHoldFlag |= flag;
		}
	}
	return;
}

} // namespace Src
} // namespace Krondor
