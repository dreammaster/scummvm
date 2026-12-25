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

#ifndef BAK_KEYBOARD_H
#define BAK_KEYBOARD_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned char g_abAdapterRowStrideShift[16];
extern unsigned char g_keyboard_installed;
extern unsigned char g_bCapsLockEnabled;
extern unsigned short g_wIsrLastKeyEventDead;
extern unsigned char g_input_mode_lut[2];
extern unsigned char g_bUnused2cfa[250];
extern unsigned char g_key_state[121];
extern unsigned char g_ext_scancode_from[11];
extern unsigned char g_ext_scancode_to[11];
extern unsigned char g_bEnhancedKeyboard;

extern int keyboard_install(int install_timer_int);
extern unsigned char keyboard_restore_handler(void);
extern void isr_keyboard(void);
extern void input_axis_accumulate_isr(void);
extern unsigned int kbhit_read(void);
extern int key_state_get_via_2cf8_table(int mode);
extern int key_is_down(int scancode);

} // namespace Src
} // namespace Krondor

#endif
