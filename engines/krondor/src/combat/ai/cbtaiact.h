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

#ifndef BAK_CBTAIACT_H
#define BAK_CBTAIACT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern void combataiact_ranged_attack(Combatant *actor);
extern void combataiact_pick_melee_or_missl(Combatant *actor);
extern void combataiact_random_move_attack(Combatant *actor);
extern void combataiact_ranged_attack_turn(Combatant *actor);
extern void combataiact_actor_melee_attack(Combatant *actor);
extern void combataiact_action_charge_near(Combatant *actor);
extern void combataiact_melee_random_attack(Combatant *actor);
extern int combataiact_cnt_pty_stat_22(void);
extern void combataiact_bhood_revive_cycle(Combatant *actor);
extern void combataiact_party_tick_status(void);

} // namespace Src
} // namespace Krondor

#endif
