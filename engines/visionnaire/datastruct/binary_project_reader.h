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

#ifndef VISIONNAIRE_DATASTRUCT_BINARY_PROJECT_READER_H
#define VISIONNAIRE_DATASTRUCT_BINARY_PROJECT_READER_H

#include "common/std/vector.h"
#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TCharHolder;
class TLink;
class TSprite;
struct TTextLanguage;

extern TMemoryBuffer *membuf;
/** Set when a read ran past the end of the buffer (the original has no check
 *  and would read garbage); the loaders report failure if it is set. */
extern bool g_binaryReadOverrun;
/** Offset / length of the buffer, updated while loading. */
extern float X_LoadProgress;

/** One node of the schema tree at the head of a file. */
struct bin_structure {
	unsigned short id = 0;
	Std::vector<bin_structure> children;
};

/** Reads one node (and its children) at the cursor; false if the data is
 *  invalid (id > 0x3AB or more than 999 children). */
bool make_structure(bin_structure &out);

void load(int &value);
void load(long &value);
void load(bool &value);
void load(char &value);
void load(float &value);
void load(TCharHolder &value);
void load(wxPoint &value);
void load(wxRect &value);
void load(TSprite &value);
void load(TLink &value, int field);
void load(Std::vector<TLink> &values, int field);
void load(Std::vector<wxRect> &values);
void load(Std::vector<wxPoint> &values);
void load(Std::vector<TSprite> &values);
void load(Std::vector<TCharHolder> &values);
void load(Std::vector<float> &values);
void load(Std::vector<int> &values);
void load(Std::vector<bool> &values);
void load(Std::vector<TTextLanguage> &values);

/** Reads a value of the given eTypeData kind into `data` (the field's
 *  storage); `field` is the field's description id (links need it). */
void loadObject(void *data, int type, int field);

/** The writing side: everything is appended to `membuf`. */
void writeStructure(bin_structure &structure);
void savec(const wxString &value);
void save(int value);
void save(long value);
void save(char value);
void save(bool value);
void save(float value);
void save(const wxString &value);
void save(TCharHolder &value);
void save(wxFileName &value);
void save(const wxPoint &value);
void save(wxRect &value);
void save(TSprite &value);
void save(TLink &value);
void save(Std::vector<TLink> &values);
void save(Std::vector<wxRect> &values);
void save(Std::vector<wxPoint> &values);
void save(Std::vector<TSprite> &values);
void save(Std::vector<TCharHolder> &values);
void save(Std::vector<float> &values);
void save(Std::vector<int> &values);
void save(Std::vector<bool> &values);
void save(Std::vector<wxString> &values);
void save(Std::vector<TTextLanguage> &values);
/** Writes a value of the given eTypeData kind from `data` (the field's storage). */
void saveObject(void *data, int type);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_BINARY_PROJECT_READER_H
