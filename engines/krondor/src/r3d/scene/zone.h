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

#ifndef BAK_ZONE_H
#define BAK_ZONE_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_wZoneFlags;
extern char g_szZoneRefFilenameTmpl[11];
extern short g_game_mode;
extern WorldEntity *g_world_camera;
extern ViewContext *g_world_widget;
extern unsigned char g_bZoneSkyColor;
extern unsigned char g_bZoneGroundColor;
extern void *g_pZoneGridData;
extern short g_nZoneRenderTableCount;
extern char g_szZoneMapFilename[13];

extern void zone_subsystem_init(void);
extern void zone_subsystem_shutdown(void);
extern void zone_load(void);
extern void zone_world_scene_teardown(void);
extern void zone_combat_camera_set_world_pos(PlayerSpawnRecord *pos);
extern void zone_load_shape_sprite(void);
extern void zone_release_object_states(void);
extern void zone_load_audio_proximity(void);
extern void zone_scene_runtime_teardown(void);
extern void zone_teardown(int free_resources);
extern void zone_refresh_visible(int reload_shapes);
extern void zone_alloc_400byte_buffer(void);
extern void zone_free_400byte_buffer(void);
extern void zone_map_data_load(unsigned char zone_id);
extern int zone_grid_bit_get(unsigned char x, unsigned char y);
extern unsigned char zone_ref_find_pair_index(unsigned char zone, unsigned char key1, unsigned char key2);
extern void zone_set_plr_pos_rec(PlayerSpawnRecord *pRecord);
extern void zone_savegame_snap_world_state(void);
extern void zone_load_scx_image(void);

} // namespace Src
} // namespace Krondor

#endif
