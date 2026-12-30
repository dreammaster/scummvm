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

#include "visionnaire/vscommon/scripting/id.h"

namespace Visionnaire {

TId::TId(const TId &other) {
	_id[0] = other._id[0];
	_id[1] = other._id[1];
	_id[2] = other._id[2];
	_table = other._table;
}

TId::TId(int id, int table) {
	_id[0] = (unsigned char)id;
	_id[1] = (unsigned char)(id >> 8);
	_id[2] = (unsigned char)(id >> 16);
	_table = (unsigned char)table;
}

int TId::getId() const {
	int value = _id[0] + (_id[1] << 8) + (_id[2] << 16);
	if (_id[2] & 0x80)
		value -= 0x1000000;
	return value;
}

bool TId::operator==(const TId &other) const {
	return getId() == other.getId() && _table == other._table;
}

bool TId::operator!=(const TId &other) const {
	return !(*this == other);
}

long PackId(const TId &id) {
	int low = (id.getTable() == 0xFF) ? 0x7F : (id.getTable() & 0x7F);
	return (long)((id.getId() << 7) + low);
}

TId UnpackId(long packed) {
	int low = (int)(packed & 0x7F);
	if (low == 0x7F)
		low = 0xFF;
	return TId((int)(packed >> 7), low);
}

TId *AnyId = nullptr;

void initIdStatics() {
	AnyId = new TId(-1, -1);
}

void deinitIdStatics() {
	delete AnyId;
	AnyId = nullptr;
}

} // End of namespace Visionnaire
