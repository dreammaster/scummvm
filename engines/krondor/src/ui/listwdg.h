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

#ifndef BAK_LISTWDG_H
#define BAK_LISTWDG_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern ListWidget *listwidget_attach(short x, short y, short width, short line_count,
									 short capacity, MenuPage *parent, short child_idx);
extern ListWidget *listwidget_load(char *filename, MenuPage *parent, short child_idx);
extern int listwidget_destroy(ListWidget *list);
extern int listwidget_capacity(ListWidget *list);
extern int listwidget_count(ListWidget *list);
extern int listwidget_insert_item(ListWidget *list, int pos, char *text, unsigned short payload);
extern int listwidget_remove_item(ListWidget *list, int idx);
extern int listwidget_get_current_entry(ListWidget *list, char **out_label, unsigned short *out_value);
extern int listwidget_get_entry_at(ListWidget *list, int index, char **out_label,
								   unsigned short *out_value);
extern int listwidget_last_index(ListWidget *list);
extern int listwidget_set_selection(ListWidget *list, int index);
extern int listwidget_scroll_up(ListWidget *list);
extern int listwidget_scroll_down(ListWidget *list);
extern int listwidget_get_selection(ListWidget *list);
extern int listwidget_handle_click(ListWidget *list, unsigned short *out_confirm);
extern int listwidget_hit_test(ListWidget *list);
extern int listwidget_ensure_visible(ListWidget *list);
extern void listwidget_draw(ListWidget *list);

} // namespace Src
} // namespace Krondor

#endif
