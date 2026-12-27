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

#ifndef VISIONNAIRE_BASELIB_T_FIELD_VALUE_H
#define VISIONNAIRE_BASELIB_T_FIELD_VALUE_H

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TFieldValue {
public:
	enum eKind {
		kNone = 0,
		kInt = 1,
		kString = 2,
		kBool = 3,
		kFloat = 4,
		kPath = 5
	};

	TFieldValue() = default;
	explicit TFieldValue(bool value);
	explicit TFieldValue(long value);
	explicit TFieldValue(float value);
	explicit TFieldValue(const wxString &value);
	/** Stores the path unless it is not valid (then it stays empty). */
	explicit TFieldValue(const wxFileName &value);
	/** Stores `value` made relative to `base` (as is, if either isn't valid). */
	TFieldValue(const wxFileName &value, const wxFileName &base);

	wxString ToString() const;

private:
	long _int = 0;
	wxString _string;
	bool _bool = false;
	float _float = 0.0f;
	wxFileName _path;
	eKind _kind = kNone;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_T_FIELD_VALUE_H
