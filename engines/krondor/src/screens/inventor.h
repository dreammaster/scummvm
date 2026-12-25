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

#ifndef BAK_INVENTOR_H
#define BAK_INVENTOR_H

#include "krondor/src/include/structs.h"
#include "krondor/src/game/actor/actor.h"

namespace Krondor {
namespace Src {

extern ImageRecord **g_pInvSpriteLoAssetTable;
extern ImageRecord **g_pInvSpriteHiAssetTable;
extern ImageRecord **g_pInvLockAssetTable;
extern ImageRecord **g_pInvMiscAssetTable;
extern unsigned char *g_pCursorSaveBufActive;
extern unsigned char *g_pCursorSaveBufA;
extern unsigned char *g_pCursorSaveBufB;
extern unsigned long g_dwDblClickDeadline;
extern short g_nInvSelItemAnchorX;
extern short g_nInvSelItemAnchorY;
extern short g_nInvSelItemIconDx;
extern short g_nInvSelItemIconDy;
extern short g_nCursorSaveRectX;
extern short g_nCursorSaveRectY;
extern unsigned short g_inventory_actor_kind;

extern void invui_inspect_image_cleanup(void);
extern void invui_inspect_images_load_once(int load_lock_images);
extern void invui_portrait_refresh_animated(int portrait_idx, int prev_portrait, int anim_step);
extern void invui_portr_panel_fill_pulsing(int state, int phase);
extern void invui_cur_spr_paint_ctrd(ImageRecord *sprite, int mode);
extern void invui_render_present_sync(MenuPage *page, Actor *actor, short selected_slot,
									  short highlight_slot);
extern int invui_handle_item_drag(MenuPage *page, Actor *actor, int selected_slot,
								  int *p_selected_slot);
extern void invui_draw_text_aligned_shadow(char *text, int x, int y, int align, int fg_color,
										   int shadow_color);
extern ImageRecord *invui_item_sprite_select(ItemSlot *slot);
extern void invui_blit_spr_ckey_dflt_size(ImageRecord *sprite, int x, int y, int w, int h);
extern int invui_actor_inventory_kind(Actor *actor, int flag);
extern void invui_status_icons_render(unsigned int status_bits, int x, int y);

} // namespace Src
} // namespace Krondor

#endif
