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

#include <stdio.h>
#include "krondor/src/include/structs.h"
#include "krondor/src/sys/mdacon.h"

namespace Krondor {
namespace Src {

unsigned short g_bMdaEnabled = 0x0000;

void mdacon_clear_screen(void) {
	unsigned short far *p;
	int i;

	p = (unsigned short far *)0xb0000000L;

	for (i = 0; i < 0x780; i++) {
		*p++ = 7;
	}
}

void far mdacon_write_string(int col, int row, char *str) {
	int off;
	char far *p;
	char *s;

	off = col;
	s = str;
	p = (char far *)0xb0000000L;
	off += row * 0x50;
	p += off * 2;
	while (*s != '\0') {
		*p++ = *s++;
		*p++ = '\x18';
	}
	return;
}

void far mdacon_printf(int col, int row, char *fmt, ...) {
	char buf[100];
	char *args;

	args = (char *)(&fmt + 1);
	vsprintf(buf, fmt, args);
	mdacon_write_string(col, row, buf);
	return;
}

void far mdacon_draw_window_frame(int x, int y, int w, int h, int fill_interior) {
	int i;
	int row;

	mdacon_printf(x, y, "\xda");
	i = x + 1;
	while (x + w - 1 > i) {
		mdacon_printf(i, y, "\xc4");
		i++;
	}
	mdacon_printf(i, y, "\xb7");
	row = y + 1;
	while (y + h - 1 > row) {
		mdacon_printf(x, row, "\xb3");
		if (fill_interior != 0) {
			i = x + 1;
			while (x + w - 1 > i) {
				mdacon_printf(i, row, " ");
				i++;
			}
		}
		i = x + w - 1;
		mdacon_printf(i, row, "\xba");
		row++;
	}
	mdacon_printf(x, row, "\xd4");
	i = x + 1;
	while (x + w - 1 > i) {
		mdacon_printf(i, row, "\xcd");
		i++;
	}
	mdacon_printf(i, row, "\xbc");
	return;
}

} // namespace Src
} // namespace Krondor
