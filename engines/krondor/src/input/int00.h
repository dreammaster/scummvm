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

#ifndef BAK_INT00_H
#define BAK_INT00_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned char g_int00_installed;
extern unsigned short g_wInt00SaveSeg;
extern unsigned short g_wInt00SaveOff;

extern void install_int00_handler(void);
extern unsigned int int00_divide_recovery(unsigned short ret_cs);
extern void restore_int00_handler(void);

} // namespace Src
} // namespace Krondor

#endif
