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

#ifndef BAK_EVTCOND_H
#define BAK_EVTCOND_H

#include "krondor/src/include/structs.h"

namespace Krondor {
namespace Src {

extern int evtcond_range_d_read_handler(unsigned int cond);
extern void evtcond_range_d_write_stub(unsigned int event_id, unsigned int value);
extern void evtcond_dialog_action_dispatch(DdxOp *action_record);
extern void evtcond_dispatch_key_to_handler(unsigned int event_id);
extern void evtcond_pty_inv_repair_cnt(int *count_out, int *repair_out, int do_repair);
extern void evtcond_pty_dirty_flags_process(void);

} // namespace Src
} // namespace Krondor

#endif
