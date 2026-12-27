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

#ifndef VISIONNAIRE_VSCOMMON_T_POINT_SIZE_H
#define VISIONNAIRE_VSCOMMON_T_POINT_SIZE_H

#include "common/std/utility.h"
#include "common/std/vector.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TVList;

class TPointSize {
public:
	TPointSize();
	~TPointSize();

	/** Forgets all sizes. */
	void ClearSizeSystem();
	/** The size (percent) at the position's y. */
	float GetCalculatedSize(const wxPoint &position) const;
	/** Rebuilds the sizes from the way points (those that have a size). */
	void UpdateSizeSystem(TVList &points);

private:
	Std::vector<Std::pair<int, short> > _sizes;  // (y, size), sorted by y
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_T_POINT_SIZE_H
