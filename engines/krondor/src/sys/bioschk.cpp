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
#include "krondor/src/gen/gfxctx.h"
#include "krondor/src/sys/bioschk.h"

namespace Krondor {
namespace Src {

int bios_compat_check(void) {
	asm push es;
	asm push bx;
	asm mov bx, 0F000h;
	asm mov es, bx;
	asm mov bx, 0FFFEh;
	asm mov al, byte ptr es : [bx];
	asm cmp al, 0FFh;
	asm jne done;
	asm mov bx, 0C000h;
	asm mov al, byte ptr es : [bx];
	asm cmp al, 21h;
	asm jne done;
	asm mov byte ptr[g_graphics_context.bBiosCompatible], 1;
done:
	asm mov al, byte ptr[g_graphics_context.bBiosCompatible];
	asm cbw;
	asm pop bx;
	asm pop es;
	return _AX;
}

} // namespace Src
} // namespace Krondor
