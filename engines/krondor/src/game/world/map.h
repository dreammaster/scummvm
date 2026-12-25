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

#ifndef BAK_MAP_H
#define BAK_MAP_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_full_redraw_needed;
extern short g_nMapReloadPending;
extern unsigned char *g_pColorRemap;
extern unsigned short g_wExploreCameraYawSaved;
extern long g_lWorldZMin;
extern long g_lWorldZMax;
extern long g_lWorldZStep;
extern long g_lExploreCameraZSaved;
extern MenuPage *g_pReqMapPage;

extern void map_req_map_screen_load(void);
extern void map_req_map_screen_free(void);
extern void map_color_remap_load(char *filename);
extern void map_color_remap_free(void);
extern void map_main_loop(void);
extern void map_camera_snap_face_south(long *pSavedZ, short *pSavedYaw);
extern void map_camera_restore_z_yaw(long new_pos_z, short new_yaw);
extern void map_animate_camera_to_tile(TileMoveRecord *ptr);

} // namespace Src
} // namespace Krondor

#endif
