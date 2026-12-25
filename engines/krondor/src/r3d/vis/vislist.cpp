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

#include "krondor/src/r3d/vis/proxscan.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/r3d/vis/vislist.h"
#include "krondor/src/sys/mem.h"
#include "krondor/src/r3d/tblstore/shapetbl.h"
#include <dos.h>

namespace Krondor {
namespace Src {

void far vislist_alloc(void) {

	g_pVisibleEntryDistances = galloc_safe_zcalloc(0x960);
	return;
}

void vislist_free(void) {
	galloc_zfree(g_pVisibleEntryDistances);
	return;
}

void vislist_sort(unsigned short seg, unsigned short *ids, long *vals, int count) {
	int far *pId;
	Shape far *rec;
	long tmpVal;
	long best;
	int pivot;
	int best_i;
	int prio;
	unsigned short tmpId;
	int i;
	int j;

	if (count >= 2) {
		for (i = 0, j = 0; i < count; i++) {
			pId = (int far *)MK_FP(seg, ids[i]);
			rec = ts_get_shape(*pId);
			if (rec->priority != 0) {
				tmpId = ids[j];
				ids[j] = ids[i];
				ids[i] = tmpId;
				tmpVal = vals[j];
				vals[j] = vals[i];
				vals[i] = tmpVal;
				j++;
			}
		}
		pivot = j;
		for (i = 0; i < pivot - 1; i++) {
			pId = (int far *)MK_FP(seg, ids[i]);
			rec = ts_get_shape(*pId);
			prio = rec->priority;
			best_i = i;
			for (j = i + 1; j < pivot; j++) {
				pId = (int far *)MK_FP(seg, ids[j]);
				rec = ts_get_shape(*pId);
				if (prio < rec->priority) {
					prio = rec->priority;
					best_i = j;
				}
			}
			if (i != best_i) {
				tmpId = ids[i];
				ids[i] = ids[best_i];
				ids[best_i] = tmpId;
				tmpVal = vals[i];
				vals[i] = vals[best_i];
				vals[best_i] = tmpVal;
			}
		}
		for (i = pivot; i < count - 1; i++) {
			best_i = i;
			best = vals[i];
			for (j = i + 1; j < count; j++) {
				if (best < vals[j]) {
					best_i = j;
					best = vals[j];
				}
			}
			if (i != best_i) {
				tmpId = ids[i];
				ids[i] = ids[best_i];
				ids[best_i] = tmpId;
				vals[best_i] = vals[i];
				vals[i] = best;
			}
		}
	}
	return;
}

} // namespace Src
} // namespace Krondor
