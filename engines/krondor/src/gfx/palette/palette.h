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

#ifndef BAK_PALETTE_H
#define BAK_PALETTE_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern char g_abPaletteBlendLut[127];

extern void palette_buffers_alloc(char *fname);
extern void palette_buffers_free(void);
extern void palette_apply_pending_load(void);
extern void palette_state_reset(void);
extern void palette_fade_in(unsigned int palette_off, unsigned int palette_seg, int step, int wait_each_step);
extern void palette_fade_out(unsigned int palette_off, unsigned int palette_seg, int step, int wait_each_step);
extern void palette_screen_clear_black(void);
extern void palette_blend_with_daynight(unsigned char *pPalSrc);
extern void palette_apply_cycled(void);
extern void palette_interpolate_range(unsigned char *src, unsigned char *dst, char *pTarget,
									  int range_start, int range_end, int blend);
extern void palette_build_blend_lut(int blend_factor);
extern void palette_daylight_tick(void);
extern int palette_compute_daylight(void);
extern int palette_daylight_modulate(int base_brightness);
extern TimerEventEntry *palette_fade_schedule(unsigned short sub_id, unsigned long duration);
extern void palette_fade_run_scheduled(TimerEventEntry *entry);
extern unsigned char *palette_set(unsigned char *pal);

} // namespace Src
} // namespace Krondor

#endif
