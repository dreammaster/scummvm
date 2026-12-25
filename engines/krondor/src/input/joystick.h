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

#ifndef BAK_JOYSTICK_H
#define BAK_JOYSTICK_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned char g_bJoystick0Installed;
extern unsigned char g_bJoystick1Installed;
extern unsigned char g_bJoyAxisTimeoutMask;
extern unsigned short g_nJoy0CenterX;
extern unsigned short g_nJoy0CenterY;
extern unsigned short g_nJoy1CenterX;
extern unsigned short g_nJoy1CenterY;
extern unsigned short g_nJoy0SensX;
extern unsigned short g_nJoy0SensY;
extern unsigned short g_nJoy1SensX;
extern unsigned short g_nJoy1SensY;
extern unsigned short g_nJoyReadScratchX;
extern unsigned short g_nJoyLoopDelay;
extern short g_nJoyDirScratchX;
extern short g_nJoyDirScratchY;

extern void gameport_read_axis();
extern int joystick_normalize_axis(void);
extern int joystick_init(void);
extern void joystick_read_position(int which, int *out_x, int *out_y);
extern unsigned char joystick_read_direction(int which);
extern int joystick_button_pressed(int button);
extern void joystick_poll_axis(int axis);

} // namespace Src
} // namespace Krondor

#endif
