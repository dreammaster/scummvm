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

#include "visionnaire/baselib/xml_writer.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "visionnaire/baselib/t_xml_names.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

static const char *const kSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/baselib/xmlWriter.cpp";
static const char *const kIndentAssert = "Indent >= 0 && Indent < MAX_INDENTATION_LEVELS";

TXMLWriter::TXMLWriter() : _indent(0) {
	for (int i = 0; i < kMaxIndentationLevels; i++) {
		_indents[i] = new char[i + 1];
		for (int j = 0; j < i; j++)
			_indents[i][j] = '\t';
		_indents[i][i] = '\0';
	}

	_buffer.Init(0x400000);
	_buffer << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n";
}

TXMLWriter::~TXMLWriter() {
	for (int i = 0; i < kMaxIndentationLevels; i++)
		delete[] _indents[i];
}

void TXMLWriter::StartTag(int name) {
	StartTagS(TXMLNames::GetStringUtf8(name));
}

void TXMLWriter::StartTagWithoutAttributes(int name) {
	StartTag(name);
	FinishAttributes(true);
}

void TXMLWriter::StartTagWithoutAttributesS(const char *name) {
	StartTagS(name);
	FinishAttributes(true);
}

void TXMLWriter::StartTagS(const char *name) {
	x_assert((unsigned)_indent < kMaxIndentationLevels, kIndentAssert, kSourceFile, 0x43);
	_buffer << _indents[_indent] << '<' << name;
}

// ` name="value"`
void TXMLWriter::AddAttribute(int name, int value) {
	_buffer << ' ' << TXMLNames::GetStringUtf8(name) << '=' << '"' << std::to_string(value).c_str() << '"';
}

// The unsigned twin of the above.
void TXMLWriter::AddAttribute(int name, unsigned int value) {
	_buffer << ' ' << TXMLNames::GetStringUtf8(name) << '=' << '"' << std::to_string(value).c_str() << '"';
}

// Printed with "%f" in whatever the C locale currently is.
void TXMLWriter::AddAttribute(int name, float value) {
	char text[64];
	snprintf(text, sizeof(text), "%f", (double)value);
	_buffer << " " << TXMLNames::GetStringUtf8(name) << "=" << '"' << text << '"';
}

// "T" or "F".
void TXMLWriter::AddAttribute(int name, bool value) {
	_buffer << " " << TXMLNames::GetStringUtf8(name) << "=\"" << (value ? 'T' : 'F') << '"';
}

void TXMLWriter::AddAttribute(int name, const TFieldValue &value) {
	_buffer << ' ' << TXMLNames::GetStringUtf8(name) << '=' << '"';
	_buffer << value.ToString();
	_buffer << '"';
}

void TXMLWriter::AddAttributeS(int name, const TCharHolder &value) {
	_buffer << " " << TXMLNames::GetStringUtf8(name) << "=\"";

	const char *text = value.mb_str();
	if (text) {
		for (; *text; text++) {
			switch (*text) {
			case '"':
				_buffer << "&quot;";
				break;
			case '&':
				_buffer << "&amp;";
				break;
			case '\'':
				_buffer << "&apos;";
				break;
			case '<':
				_buffer << "&lt;";
				break;
			case '>':
				_buffer << "&gt;";
				break;
			default:
				_buffer << *text;
				break;
			}
		}
	}
	_buffer << '"';
}

// No escaping.
void TXMLWriter::AddAttributeS(const char *name, const wxString &value) {
	_buffer << " " << name << "=" << '"' << value << '"';
}

// No escaping.
void TXMLWriter::AddAttributeS(const char *name, const std::string &value) {
	_buffer << " " << name << "=" << '"' << value.c_str() << '"';
}

void TXMLWriter::FinishAttributes(bool hasChildren) {
	if (!hasChildren) {
		_buffer << "/>\r\n";
		return;
	}

	_buffer << ">\r\n";
	_indent++;
}

void TXMLWriter::FinishTag(int name) {
	std::string text((const char *)TXMLNames::GetString(name).mb_str());
	FinishTagS(text.c_str());
}

// Drops the indentation level, then writes the closing tag. (FinishTag() above is the same with the name looked
// up first; both carry the same assert, at line 247.)
void TXMLWriter::FinishTagS(const char *name) {
	_indent--;
	x_assert((unsigned)_indent < kMaxIndentationLevels, kIndentAssert, kSourceFile, 0xF7);
	_buffer << _indents[_indent] << "</" << name << ">\r\n";
}

