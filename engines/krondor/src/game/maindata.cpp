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

#include "krondor/src/include/structs.h"
#include "krondor/src/audio/res/audresin.h"
#include "krondor/src/game/maindata.h"

namespace Krondor {
namespace Src {

short g_nPolygonTextureMode = 1;
unsigned short g_nWorldRenderJitter = 0x0000;
#ifdef V102CD
char *g_versionBanner = "Version 1.02 CD";
#else
char *g_versionBanner = "Version 1.00";
#endif
unsigned char _dgroup_gap_3e8[4] = {0, 0, 0, 0};
SoundDriverId g_sound_driver = SNDDRV_NONE;
ResFile *g_pSfxArchiveStream = {0};
unsigned int _ovrbuffer = 0x0d48;
unsigned char far *g_pMainScratchBuf = {0};

} // namespace Src
} // namespace Krondor
