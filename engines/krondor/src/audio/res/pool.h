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

#ifndef BAK_POOL_H
#define BAK_POOL_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned long g_pool_base;
extern unsigned long g_pool_top;
extern unsigned long g_nPoolSize;

extern unsigned long pool_get_size(void);
extern void pool_compute_size_from_music(void);
extern void pool_init(void);
extern void pool_reset(void);
extern void *pool_alloc(unsigned long size);
extern int pool_is_managed_ptr(unsigned long ptr);
extern void *pool_acquire_buffer(unsigned long size, int kind);

} // namespace Src
} // namespace Krondor

#endif
