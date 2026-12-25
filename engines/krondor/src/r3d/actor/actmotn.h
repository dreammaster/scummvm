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

#ifndef BAK_ACTMOTN_H
#define BAK_ACTMOTN_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_nActorKnockbackColorIdx;
extern short g_nActorSpriteFlip;
extern unsigned short g_nActorShakeX;
extern unsigned short g_nActorShakeY;
extern unsigned short g_bForceOverlay;

extern void *actormotion_xzmalloc(unsigned int size);
extern void actormotion_xzfree(void *ptr);
extern WorldEntity *actormotion_vec_alloc(unsigned short type_tag);
extern unsigned int *actormotion_alloc_24b_bit800(unsigned int tag);
extern void actormotion_integrate(WorldEntity *actor);
extern int actormotion_atan2_long(long y, long x);
extern int actormotion_clamp_signed_delta(int a, int b, int max_abs);

} // namespace Src
} // namespace Krondor

#endif
