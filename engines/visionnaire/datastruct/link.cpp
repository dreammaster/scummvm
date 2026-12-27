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

#include "visionnaire/datastruct/link.h"

#include "visionnaire/baselib/xml_writer.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

TLink::TLink(bool any) : _id(-1, -1), _field(-1), _flags(any ? kAny : 0) {
}

TLink::TLink(const TId &id, int field, bool parent) : _id(id), _field((short)field), _flags(parent ? kParent : 0) {
}

TLink::TLink() : _id(-1, -1), _field(-1), _flags(0) {
}

// Two "any" links are equal to each other and to nothing else; two links to nothing are equal whatever their
// fields.
bool TLink::operator==(const TLink &other) const {
	if (IsAnyLink() || other.IsAnyLink())
		return IsAnyLink() == other.IsAnyLink();

	if (_id.getId() == -1 && _id.getTable() == 0xFF && other._id.getId() == -1 && other._id.getTable() == 0xFF)
		return true;

	return _id == other._id && _field == other._field && IsParentLink() == other.IsParentLink();
}

void TLink::Clear() {
	_id = TId(-1, -1);
	_field = -1;
	_flags = 0;
}

void TLink::Serialize(int id, int table, int field, bool parent, bool any) {
	_id = TId(id, table);
	_flags = parent ? kParent : 0;
	if (any)
		_flags |= kAny;
	_field = (short)field;
}

void TLink::Serialize(TProjectFileWriter &writer, int name) {
	writer.StartTag(name);
	writer.AddAttribute(kParentLink, IsParentLink());
	writer.AddAttribute(kId, _id.getId());
	writer.AddAttribute(kTableId, (int)(signed char)_id.getTable());
	writer.AddAttribute(kLinkAny, IsAnyLink());
	writer.FinishAttributes(false);
}

bool TLink::Serialize(TProjectFileWriter &writer, int name, std::vector<TLink> &links) {
	writer.StartTagWithoutAttributes(name);
	for (TLink &link : links)
		link.Serialize(writer, kLink);
	writer.FinishTag(name);
	return true;
}

} // End of namespace Visionnaire
