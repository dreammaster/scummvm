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

#ifndef VISIONNAIRE_VSCOMMON_SCRIPTING_ID_H
#define VISIONNAIRE_VSCOMMON_SCRIPTING_ID_H

// TId is a 4-byte value - a signed 24-bit object id in bytes 0-2 (little-endian) and a one-byte "table" in byte
// 3 (see UnpackId/PackId below, which fold the pair into a single 32-bit long).

#include "common/scummsys.h"

namespace Visionnaire {

class TId {
public:
	TId() {
		_id[0] = _id[1] = _id[2] = 0;
		_table = 0;
	}
	TId(const TId &other);
	TId &operator=(const TId &other) = default;
	TId(int id, int table);

	bool operator==(const TId &other) const;
	bool operator!=(const TId &other) const;

	/** The signed 24-bit id from bytes 0-2 (the value both comparisons use). */
	int getId() const;
	int getTable() const {
		return _table;
	}

private:
	unsigned char _id[3];
	unsigned char _table;
};

/** Packs a TId into one long: (id << 7) + (table & 0x7F), with table 0xFF
 *  mapped to 0x7F. */
long PackId(const TId &id);
/** The inverse of PackId(). */
TId UnpackId(long packed);

void UnrefLuaFieldsCache(const TId &id, int value);

void LuaObjectUnref(const TId &id, int handle);

extern TId *AnyId;

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSCOMMON_SCRIPTING_ID_H
