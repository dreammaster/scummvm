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

/* DGROUP+0x15a..0x15d: a stray "\n"-shaped byte pair (0a 00) + a zero byte,
 * then the busy-cursor flag.  The flag's referencers (SCREEN.C, BOOT.C) link
 * far too late to define it at this address, so the 1993 definer is one of
 * the modules in the MEM.OBJ -> RAND.OBJ link window (SYSLOWIO is the first
 * slot); no code anywhere references the three lead bytes.  Parked here until
 * evidence names the owner. */

#include "krondor/src/include/structs.h"
#include "krondor/src/sys/syslowio.h"

namespace Krondor {
namespace Src {

unsigned char _dgroup_lead_15a[3] = {0x0a, 0x00, 0x00};
char g_cBusyCursorShown = 0;

unsigned long g_timer_ticks;
unsigned long g_dwSysTickCount;

void syslowio_timer_tick_isr(void) {
	g_timer_ticks++;
	g_dwSysTickCount++;
}

void syslowio_mouse_handler_cb_noop(void) {
	return;
}

} // namespace Src
} // namespace Krondor
