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

#ifndef GFX169D_H
#define GFX169D_H

namespace Krondor {
namespace Src {

extern unsigned char g_abCursorPaletteLut[256];

extern unsigned char g_abFogRemapTable[2560];

#ifdef V102CD
#define FOG_REMAP_TAB_OFF 0x66
#define CURSOR_REMAP_TAB_OFF 0xa66
#else
#define FOG_REMAP_TAB_OFF 0x5c
#define CURSOR_REMAP_TAB_OFF 0xa5c
#endif

} // namespace Src
} // namespace Krondor

#endif
