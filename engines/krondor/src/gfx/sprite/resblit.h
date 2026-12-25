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

#ifndef BAK_RESBLIT_H
#define BAK_RESBLIT_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern int g_nDialogScxEmsHandle;
extern int g_nInventorScxEmsHandle;
extern int g_nFrameScxEmsHandle;
extern ImageRecord **g_pHeadsBmxAssetTable;

extern void resblit_alloc_ems_64k(char *path, int *out_handle);
extern void resblit_load_resource_set_1ec(int flags);
extern ImageRecord **resblit_load_asset_table(char *path, int storage_mode);
extern void resblit_list_remap_palette(ResourceRemapDesc **resource_list, unsigned char *palette_lut);
extern void resblit_sprite(ImageRecord *sprite, int dst_x, int dst_y);
extern void resblit_sprite_frame(ImageRecord *sprite, int dst_x, int dst_y, int frame);
extern void resblit_hud_draw_party_icons_row(char *filename);
extern void resblit_load_pal_or_stream(char *filename);

} // namespace Src
} // namespace Krondor

#endif
