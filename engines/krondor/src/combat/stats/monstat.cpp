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

#include "krondor/src/include/structs.h"
#include "krondor/src/combat/stats/monstat.h"
#include "krondor/src/sys/rand.h"
#include "krondor/src/io/resource.h"
#include "krondor/src/combat/stats/cbstat.h"
#include <stdlib.h>
#include <string.h>

namespace Krondor {
namespace Src {

int monstat_roll_stat_in_range(Combatant *actor, int max_val, int min_val, int stat_index) {
	int result;

	if (max_val == min_val) {
		result = max_val;
	} else {
		result = RNDR(min_val, max_val);
	}
	if (stat_index != -1) {
		actor->stats[stat_index].max = actor->stats[stat_index].base = (char)result;
	}
	return result;
}

void monstat_roll_stats_from_file(Combatant *actor) {
	int max_val;
	int min_val;
	char numbuf[6];
	char filename[13] = "monst";
	char ext[5] = ".dat";
	int creatureType;
	ResFile *file;

	if (actor->inner->creatureType == 0x12 &&
		cbstat_find_intact_equip_cat(actor, 2) != (ItemRecord far *)0) {
		creatureType = 10;
	} else {
		creatureType = actor->inner->creatureType;
	}
	itoa(creatureType, numbuf, 10);
	strcat(filename, numbuf);
	strcat(filename, ext);

	file = res_fopen(filename, "rb");
	if (file == (ResFile *)0)
		return;

	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	monstat_roll_stat_in_range(actor, max_val, min_val, 0);
	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	monstat_roll_stat_in_range(actor, max_val, min_val, 1);
	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	monstat_roll_stat_in_range(actor, max_val, min_val, 2);
	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	monstat_roll_stat_in_range(actor, max_val, min_val, 3);
	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	monstat_roll_stat_in_range(actor, max_val, min_val, 5);
	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	monstat_roll_stat_in_range(actor, max_val, min_val, 6);
	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	monstat_roll_stat_in_range(actor, max_val, min_val, 7);
	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	monstat_roll_stat_in_range(actor, max_val, min_val, 4);

	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	actor->inner->aiTurnProfile = (unsigned char)monstat_roll_stat_in_range(actor, max_val, min_val, -1);
	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	actor->inner->aiEncounterProfile = (unsigned char)monstat_roll_stat_in_range(actor, max_val, min_val, -1);
	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	actor->inner->aiPathProfile = (unsigned char)monstat_roll_stat_in_range(actor, max_val, min_val, -1);

	res_fread(&min_val, 2, 1, file);
	res_fread(&max_val, 2, 1, file);
	if (actor->inner->morale != '\0') {
		actor->inner->morale = (unsigned char)monstat_roll_stat_in_range(actor, max_val, min_val, -1);
	}
	res_fclose(file);
}

} // namespace Src
} // namespace Krondor
