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

#ifndef BAK_SCREEN_H
#define BAK_SCREEN_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern short g_cursor_hidden;
extern short g_cursor_prev_shape;
extern ImageRecord **g_cursor_state;
extern unsigned char *g_pPalQueuedForFlip;
extern short g_nCursorX;
extern short g_nCursorY;
extern unsigned short g_nCursorStateSaved;
extern unsigned char *g_pSavedCursorBuf1;
extern unsigned char *g_pSavedCursorBuf2;
extern CursorState g_cursor_prev_x[2];
extern unsigned char *g_pActiveCursorBuf;
extern unsigned char *g_pCursorScratchBuf1;
extern unsigned char *g_pCursorScratchBuf2;

extern int screen_cursor_get_position(short *out_x, short *out_y);
extern int screen_cursor_set_position(int x, int y);
extern void screen_cursor_set_hidden_flag(int hidden);
extern short screen_cursor_get_x(void);
extern short screen_cursor_get_y(void);
extern ImageRecord **screen_cursor_state_get(void);
extern void screen_cur_set_shape_remember(int shape_id);
extern void screen_cursor_set_shape(int shape_id);
extern int screen_input_poll_confirm_cancel(void);
extern void screen_cursor_load_pack(int pack_id);
extern void screen_cursor_unload_pack(void);
extern void screen_cursor_state_push_pop(int restore);
extern void screen_cursor_hide(void);
extern void screen_cursor_draw(CursorState *cursor_rec, unsigned char *buf);
extern void screen_cursor_restore_background(CursorState *cur, unsigned char *pBgBuffer);
extern void screen_cur_refr_during_long_op(void);
extern void screen_frame_present(void);
extern void screen_frame_sync_buffers_rect(int row_start, int row_count);
extern void screen_clear_both_pages(void);
extern void screen_clear_back_buffer(void);
extern void screen_render_main_frame(char *menu_only);
extern void screen_cursor_show_busy(void);
extern void screen_cursor_restore_shape(void);
extern void screen_scene_reset_clip_cur(void);
extern void screen_wipe_horizontal(int x, int y, int w, int h);
extern void screen_frame_flip(void);

} // namespace Src
} // namespace Krondor

#endif
