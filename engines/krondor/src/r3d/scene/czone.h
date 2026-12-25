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

#ifndef BAK_CZONE_H
#define BAK_CZONE_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned char g_nOpenZoneTileCount;
extern char g_szZoneWldFilename[12];
extern VisibleEntryList *g_apCombat_zone_actor_lists[9];
extern short g_nCombat_zone_count;
extern unsigned char g_abOpenZoneTileX[9];
extern unsigned char g_abOpenZoneTileY[9];
extern long g_lZoneDefaultZ;
extern unsigned short g_wZoneDefaultYaw;

extern void czone_subsystem_init(void);
extern void czone_cache_evict_lru_slot(void);
extern void czone_resync_on_world_move(void);
extern void czone_load_actors(unsigned char zone, unsigned char x, unsigned char y, VisibleEntryList *list);
extern void czone_rebuild_actor_list(void);
extern int czone_find_combat_table_entry(unsigned char key1, unsigned char key2, int *out_index);
extern void czone_region_encounters_load(void);
extern void czone_spell_state_reset_pair(void);
extern void czone_save_persist_zone_plr(void);
extern void czone_reset_and_reload(void);
extern void czone_get_party_tile_xy(unsigned char *out_x, unsigned char *out_y);
extern void czone_world_pos_to_grid_xy(char *out_tile_x, char *out_tile_y);
extern void czone_world_pos_from_tile(unsigned char tile_x, unsigned char tile_y, unsigned char sub_x, unsigned char sub_y,
									  WorldPos2 *out_pos);
extern void czone_world_pos_tile_sub_ctr(unsigned char tile_x, unsigned char tile_y, unsigned char sub_x, unsigned char sub_y,
										 WorldPos2 *out_pos);

} // namespace Src
} // namespace Krondor

#endif
