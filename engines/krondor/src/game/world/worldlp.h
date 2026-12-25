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

#ifndef BAK_WORLDLP_H
#define BAK_WORLDLP_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern MenuPage *g_pReqMainPage;
extern short g_nSceneReloadPending;
extern short g_nHotspotActivateRequest;

extern void worldloop_req_main_screen_load(void);
extern void worldloop_req_main_screen_unload(void);
extern short world3d_main_loop(void);
extern void worldloop_camera_snap_reset(long *pSavedZ, short *pSavedYaw);
extern void worldloop_camera_set_pos_z_yaw(long pos_z, short yaw);
extern void worldloop_party_move_done_clr(void);
extern void worldloop_step_or_final_movement(void);
extern void worldloop_set_flag_8b_preds(void);
extern void worldloop_pty_stat7_flag_cd(void);

} // namespace Src
} // namespace Krondor

#endif
