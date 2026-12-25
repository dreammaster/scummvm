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

#ifndef BAK_AUDIO_H
#define BAK_AUDIO_H

#include "krondor/src/include/structs.h"
#include "krondor/src/io/resource.h"

namespace Krondor {
namespace Src {

extern short g_alloc_to_pool;
extern short g_current_music_track;
extern unsigned short g_nMusicVolume;

extern void audio_ambient_tick(void);
extern int audio_music_play(int track_id);
extern void audio_music_fade_in_current(void);
extern void audio_music_fade_out_and_stop(void);
extern int audio_music_set_volume(int volume);
extern void audio_sfx_stop_combat_bank(void);
extern void audio_sfx_register_combat_bank(void);
extern void audio_preload_ui_sfx(void);
extern void audio_sfx_stop_environment_set(void);
extern void audio_sfx_register_world_bank(void);
extern void audio_sfx_stop_scene_sounds(void);
extern void audio_sfx_register_pair_4_18(void);
extern void audio_sfx_stop_pair_4_18(void);
extern void audio_sfx_register_pair_38_39(void);
extern void audio_sfx_stop_pair_38_39(void);
extern void audio_sfx_register_50(void);
extern void audio_sfx_stop_50(void);
extern void audio_sfx_register_45(void);
extern void audio_sfx_stop_45(void);
extern void audio_play(int sound_id);
extern int audio_sfx_register(ResFile *file, int sfx_id);
extern int audio_sfx_stop(int sfx_id);
extern int audio_sfx_play_n_times(int sfx_id, int extra_repeats, int blocking);

} // namespace Src
} // namespace Krondor

#endif
