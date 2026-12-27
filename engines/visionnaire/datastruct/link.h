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

#ifndef VISIONNAIRE_DATASTRUCT_LINK_H
#define VISIONNAIRE_DATASTRUCT_LINK_H

#include "common/std/vector.h"
#include "visionnaire/vscommon/scripting/id.h"

namespace Visionnaire {

class TProjectFileWriter;

class TLink {
public:
	/** A link to nothing; `any` makes it an "any object" link instead. */
	explicit TLink(bool any);
	TLink(const TId &id, int field, bool parent);
	TLink();
	TLink(const TLink &other) = default;
	~TLink() = default;
	TLink &operator=(const TLink &other) = default;

	bool operator==(const TLink &other) const;

	/** Back to a link to nothing. */
	void Clear();

	const TId &GetId() const {
		return _id;
	}
	/** Re-points the link at another object (the loader's id remapping). */
	void SetId(const TId &id) {
		_id = id;
	}
	int GetField() const {
		return _field;
	}
	bool IsParentLink() const {
		return (_flags & kParent) != 0;
	}
	bool IsAnyLink() const {
		return (_flags & kAny) != 0;
	}

	/** The loader's way of filling a link in: id (low 24 bits) and table. */
	void Serialize(int id, int table, int field, bool parent, bool any);
	/** Writes the link as an element named `name` (a list writes each of
	 *  its links as a `Link`). */
	void Serialize(TProjectFileWriter &writer, int name);
	/** Writes a list of links under one element. */
	static bool Serialize(TProjectFileWriter &writer, int name, Std::vector<TLink> &links);

private:
	enum {
		kParent = 1,
		kAny = 2
	};

	TId _id;
	short _field;
	unsigned char _flags;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_LINK_H
