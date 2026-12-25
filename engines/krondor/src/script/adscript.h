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

#ifndef BAK_ADSCRIPT_H
#define BAK_ADSCRIPT_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern unsigned short g_aTtmTextStringOffsets[9];
extern ScriptObject *g_pScriptObjectListHead;
extern ScriptObject *g_pCurScriptObject;
extern ScriptAnimNode *g_pScriptObjectChainHead;
extern ScriptAnimNode *g_pCurScriptAnimNode;
extern unsigned char g_bTtmViewportClampFlag;
extern unsigned short g_nVgaRenderMode;

extern void adscript_set_dbb_if_202d_eq_0c(void);
extern int adscript_resource_load(FileRef *file);
extern int adscript_select_object(int id);
extern short adscript_channel_dispatch_loop(unsigned short script_obj_id);
extern void adscript_object_unload(int param_1);
extern void adscript_renderer_reset(void);
extern int adscript_run_then_apply_palette(int block_index);
extern int adscript_run_by_index(int block_index);
extern void adscript_drain_object_list(void);
extern void adscript_apply_pending_palette(void);
extern void adscript_op_noop(int a, int b, int c, int d);
extern void adscript_blit_full_other_page(void);
extern void adscript_rndr_blit_other_page(int x, int y, int w, int h);
extern char *adscript_skip_aligned_cstring(char *p);

} // namespace Src
} // namespace Krondor

#endif
