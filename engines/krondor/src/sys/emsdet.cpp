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

#include <dos.h>
#include "krondor/src/include/structs.h"
#include "krondor/src/include/defines.h"
#include "krondor/src/sys/ems.h"
#include "krondor/src/sys/emsdet.h"

namespace Krondor {
namespace Src {

int ems_detect_driver(void) {
	asm {
		mov     ax, 3567h
		int     INT_DOS
		mov     di, 0ah
		mov     si, offset s_ems_driver_signature
		mov     cx, 8
		repe    cmpsb
	}
L_check_zf:
	asm jnz L_no_ems;

	_AH = 0x40;
	geninterrupt(INT_EMS);
	if (_AH)
		goto L_no_ems;

	_AH = 0x41;
	geninterrupt(INT_EMS);
	if (_AH)
		goto L_no_ems;
	g_ems_free_pages = _BX;

	_AH = 0x46;
	geninterrupt(INT_EMS);
	if (_AH)
		goto L_no_ems;
	asm { cmp al, 32h; jc L_check_zf }

	_AH = 0x42;
	geninterrupt(INT_EMS);
	if (_AH)
		goto L_no_ems;
	g_ems_total_pages = _BX;
	if (_BX == 0)
		goto L_no_ems;

	_AH = 0x43;
	geninterrupt(INT_EMS);
	if (_AH)
		goto L_no_ems;
	g_ems_frame_segment = _DX;

	g_ems_present = _AX = 1;
	asm jmp short L_ret;
L_no_ems:
	g_ems_present = _AX = 0;
L_ret:
	return _AX;
}

} // namespace Src
} // namespace Krondor
