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

#ifndef BAK_BOOT_H
#define BAK_BOOT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern int g_nEmsInit;
extern int g_nEmsResourcesEnabled;
extern unsigned short g_wEmmPagesFree;
extern char g_szVmcodeOvl[11];
extern unsigned short g_wTimerTickRegistrySlot;
extern short g_nWorldViewYawNormal;
extern short g_nWorldViewYawChapter;
extern short g_nWorldViewFovNormal;
extern unsigned char g_bssgap_4c53;
extern unsigned char g_nWorldViewFovChapter;

extern void boot_engine_exit(int exit_code);
extern void boot_party_state_load_from_temp(void);
extern void boot_party_state_save_to_temp(void);
extern void boot_audio_init(void);
extern void boot_sfx_resources_release(void);
extern void boot_video_init_for_mode(int mode);
extern void boot_engine_hardware_init(void);
extern void boot_engine_teardown_and_exit(void);
extern void boot_start_dat_load(void);
extern void boot_active_window_free(void);
extern void boot_check_memory_or_die(void);
extern void boot_startup_screen_show(void);
extern void boot_subsystems_init(void);
extern void boot_main_menu_resources_free(void);

} // namespace Src
} // namespace Krondor

#endif
