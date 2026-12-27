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

#ifndef VISIONNAIRE_DATASTRUCT_V_LIST_H
#define VISIONNAIRE_DATASTRUCT_V_LIST_H

#include "common/std/vector.h"
#include "visionnaire/datastruct/vis_obj_ref.h"

namespace Visionnaire {

class TVisionaireObject;

class TVList {
public:
	typedef Std::vector<TVisionaireObject *>::iterator iterator;
	typedef Std::vector<TVisionaireObject *>::const_iterator const_iterator;

	TVList() = default;
	TVList(const TVList &other);
	~TVList();
	TVList &operator=(const TVList &other);

	/** Releases every object and empties the list. */
	void clear();
	iterator erase(iterator position);
	void pop_back();

	TVisionaireObject *at(int index) const {
		return items.at(index);
	}
	TVisionaireObject *front() const {
		return items.front();
	}
	TVisionaireObject *back() const {
		return items.back();
	}
	iterator begin() {
		return items.begin();
	}
	iterator end() {
		return items.end();
	}
	const_iterator begin() const {
		return items.begin();
	}
	const_iterator end() const {
		return items.end();
	}
	Std::vector<TVisionaireObject *>::reverse_iterator rbegin() {
		return items.rbegin();
	}
	Std::vector<TVisionaireObject *>::reverse_iterator rend() {
		return items.rend();
	}
	size_t size() const {
		return items.size();
	}
	bool empty() const {
		return items.empty();
	}

	/** Each of these takes a reference to the object. */
	void push_back(const TVisObjRef &ref);
	void push_back(TVisionaireObject *object);
	iterator insert(iterator position, TVisionaireObject *object);
	iterator insert(iterator position, const TVisObjRef &ref);

	/** Makes this list hold references to the same objects as `other`. */
	void copy(const TVList &other);

	Std::vector<TVisionaireObject *> items;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_V_LIST_H
