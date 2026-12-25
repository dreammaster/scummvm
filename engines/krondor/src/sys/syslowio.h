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

#ifndef BAK_SYSLOWIO_H
#define BAK_SYSLOWIO_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern char g_cBusyCursorShown;
extern unsigned long g_timer_ticks;
extern unsigned long g_dwSysTickCount;

extern void syslowio_timer_tick_isr(void);
extern void syslowio_mouse_handler_cb_noop(void);

} // namespace Src
} // namespace Krondor

#endif
