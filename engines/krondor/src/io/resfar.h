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

/**
 * @file    RESFAR.H
 * @brief   Far-memory transfers over the near-only resource-I/O layer.
 */
#ifndef BAK_RESFAR_H
#define BAK_RESFAR_H

#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

/**
 * @brief Read from a resource stream, `fread`-style, into far memory.
 *
 * Far-buffer counterpart of @ref res_fread, for destinations the near `void *`
 * of the resource layer cannot address; moves `size * count` bytes.
 *
 * @param dest Destination anywhere in far memory; must have room for
 *             `size * count` bytes.
 * @return @p count, unconditionally — short reads are not detected.
 */
extern long res_fread_far(void *dest, long size, long count, ResFile *file);

/**
 * @brief Write to a resource stream, `fwrite`-style, from far memory.
 *
 * Far-buffer counterpart of @ref res_fwrite, for sources the near `void *` of
 * the resource layer cannot address; moves `size * count` bytes.
 *
 * @param src Source anywhere in far memory.
 * @return `0`, unconditionally — short writes are not detected.
 */
extern long res_fwrite_far(void *src, long size, long count, ResFile *file);

} // namespace Src
} // namespace Krondor

#endif
