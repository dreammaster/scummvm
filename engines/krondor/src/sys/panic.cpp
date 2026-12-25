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
#include "krondor/src/sys/panic.h"
#include "krondor/src/sys/hwshut.h"
#include "krondor/src/gfx/driver/viddet.h"
#include "krondor/src/sys/boot.h"

namespace Krondor {
namespace Src {

int panic_fatal_error_exit(char far *module, int line, char *msg) {
	video_shutdown();
	if (module != 0) {
		printf("A system error has occured.  Please write down the\n");
		printf("following data and contact Sierra Customer Support:\n");
		printf("%Fs:%d (%s)\n", module, line, msg != 0 ? msg : " ");
	}
	boot_engine_exit(0);
}

void far panic_assert_fail_report(char far *file, int line) {
	video_shutdown();
	printf("Bad Midkemian!\n");
	printf("FILE = %Fs\n", file);
	printf("LINE = %d\n", line);
	hardware_shutdown();
	boot_engine_exit(0);
}

} // namespace Src
} // namespace Krondor
