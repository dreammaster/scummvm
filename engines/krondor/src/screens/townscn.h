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

#ifndef BAK_TOWNSCN_H
#define BAK_TOWNSCN_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern TownScene *g_pCurrentTownScene;
extern MenuPage *g_pTownMenuPage;
extern short g_nTownSceneAnimHandle;
extern unsigned short g_dialog_in_scene;
extern unsigned short g_dialog_anim_channel;

extern void townscene_main_loop(unsigned int scene_kind, int scene_index);
extern void townscene_anim_channel_play_sync(int channel_id);
extern void townscene_cheat_menu_screen(void);
extern void townscene_chest_open_with_cipher(void);

} // namespace Src
} // namespace Krondor

#endif