// Never called.
void TXMLWriter::FinishWithContent(int name, const wxString &content) {
	_buffer << '>' << content << "</" << TXMLNames::GetString(name) << ">\r\n";
}

// Never called; same remark as above.
void TXMLWriter::FinishWithContent(const wxString &name, const wxString &content) {
	_buffer << '>' << content << "</" << name << ">\r\n";
}

void TXMLWriter::AddContent(const wxString &content) {
	x_assert((unsigned)_indent < kMaxIndentationLevels, kIndentAssert, kSourceFile, 0xE9);
	_buffer << _indents[_indent] << content << "\r\n";
}

void TXMLWriter::WriteXMLHeader() {
	_buffer << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n";
}

// Writes the path as an attribute only (no tag of its own).
void TXMLWriter::Serialize(int name, const wxFileName &value) {
	AddAttribute(name, TFieldValue(value));
}

void TXMLWriter::Serialize(int name, const wxPoint &value) {
	StartTag(name);
	AddAttribute(kX, value.x);
	AddAttribute(kY, value.y);
	FinishAttributes(false);
}

// top, left, bottom, right.
void TXMLWriter::Serialize(int name, const wxRect &value) {
	StartTag(name);
	AddAttribute(kTop, value.GetTop());
	AddAttribute(kLeft, value.GetLeft());
	AddAttribute(kBottom, value.GetBottom());
	AddAttribute(kRight, value.GetRight());
	FinishAttributes(false);
}

void TXMLWriter::Serialize(int name, const TSprite &value) {
	StartTag(name);

	TSprite nameCopy(value);
	AddAttributeS(kName, nameCopy.GetNameNonConst());
	AddAttribute(kPause, value.GetPause());

	TSprite pathCopy(value);
	AddAttributeS(kPath, pathCopy.GetPathNonConst());
	AddAttribute(kTransparency, (int)value.GetTransparency());
	if ((int)value.GetTransparency() == 1)
		AddAttribute(kTranspColor, (unsigned int)value.GetTransparentColor());

	FinishAttributes(true);
	Serialize(kPosition, value.GetPosition());
	FinishTag(name);
}

void TXMLWriter::Serialize(int name, const std::vector<wxRect> &values) {
	StartTagWithoutAttributes(name);
	for (const wxRect &rect : values)
		Serialize(kRect, rect);
	FinishTag(name);
}

void TXMLWriter::Serialize(int name, const std::vector<TSprite> &values) {
	StartTagWithoutAttributes(name);
	for (const TSprite &sprite : values)
		Serialize(kSprite, sprite);
	FinishTag(name);
}

// Each string is written as a `path` element.
void TXMLWriter::Serialize(int name, const std::vector<TCharHolder> &values) {
	StartTagWithoutAttributes(name);
	for (const TCharHolder &value : values) {
		StartTag(kPath);
		Serialize(kPath, (wxFileName)value);
		FinishAttributes(false);
	}
	FinishTag(name);
}

void TXMLWriter::Serialize(int name, const std::vector<wxPoint> &values) {
	StartTagWithoutAttributes(name);
	for (const wxPoint &point : values)
		Serialize(kPoint, point);
	FinishTag(name);
}

void TXMLWriter::Serialize(int name, const std::vector<int> &values) {
	StartTagWithoutAttributes(name);
	for (int value : values) {
		StartTag(kInt);
		AddAttribute(kInt, value);
		FinishAttributes(false);
	}
	FinishTag(name);
}

void TXMLWriter::Serialize(int name, const std::vector<float> &values) {
	StartTagWithoutAttributes(name);
	for (float value : values) {
		StartTag(kFloat);
		AddAttribute(kFloat, value);
		FinishAttributes(false);
	}
	FinishTag(name);
}

// An empty list writes nothing at all, not even the enclosing tag.
void TXMLWriter::Serialize(int name, const std::vector<TTextLanguage> &values) {
	if (values.empty())
		return;

	StartTagWithoutAttributes(name);
	for (const TTextLanguage &text : values) {
		StartTag(kText);
		AddAttributeS(kText_0x3A, text.text);
		AddAttributeS(kPath, text.audioFile);
		AddAttribute(kInt, text.languageId);
		FinishAttributes(false);
	}
	FinishTag(name);
}

// Compresses the text if the content flags ask for it, then encrypts it with the file's password.
bool TXMLStringWriter::FinishWrite() {
	if (IsContentCompressed() && !_buffer.Compress())
		return false;
	if (!IsContentEncrypted())
		return true;
	return _buffer.Encrypt(_composedName, nullptr, 0);
}

} // End of namespace Visionnaire
