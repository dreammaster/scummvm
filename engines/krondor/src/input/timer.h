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

#ifndef BAK_TIMER_H
#define BAK_TIMER_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern char g_timer_installed;
extern int g_nFrameTickCountdown;
extern unsigned short g_nTimerPitDivisor;
extern unsigned short g_nTimerBiosChainReload;
extern unsigned short g_nTimerBiosChainCountdown;
extern unsigned short g_registry_slot_mask;
extern TimerCallback g_aTimerCallback[16];
extern TimerSched g_aTimerSched[16];

extern int registry_slot_alloc(FARFN callback, int interval);
extern int registry_slot_free(int slot);
extern void timer_install(unsigned int frequency);
extern int timer_restore_default(void);
extern void timer_irq0_dispatch(void);

} // namespace Src
} // namespace Krondor

#endif
