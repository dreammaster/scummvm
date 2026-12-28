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

#ifndef VISIONNAIRE_BASELIB_XML_DOM_H
#define VISIONNAIRE_BASELIB_XML_DOM_H

// A small XML document, standing in for rapidxml (the third-party library the original's TXMLProjectReader
// parses with, rapidxml::xml_document<char>::parse<0>).

#include "common/std/vector.h"
#include "common/str.h"
#include "common/ptr.h"

namespace Visionnaire {

struct XmlAttribute {
	Common::String name;
	Common::String value;
	XmlAttribute *next = nullptr;
};

struct XmlNode {
	Common::String name;       ///< empty for a data node
	Common::String value;      ///< the text of a data node
	size_t namePos = 0;     ///< where the name starts in the text that was parsed (for the progress of the load)
	bool isData = false;
	XmlNode *firstChild = nullptr;
	XmlNode *next = nullptr;
	XmlAttribute *firstAttribute = nullptr;

	Std::vector<Common::SharedPtr<XmlAttribute> > attributes;
};

struct XmlParseError {
	const char *what = nullptr;
	size_t position = 0;
};

class XmlDocument {
public:
	/** Parses the NUL terminated text; replaces the document. False and the error if it is not well-formed. */
	bool Parse(const char *text, XmlParseError &error);
	/** The first element of the document (null if it has none). */
	XmlNode *GetFirstNode() const {
		return _firstNode;
	}
	void Clear();

private:
	friend class XmlParser;

	Std::vector<Common::SharedPtr<XmlNode> > _nodes;
	XmlNode *_firstNode = nullptr;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_XML_DOM_H
