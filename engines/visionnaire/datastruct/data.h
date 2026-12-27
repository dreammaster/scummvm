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

#ifndef VISIONNAIRE_DATASTRUCT_DATA_H
#define VISIONNAIRE_DATASTRUCT_DATA_H

#include "common/std/vector.h"
#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/baselib/t_text_language.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/datastruct/link.h"
#include "visionnaire/datastruct/type.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TDataGroup;
class TProjectFileWriter;
class TVisionaire;

// The typed views of a value's address. A null address is reported (logged and
// asserted) and answered with a shared, freshly emptied dummy value instead.
int &GetRefInt(const void *value);
float &GetRefFloat(const void *value);
bool &GetRefBool(const void *value);
TCharHolder &GetRefString(const void *value);
TCharHolder &GetRefPath(const void *value);
wxRect &GetRefRect(const void *value);
wxPoint &GetRefPoint(const void *value);
TSprite &GetRefSprite(const void *value);
TLink &GetRefLink(const void *value);
Std::vector<TLink> &GetRefLinks(const void *value);
Std::vector<wxRect> &GetRefVRect(const void *value);
Std::vector<wxPoint> &GetRefVPoint(const void *value);
Std::vector<TCharHolder> &GetRefVPath(const void *value);
Std::vector<int> &GetRefVInt(const void *value);
Std::vector<float> &GetRefVFloat(const void *value);
Std::vector<bool> &GetRefVBool(const void *value);
Std::vector<TCharHolder> &GetRefVString(const void *value);
Std::vector<TSprite> &GetRefVSprite(const void *value);
Std::vector<TTextLanguage> &GetRefVText(const void *value);

class TData {
public:
	/** The number of bytes a field of the given kind occupies in a record's
	 *  storage (0 for an unknown kind). */
	static int GetDataSize(eTypeData type);

	/** Constructs a default value of the kind at `value` (raw memory of at
	 *  least GetDataSize() bytes). */
	static void CreateDataInstance(eTypeData type, void *value);
	/** Destroys the value at `value`. For link kinds, the links are first
	 *  unregistered from the record's visionaire (unless it's being torn
	 *  down), except parent links. */
	static void DeleteDataInstance(eTypeData type, void *value, TDataGroup *group);
	/** Resets the value to its empty state (-1 for ints, floats, points and
	 *  rects, "" for strings, false, no list elements...). */
	static void ClearDataInstance(eTypeData type, void *value);

	/** Reads an attribute's text, a [begin, end) character range, into the
	 *  value (bool/int/string/path/float kinds only). */
	static void SerializeParam(const char *begin, const char *end, eTypeData type, void *value);
	/** Writes the value as the attribute `name` (the same five kinds). */
	static void SerializeParam(TProjectFileWriter &writer, eTypeData type, int name, void *value);
	/** Writes the value as the element `name` (list, point, rect, sprite and
	 *  link kinds); always true. */
	static bool SerializeContent(TProjectFileWriter &writer, eTypeData type, int name, void *value);

	/** 0 if the two values are equal, -1 if not. Link lists are compared without regard to order. */
	static int Compare(eTypeData type, const void *a, const void *b);
	/** The same, for a stored value against a plain value of the same kind. */
	static int CompareDataWithValue(eTypeData type, const void *data, const void *value);

	/** A human-readable form: lists are joined with ", " (links with a new
	 *  line); a link is shown as the name of the object it points to, found in
	 *  `visionaire`, or "[any]"/"[empty]". */
	static wxString ToString(eTypeData type, void *value, TVisionaire *visionaire);
	/** A memory-use estimate for the value: the sizes of its strings plus, for
	 *  lists, the bytes of their elements (in the original's layout). */
	static unsigned long GetSizeMemory(eTypeData type, void *value, bool deep, TVisionaire *visionaire);
	static unsigned long SizePath(const TCharHolder &path);

	/** Copies `source` into the value at `dest`. Link kinds are not copied. */
	static void Assign(eTypeData type, void *dest, const void *source);
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_DATA_H
