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

#ifndef BAK_MOUSE_H
#define BAK_MOUSE_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned short g_mouse_x_mickeys;
extern unsigned short g_mouse_y_mickeys;
extern void *g_pMouseHandlerCb;
extern unsigned char g_abMouseCbStack[400];
extern unsigned short g_wSavedVgaGcReg0AndIdx;
extern unsigned short g_wSavedVgaGcReg1And4;
extern unsigned short g_wSavedVgaGcReg5And8;
extern unsigned short g_wSavedVgaScReg2AndIdx;
extern unsigned char g_bSavedVgaGcReg3;
extern unsigned char g_bVgaGcReg5ModeA;
extern unsigned char g_bVgaGcReg5Mode8AltA;
extern unsigned char g_bVgaGcReg5ModeB;
extern unsigned char g_bVgaGcReg5Mode8AltB;
extern unsigned char g_mouse_installed;
extern unsigned char g_mouse_buttons;

extern int mouse_install(void);
extern void mouse_set_cursor_clip_rect(int x, int y, int w, int h);
extern void mouse_set_handler_cb(void *cb);
extern void mouse_event_callback(void);
extern void vga_save_and_setup_gc_sc(void);
extern void vga_restore_registers(void);
extern int mouse_restore_handler(void);
extern unsigned int mouse_get_position(unsigned int *out_x, unsigned int *out_y);
extern int mouse_set_position(int x, int y);
extern int mouse_button_pressed(int button);

} // namespace Src
} // namespace Krondor

#endif
