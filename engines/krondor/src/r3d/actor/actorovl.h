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

#ifndef BAK_ACTOROVL_H
#define BAK_ACTOROVL_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned char g_nEncounterMarkerColorIdx;
extern unsigned char g_render_actor_wstate_scratch[2];
extern unsigned short g_bShakeActorEnabled;
extern unsigned char g_bShakeJitterX;
extern unsigned char g_bShakeJitterY;
extern ImageRecord **g_pAssetTable2;
extern unsigned char g_bOverlaySpriteIdxScratch;

extern void actoroverlay_image_1ff4_load(void);
extern void actoroverlay_image_1ff4_free(void);
extern void actoroverlay_render_actor(WorldObject *visible_entry);

} // namespace Src
} // namespace Krondor

#endif
