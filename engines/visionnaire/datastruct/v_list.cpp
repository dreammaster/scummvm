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

#include "visionnaire/datastruct/v_list.h"

#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/datastruct/visionaireobject.cpp";

TVList::TVList(const TVList &other) {
	copy(other);
}

TVList::~TVList() {
	clear();
}

TVList &TVList::operator=(const TVList &other) {
	if (this != &other)
		copy(other);
	return *this;
}

void TVList::clear() {
	for (TVisionaireObject *object : items)
		object->Release();
	items.clear();
}

TVList::iterator TVList::erase(iterator position) {
	(*position)->Release();
	return items.erase(position);
}

void TVList::pop_back() {
	items.back()->Release();
	items.pop_back();
}

void TVList::push_back(TVisionaireObject *object) {
	x_assert(object != nullptr, "obj != NULL", kSourceFile, 0x60);
	object->GetReference();
	items.push_back(object);
}

void TVList::push_back(const TVisObjRef &ref) {
	TVisionaireObject *object = ref.GetObjectPointer();
	if (object)
		push_back(object);
}

TVList::iterator TVList::insert(iterator position, TVisionaireObject *object) {
	x_assert(object != nullptr, "obj != NULL", kSourceFile, 0x60);
	object->GetReference();

	const size_t index = position - items.begin();

	items.insert_at(index, object);
	return items.begin() + index;
}

TVList::iterator TVList::insert(iterator position, const TVisObjRef &ref) {
	TVisionaireObject *object = ref.GetObjectPointer();
	if (!object)
		return position;
	return insert(position, object);
}

void TVList::copy(const TVList &other) {
	clear();
	for (TVisionaireObject *object : other.items)
		push_back(object);
}

} // End of namespace Visionnaire
