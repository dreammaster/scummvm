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

#ifndef BAK_DIALOG_H
#define BAK_DIALOG_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern int g_nDialogChapterId;
extern unsigned long g_dwDialogInputCooldown;
extern unsigned char g_abTextSpeedScale[3];
extern int g_nTabWidth;
extern DialogStyleDescriptor g_dialog_style_table[7];
extern unsigned short g_bDialogWorldAnchorValid;
extern unsigned char g_dialog_running;
extern char g_speaker_kinds[6];
extern char g_speaker_names[6][32];
extern short g_nDialogAnchorX;
extern short g_nDialogAnchorY;

extern int dialog_play_record(unsigned long record_key, int modal_flag);
extern int dialog_show_by_key(unsigned long key, int interactive);
extern PDdxRecord dialog_load_record_by_key(unsigned long record_key, int use_offset);
extern int dialog_freemem_if_not_null(unsigned char *ptr);
extern void dialog_screen_wipe_rect_or_full(DDXRecord *param_1);
extern void dialog_animate_open(DDXRecord *param_1, int param_2);
extern void dialog_viewport_clip_point(int x, int y);
extern int dialog_wait_for_acknowledge(unsigned int chars, unsigned int flags, int arg3, int arg4);
extern void dialog_cmbt_name_assign_kind(int slot, int kind, int aux, int name_token);
extern void dialog_input_wait_with_cooldown(int mode);
extern void dialog_draw_speech_bubble(char *text, int y_offset);
extern void dialog_render_text_with_tokens(DDXRecord *param_1, char *param_2, int param_3,
										   int param_4, int param_5, int param_6);
extern void dialog_frame_draw(DDXRecord *param_1, int *param_2);
extern void dialog_apply_style_state(DDXRecord *param_1, void *param_2);
extern unsigned int dialog_poll_arrow_or_button(void);
extern void dialog_input_wait_release(int animate_frames, int check_keyboard);
extern void dialog_combatant_name_table_init(void);
extern void dialog_cutscene_op_noop(unsigned char *record, int a, unsigned int flags);

} // namespace Src
} // namespace Krondor

#endif
