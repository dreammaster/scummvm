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

#ifndef VISIONNAIRE_BASELIB_XML_WRITER_H
#define VISIONNAIRE_BASELIB_XML_WRITER_H

#include "common/std/vector.h"
#include "visionnaire/baselib/t_char_holder.h"
#include "visionnaire/baselib/t_field_value.h"
#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/datastruct/t_sprite.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/datastruct/ved_file.h"
#include "visionnaire/baselib/t_text_language.h"

namespace Visionnaire {

class TProjectFileWriter : public TVedFile {
public:
	~TProjectFileWriter() override = default;

	virtual bool FinishWrite() = 0;
	virtual void StartTag(int name) = 0;
	virtual void StartTagWithoutAttributes(int name) = 0;
	virtual void AddAttribute(int name, int value) = 0;
	virtual void AddAttribute(int name, float value) = 0;
	virtual void AddAttribute(int name, bool value) = 0;
	virtual void AddAttribute(int name, const TFieldValue &value) = 0;
	virtual void AddAttributeS(int name, const TCharHolder &value) = 0;
	virtual void FinishAttributes(bool hasChildren) = 0;
	virtual void FinishTag(int name) = 0;
	virtual void Serialize(int name, const wxFileName &value) = 0;
	virtual void Serialize(int name, const wxPoint &value) = 0;
	virtual void Serialize(int name, const wxRect &value) = 0;
	virtual void Serialize(int name, const TSprite &value) = 0;
	virtual void Serialize(int name, const Std::vector<wxRect> &values) = 0;
	virtual void Serialize(int name, const Std::vector<TSprite> &values) = 0;
	virtual void Serialize(int name, const Std::vector<TCharHolder> &values) = 0;
	virtual void Serialize(int name, const Std::vector<wxPoint> &values) = 0;
	virtual void Serialize(int name, const Std::vector<int> &values) = 0;
	virtual void Serialize(int name, const Std::vector<float> &values) = 0;
	/** (Night of the Rabbit has a writer for it that was not read: here the values are written as a list of ints.) */
	virtual void Serialize(int name, const Std::vector<bool> &values) {
		Std::vector<int> ints;

		for (bool value : values)
			ints.push_back(value);

		Serialize(name, ints);
	}
	virtual void Serialize(int name, const Std::vector<TTextLanguage> &values) = 0;
	virtual void StartTagS(const char *name) = 0;
};

class TBufferedProjectFileWriter {
public:
	virtual const TMemoryBuffer &GetBuffer() const = 0;
	virtual TMemoryBuffer &GetBufferNonConst() = 0;
	virtual const wxFileName &GetFilePath() const = 0;

protected:
	~TBufferedProjectFileWriter() = default;
};

class TXMLWriter : public TProjectFileWriter {
public:
	TXMLWriter();
	~TXMLWriter() override;

	void StartTag(int name) override;
	void StartTagWithoutAttributes(int name) override;
	void AddAttribute(int name, int value) override;
	void AddAttribute(int name, float value) override;
	void AddAttribute(int name, bool value) override;
	void AddAttribute(int name, const TFieldValue &value) override;
	void AddAttributeS(int name, const TCharHolder &value) override;
	void FinishAttributes(bool hasChildren) override;
	void FinishTag(int name) override;
	void Serialize(int name, const wxFileName &value) override;
	void Serialize(int name, const wxPoint &value) override;
	void Serialize(int name, const wxRect &value) override;
	void Serialize(int name, const TSprite &value) override;
	void Serialize(int name, const Std::vector<wxRect> &values) override;
	void Serialize(int name, const Std::vector<TSprite> &values) override;
	void Serialize(int name, const Std::vector<TCharHolder> &values) override;
	void Serialize(int name, const Std::vector<wxPoint> &values) override;
	void Serialize(int name, const Std::vector<int> &values) override;
	void Serialize(int name, const Std::vector<float> &values) override;
	void Serialize(int name, const Std::vector<TTextLanguage> &values) override;
	void StartTagS(const char *name) override;

	void AddAttribute(int name, unsigned int value);
	void WriteXMLHeader();
	void StartTagWithoutAttributesS(const char *name);
	void AddAttributeS(const char *name, const wxString &value);
	void AddAttributeS(const char *name, const Common::String &value);
	void FinishWithContent(int name, const wxString &content);
	void FinishWithContent(const wxString &name, const wxString &content);
	void AddContent(const wxString &content);
	void FinishTagS(const char *name);

protected:
	static const int kMaxIndentationLevels = 10;

	TMemoryBuffer _buffer;
	char *_indents[kMaxIndentationLevels];
	int _indent;
};

class TXMLStringWriter : public TXMLWriter, public TBufferedProjectFileWriter {
public:
	TXMLStringWriter() = default;

	bool FinishWrite() override;
	const TMemoryBuffer &GetBuffer() const override {
		return _buffer;
	}
	TMemoryBuffer &GetBufferNonConst() override {
		return _buffer;
	}
	const wxFileName &GetFilePath() const override {
		return GetPath();
	}
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_XML_WRITER_H
