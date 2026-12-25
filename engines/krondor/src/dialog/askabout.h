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

#ifndef BAK_ASKABOUT_H
#define BAK_ASKABOUT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short *g_pKeywordTable;
extern MenuPage *g_pKeywordMenuScratch;
extern ActSpriteCache *g_pActSpriteCache;

extern int askabout_dialog_run(unsigned char *keyword_table, char *npc_name);
extern int askabout_menu_page_run_selection(DDXRecord *param_1);
extern void askabout_keyword_table_free(void);
extern void askabout_keyword_table_load(void);
extern char *askabout_name_or_keyword_lookup(int id);
extern void askabout_free_paged_image_table(void);
extern void askabout_actor_spr_blit_pal_swap(unsigned short actor_id, int pal_shift, int frame_idx,
											 unsigned char *pal_buf);
extern int askabout_actor_spr_cache_get(unsigned short actor_id, int pal_shift);
extern unsigned short askabout_dispatch_topic(unsigned short topic_id);

} // namespace Src
} // namespace Krondor

#endif
