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

#include "visionnaire/baselib/xml_dom.h"

namespace Visionnaire {

class XmlParser {
public:
	XmlParser(XmlDocument &document, const char *text, XmlParseError &error) : _document(document), _begin(text),
		_text(text), _error(error) {
	}

	void Parse();

private:
	XmlDocument &_document;
	const char *_begin;
	const char *_text;
	XmlParseError &_error;

	// The first error stays; each caller stops when there is one
	void fail(const char *what) {
		if (!_error.what) {
			_error.what = what;
			_error.position = (size_t)(_text - _begin);
		}
	}
	bool failed() const {
		return _error.what != nullptr;
	}
	static bool isWhitespace(char c) {
		return c == ' ' || c == '\n' || c == '\r' || c == '\t';
	}
	static bool isNameEnd(char c) {
		return c == 0 || isWhitespace(c) || c == '>' || c == '/';
	}
	static bool isAttributeNameEnd(char c) {
		return c == 0 || isWhitespace(c) || c == '/' || c == '<' || c == '>' || c == '=';
	}
	void skipWhitespace() {
		while (isWhitespace(*_text))
			_text++;
	}
	XmlNode *newNode();
	XmlNode *parseNode(XmlNode *parent);
	void parseContents(XmlNode *node);
	void parseAttributes(XmlNode *node);
	Common::String parseValue(char quote);
	static void appendUtf8(Common::String &out, unsigned long code);
	void skipUntil(const char *end);
};

XmlNode *XmlParser::newNode() {
	_document._nodes.push_back(Common::SharedPtr<XmlNode>(new XmlNode()));
	return _document._nodes.back().get();
}

void XmlParser::appendUtf8(Common::String &out, unsigned long code) {
	if (code < 0x80) {
		out += (char)code;
	} else if (code < 0x800) {
		out += (char)(0xC0 | (code >> 6));
		out += (char)(0x80 | (code & 0x3F));
	} else if (code < 0x10000) {
		out += (char)(0xE0 | (code >> 12));
		out += (char)(0x80 | ((code >> 6) & 0x3F));
		out += (char)(0x80 | (code & 0x3F));
	} else {
		out += (char)(0xF0 | (code >> 18));
		out += (char)(0x80 | ((code >> 12) & 0x3F));
		out += (char)(0x80 | ((code >> 6) & 0x3F));
		out += (char)(0x80 | (code & 0x3F));
	}
}

void XmlParser::skipUntil(const char *end) {
	size_t length = strlen(end);

	while (*_text && strncmp(_text, end, length) != 0)
		_text++;
	if (!*_text) {
		fail("unexpected end of data");
		return;
	}
	_text += length;
}

// The value of an attribute up to the closing quote, with the character references replaced.
Common::String XmlParser::parseValue(char quote) {
	Common::String value;

	while (*_text && *_text != quote) {
		if (*_text != '&') {
			value += *_text++;
			continue;
		}

		const char *at = _text + 1;

		if (strncmp(at, "amp;", 4) == 0) {
			value += '&';
			_text += 5;
		} else if (strncmp(at, "apos;", 5) == 0) {
			value += '\'';
			_text += 6;
		} else if (strncmp(at, "quot;", 5) == 0) {
			value += '"';
			_text += 6;
		} else if (strncmp(at, "lt;", 3) == 0) {
			value += '<';
			_text += 4;
		} else if (strncmp(at, "gt;", 3) == 0) {
			value += '>';
			_text += 4;
		} else if (*at == '#') {
			unsigned long code = 0;
			bool hex = at[1] == 'x';
			const char *digits = at + (hex ? 2 : 1);
			const char *p = digits;

			for (;; p++) {
				int digit;

				if (*p >= '0' && *p <= '9')
					digit = *p - '0';
				else if (hex && *p >= 'a' && *p <= 'f')
					digit = *p - 'a' + 10;
				else if (hex && *p >= 'A' && *p <= 'F')
					digit = *p - 'A' + 10;
				else
					break;
				code = code * (hex ? 16 : 10) + digit;
			}
			if (p == digits || *p != ';') {
				fail("invalid numeric character entity");
				return value;
			}
			appendUtf8(value, code);
			_text = p + 1;
		} else {
			value += *_text++;
		}
	}
	return value;
}

void XmlParser::parseAttributes(XmlNode *node) {
	XmlAttribute *last = nullptr;

	skipWhitespace();
	while (!isAttributeNameEnd(*_text)) {
		const char *start = _text;

		while (!isAttributeNameEnd(*_text))
			_text++;
		node->attributes.push_back(Common::SharedPtr<XmlAttribute>(new XmlAttribute()));

		XmlAttribute *attribute = node->attributes.back().get();

		attribute->name = Common::String(start, _text - start);
		if (last)
			last->next = attribute;
		else
			node->firstAttribute = attribute;
		last = attribute;

		skipWhitespace();
		if (*_text != '=') {
			fail("expected =");
			return;
		}
		_text++;
		skipWhitespace();

		char quote = *_text;

		if (quote != '\'' && quote != '"') {
			fail("expected ' or \"");
			return;
		}
		_text++;
		attribute->value = parseValue(quote);
		if (failed())
			return;
		if (*_text != quote) {
			fail("expected ' or \"");
			return;
		}
		_text++;
		skipWhitespace();
	}
}

// What follows "<": an element, or something that has no node (declaration, comment, doctype), or a CDATA section.
XmlNode *XmlParser::parseNode(XmlNode *parent) {
	if (*_text == '?') {
		skipUntil("?>");
		return nullptr;
	}

	if (*_text == '!') {
		if (strncmp(_text, "!--", 3) == 0) {
			skipUntil("-->");
			return nullptr;
		}
		if (strncmp(_text, "![CDATA[", 8) == 0) {
			_text += 8;

			const char *start = _text;

			skipUntil("]]>");
			if (failed())
				return nullptr;

			XmlNode *data = newNode();

			data->isData = true;
			data->namePos = start - _begin;
			data->value = Common::String(start, _text - 3 - start);
			return data;
		}

		// a doctype: up to the matching ">" (it can have a bracketed part with ">" in it)
		int depth = 1;

		_text++;
		while (depth > 0) {
			if (!*_text) {
				fail("unexpected end of data");
				return nullptr;
			}
			if (*_text == '[')
				depth++;
			else if (*_text == ']')
				depth--;
			else if (*_text == '>' && depth == 1)
				break;
			_text++;
		}
		_text++;
		return nullptr;
	}

	XmlNode *node = newNode();
	const char *start = _text;

	(void)parent;
	while (!isNameEnd(*_text))
		_text++;
	if (_text == start) {
		fail("expected element name");
		return node;
	}
	node->name = Common::String(start, _text - start);
	node->namePos = start - _begin;

	parseAttributes(node);
	if (failed())
		return node;

	if (*_text == '>') {
		_text++;
		parseContents(node);
	} else if (*_text == '/') {
		_text++;
		if (*_text != '>') {
			fail("expected >");
			return node;
		}
		_text++;
	} else {
		fail("expected >");
	}
	return node;
}

void XmlParser::parseContents(XmlNode *node) {
	XmlNode *last = nullptr;

	for (;;) {
		const char *contentsStart = _text;

		skipWhitespace();

		if (*_text == '<') {
			if (_text[1] == '/') {
				_text += 2;

				const char *start = _text;

				while (!isNameEnd(*_text))
					_text++;
				if (node->name.size() != (size_t)(_text - start) || strncmp(node->name.c_str(), start, _text - start) != 0) {
					fail("invalid closing tag name");
					return;
				}
				skipWhitespace();
				if (*_text != '>') {
					fail("expected >");
					return;
				}
				_text++;
				return;
			}

			_text++;

			XmlNode *child = parseNode(node);

			if (failed())
				return;
			if (child) {
				if (last)
					last->next = child;
				else
					node->firstChild = child;
				last = child;
			}
		} else if (!*_text) {
			fail("unexpected end of data");
			return;
		} else {
			// text: a data node with no name (the leading white space is part of it)
			const char *start = contentsStart;

			while (*_text && *_text != '<')
				_text++;

			XmlNode *data = newNode();

			data->isData = true;
			data->namePos = start - _begin;
			data->value = Common::String(start, _text - start);
			if (last)
				last->next = data;
			else
				node->firstChild = data;
			last = data;
		}
	}
}

void XmlParser::Parse() {
	// (a byte order mark)
	if ((uint8)_text[0] == 0xEF && (uint8)_text[1] == 0xBB && (uint8)_text[2] == 0xBF)
		_text += 3;

	XmlNode *last = nullptr;

	for (;;) {
		skipWhitespace();
		if (!*_text)
			break;
		if (*_text != '<') {
			fail("expected <");
			return;
		}
		_text++;

		XmlNode *node = parseNode(nullptr);

		if (failed())
			return;
		if (node) {
			if (last)
				last->next = node;
			else
				_document._firstNode = node;
			last = node;
		}
	}
}

bool XmlDocument::Parse(const char *text, XmlParseError &error) {
	Clear();
	error = XmlParseError();
	XmlParser(*this, text, error).Parse();

	if (!error.what)
		return true;

	Clear();
	return false;
}

void XmlDocument::Clear() {
	_firstNode = nullptr;
	_nodes.clear();
}

} // End of namespace Visionnaire
