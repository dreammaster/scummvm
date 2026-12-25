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

/*
 * VIDINT10.C -- bios_video_int10_helper (0x1adfd, 20 bytes, segment 180c).
 *
 * Forces 80x25 colour text: rewrites the BDA equipment-word bits 5:4
 * (0040:0010) to 10b, then INT 10h AX=3 BX=3. ES is an implicit input (callers
 * load the 0x40 BDA segment before the near call), so the body is pure asm
 * statements -- and an asm-only body with no params is exactly the shape bcc
 * leaves frameless under -O2 without -k (cf. BIOSCHK.C's bios_compat_check),
 * which is why this proc uses a different recipe from VIDMODE.C's get/set and
 * keeps its own TU.
 *
 * Split from VIDMODE.ASM; linked immediately after VIDMODE.OBJ so it stays at
 * 0x1adfd.
 */

#include "krondor/src/include/structs.h"
#include "krondor/src/gfx/driver/vidmode.h"

namespace Krondor {
namespace Src {

void near bios_video_int10_helper(void) {
	asm mov bx, 0x10;
	asm and byte ptr es : [bx], 0xcf;
	asm or byte ptr es : [bx], 0x20;
	asm mov ax, 3;
	asm mov bx, 3;
	asm int 0x10;
}

} // namespace Src
} // namespace Krondor
