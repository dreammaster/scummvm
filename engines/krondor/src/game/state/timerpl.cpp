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

#include "krondor/src/game/gmain.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/game/state/timerpl.h"
#include "krondor/src/gfx/palette/palette.h"
#include "krondor/src/game/state/gstate.h"
#include "krondor/src/combat/spell/spellfx.h"

namespace Krondor {
namespace Src {

TimerEventEntry *far timerpool_upsert(unsigned short kind, unsigned short sub_id, unsigned short mode, long value) {
	int i;
	TimerEventEntry *p;

	if ((mode & 0x80) || (mode & 0x40)) {
		i = 0;
		p = g_gameState.aTimerEventPool;
		while (i < g_gameState.nTimerEventPoolCount) {
			if ((p->bKind == kind) && (p->wSub_id == sub_id)) {
				if (mode & 0x80) {
					p->nValue += value;
				} else {
					p->nValue = value;
				}
				return p;
			}
			i++;
			p++;
		}
	}
	if (g_gameState.nTimerEventPoolCount < 0x14) {
		p = &g_gameState.aTimerEventPool[g_gameState.nTimerEventPoolCount];
		g_gameState.nTimerEventPoolCount++;
		p->bKind = (unsigned char)kind;
		p->bMode_at_insert = (unsigned char)mode;
		p->wSub_id = sub_id;
		p->nValue = value;
		return p;
	}
	return (TimerEventEntry *)0;
}

void timerpool_tick(int delta_ticks) {
	TimerEventEntry *entry;
	int i;

	entry = g_gameState.aTimerEventPool;
	i = 0;
	while (i < g_gameState.nTimerEventPoolCount) {
		entry->nValue -= (long)delta_ticks;
		if (entry->nValue <= 0) {
			entry->nValue = 0;
		}
		switch (entry->bKind) {
		case 1:
			palette_fade_run_scheduled(entry);
			break;
		case 2:
			spellfx_pal_event_mask_upd(entry);
			break;
		}
		if (entry->nValue != 0) {
			i++;
			entry++;
		} else {
			if (entry->bKind == 3) {
				gstate_event_write(entry->wSub_id, 1);
			} else if (entry->bKind == 4) {
				gstate_event_write(entry->wSub_id, 0);
			}
			g_gameState.nTimerEventPoolCount--;
			*entry = g_gameState.aTimerEventPool[g_gameState.nTimerEventPoolCount];
		}
	}
}

int far timerpool_contains(unsigned short kind, unsigned short sub_id) {
	int i;
	TimerEventEntry *p;

	i = 0;
	p = g_gameState.aTimerEventPool;
	while (i < g_gameState.nTimerEventPoolCount) {
		if ((p->bKind == kind) && (p->wSub_id == sub_id)) {
			return 1;
		}
		i = i + 1;
		p++;
	}
	return 0;
}

} // namespace Src
} // namespace Krondor
