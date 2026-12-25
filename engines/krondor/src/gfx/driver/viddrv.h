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

#ifndef BAK_VIDDRV_H
#define BAK_VIDDRV_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern void *g_pVideoDriverTemplate;
extern char g_szDrvSuffix_BAD[3];
extern unsigned short g_apVideoDriverChunkNames[13];
extern char g_szVideoChunkName[10];
extern char g_szDrvSuffix_CGA[5];
extern char g_szDrvSuffix_EGA[5];
extern char g_szDrvSuffix_TAN[5];
extern char g_szDrvSuffix_HER[5];
extern char g_szDrvSuffix_MCG[5];
extern char g_szDrvSuffix_EVA[5];
extern char g_szDrvSuffix_VGA[5];
extern char g_szDrvSuffix_EVG[5];
extern char g_szDrvSuffix_HVG[5];
extern char g_szDrvSuffix_HEG[5];
extern char g_szDrvSuffix_NEW[5];

extern unsigned long *video_driver_load(int mode, FileRef *file);

} // namespace Src
} // namespace Krondor

#endif
