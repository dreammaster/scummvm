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

#ifndef R3D_H
#define R3D_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern R3dRendererState g_abR3dState;

extern Mat3x3 g_mat3x3ViewRot;
extern short g_nViewportCenterX;
extern short g_nViewportCenterY;

typedef struct {
	short x;
	short y;
} ViewportCenter;
extern ViewportCenter g_viewportCenter;

extern short g_camViewYaw;
extern short g_camViewPitch;

typedef struct {
	short yaw;
	short pitch;
} CamViewAngles;
extern CamViewAngles g_camViewAngles;

extern int g_nCurModelIdx;
extern unsigned short g_wActorProjScale;
extern long g_lActorRelX;
extern long g_lActorRelY;
extern short g_nActorFarClipThreshold;
extern unsigned char g_nScreenShift;

extern unsigned short g_wMeshVertexPoolOff;
extern unsigned short g_nMeshPartVertexCount;
extern unsigned char g_bCurMeshLod;
extern unsigned short g_wMeshScaleResidual;
extern Mat3x3 g_mat3x3ActorRot;
extern short g_nMeshOriginX;
extern short g_nMeshOriginY;
extern short g_nMeshOriginZ;

extern void *g_pCurActorPagedRec;
extern unsigned char *g_pCurMeshPartVisTable;

extern unsigned char *g_pColorRemapTable;

extern long g_dwActorCamX;
extern long g_dwActorCamZ;
extern long g_dwActorCamY;
extern long g_dwMeshBoundHalfExtent;
extern unsigned char g_bSkipFarEdgeCull;
extern unsigned char g_bActorViewportClip;

extern unsigned short g_wMeshScaleShift;
extern unsigned char g_bMeshRenormCount;
extern long g_dwActorBoundExtent;
extern long g_lActorLodZ;
extern long g_lActorClampedCamZ;
extern short g_nMeshNormOriginX;
extern unsigned long g_dwMeshVertexFarPtrCache;

extern short g_nMeshCamOriginX;
extern short g_nMeshCamOriginY;
extern short g_nMeshCamOriginZ;

} // namespace Src
} // namespace Krondor

#endif
