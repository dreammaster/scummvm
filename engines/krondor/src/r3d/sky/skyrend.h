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

#ifndef BAK_SKYREND_H
#define BAK_SKYREND_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_nHorizonScratchW;
extern unsigned char g_bCurSkyColorR;
extern unsigned char g_bCurSkyColorG;
extern unsigned char g_bCurSkyColorB;
extern unsigned char g_bSkyBandSelectB;
extern unsigned char g_bSkyBandSelectA;
extern unsigned short g_wHorizonCamYaw;
extern unsigned short g_wHorizonCamPitch;
extern short g_nClipLineX0;
extern short g_nClipLineY0;
extern short g_nClipLineX1;
extern short g_nClipLineY1;
extern short g_nHorizonRowY;

extern void skyrender_sky_and_ground(unsigned short sky_r, unsigned short sky_g, unsigned short sky_b, unsigned short cam_yaw,
									 unsigned short cam_pitch);

} // namespace Src
} // namespace Krondor

#endif
