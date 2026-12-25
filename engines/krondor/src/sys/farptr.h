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

#ifndef BAK_FARPTR_H
#define BAK_FARPTR_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern unsigned long normalize_far_ptr(unsigned short offset, unsigned short seg);
extern void normalize_far_ptr_flatten();
extern unsigned long far_ptr_add_offset(unsigned int ptr_lo, unsigned int addend, unsigned int rotate, unsigned int ptr_hi);
extern void far_ptr_sub_offset(void);
extern void memcpy_far_backward(void);
extern void memcpy_far_forward(void);
extern void fmemmove(unsigned char *dst, unsigned char *src, unsigned long n);
extern void fmemcpy_far(unsigned long dst, unsigned long src, unsigned int count);
extern void memset_far(void *dst, int value, unsigned long count);
extern int far_ptr_cmp(void *a, void *b);
extern unsigned char *normalize_far_ptr_thunk(unsigned char *p);

} // namespace Src
} // namespace Krondor

#endif
