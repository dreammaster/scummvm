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

#ifndef BAK_ANIMSCR_H
#define BAK_ANIMSCR_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_nCurrentChannelSlot;
extern short g_current_animation_slot;
extern short g_aScriptResourceOpcodes[2];
extern short g_nScriptPendingJumpTarget;
extern unsigned short g_wScriptFrameHoldFlag;
extern short g_nCombatResolveStaticThreshold;
extern short g_nChapterSnapshotDeadStore;
extern Slot *g_anim_slots[2];
extern unsigned short g_wScriptYieldPending;
extern unsigned short g_wAnimResSfxId;
extern ScriptAnimNode *g_pScriptAnimWalker;
extern ScriptAnimNode *g_pScriptAnimTarget;
extern short g_nAnimIterCursor;

extern int anim_script_subsystem_init(void);
extern void anim_script_close_all(void);
extern int anim_script_open(char *filename, int mode);
extern int anim_script_activate(int slot_plus_one);
extern void anim_script_close(int slot_plus_one);
extern int anim_script_tick(void);
extern void anim_script_rndr_all_objs(void);
extern int anim_script_channel_is_busy(int channel_id);
extern void anim_script_channel_start(int channel_id);
extern void anim_script_chan_request_pause(int channel_id);
extern void anim_script_channel_stop(int channel_id);
extern void anim_script_channel_pause_after(int channel_id);
extern void anim_script_start_all_channels(int channel_ref);
extern void anim_script_pause_all_channels(int script_object_id);
extern void anim_script_stop_all_channels(int script_object_id);
extern void anim_script_pause_all_chans(int script_object_id);
extern void anim_script_delete_all_channels(int script_object_id);
extern int anim_script_has_channel(int channel_id);
extern void anim_script_reset_all_objects(void);
extern ScriptAnimNode *anim_script_find_object(unsigned short wTag, unsigned short wIdB);
extern int *anim_script_combat_resolve_loop(int *script_pc);
extern int anim_script_find_channel(int channel_id);
extern unsigned short *anim_script_channel_step(unsigned short *script_pc);
extern unsigned short *anim_script_dispatch_opcode(unsigned short *script_pc);
extern int anim_script_iter_next_object(unsigned int *out_id);
extern void anim_script_iter_first_object(unsigned int *out_id);

} // namespace Src
} // namespace Krondor

#endif
