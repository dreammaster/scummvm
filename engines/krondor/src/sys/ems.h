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

#ifndef BAK_EMS_H
#define BAK_EMS_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern int g_ems_present;
extern unsigned short g_ems_total_pages;
extern unsigned short g_ems_free_pages;
extern unsigned short g_ems_frame_segment;
extern char s_ems_driver_signature[8];
extern unsigned short g_free_memory_kb;
extern unsigned short g_wEmsFreeListHead;
extern int *g_pEmsPageNextTbl;
extern int g_anEmsPageMap[8];

extern int ems_init(void);
extern unsigned short ems_get_free_memory(void);
extern void ems_shutdown(void);
extern int ems_alloc_pages(unsigned long size_bytes);
extern void ems_free_pages(int page_chain_1based);
extern unsigned char *ems_map_at_offset(int page_chain_1based, long offset);
extern unsigned char *ems_map_resource_pages(int page_id);

} // namespace Src
} // namespace Krondor

#endif
