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

#include "common/algorithm.h"
#include "visionnaire/vscommon/t_point_size.h"

#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

TPointSize::TPointSize() {
}

TPointSize::~TPointSize() {
}

void TPointSize::ClearSizeSystem() {
	_sizes.clear();
}

float TPointSize::GetCalculatedSize(const wxPoint &position) const {
	size_t count = _sizes.size();

	if (count == 0)
		return 100.0f;
	if (count == 1)
		return (float)_sizes[0].second;

	// the two entries the position is between (the first or the last two when it
	// is above or below all of them)
	size_t upper = 1;

	if (position.y > _sizes[0].first) {
		while (upper < count - 1 && position.y > _sizes[upper].first)
			upper++;
	}
	size_t lower = upper - 1;

	float span = 1.0f;

	if (_sizes[upper].first - _sizes[lower].first != 0)
		span = (float)(_sizes[upper].first - _sizes[lower].first);

	float t = (float)(position.y - _sizes[lower].first) / span;

	return t * ((float)_sizes[upper].second - (float)_sizes[lower].second) + (float)_sizes[lower].second;
}

static bool pointsorter(const Std::pair<int, short> &first, const Std::pair<int, short> &second) {
	return first.first < second.first;
}

void TPointSize::UpdateSizeSystem(TVList &points) {
	_sizes.clear();

	for (TVisionaireObject *point : points) {
		int size = point->GetInt(kPointSize);

		if (size == -1)
			continue;
		_sizes.push_back(Std::make_pair(point->GetPoint(kPointPosition)->y, (short)size));
	}

	Common::sort(_sizes.begin(), _sizes.end(), pointsorter);
}

} // End of namespace Visionnaire
