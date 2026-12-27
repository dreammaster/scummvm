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

#include <cstdio>
#include <vector>

#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TCharHolder;
class TLink;
class TSprite;
struct TTextLanguage;

extern TMemoryBuffer membuf;
extern unsigned long offset;
/** Set when a read ran past the end of the buffer (the original has no check
 *  and would read garbage); the loaders report failure if it is set. */
extern bool g_binaryReadOverrun;
/** Offset / length of the buffer, updated while loading. */
extern float X_LoadProgress;

/** One node of the schema tree at the head of a file. */
struct bin_structure {
	unsigned short id = 0;
	std::vector<bin_structure> children;
};

/** Reads one node (and its children) at the cursor; false if the data is
 *  invalid (id > 0x3AB or more than 999 children). */
bool make_structure(bin_structure &out);

void load(int &value, std::FILE *file);
void load(long &value, std::FILE *file);
void load(bool &value, std::FILE *file);
void load(char &value, std::FILE *file);
void load(float &value, std::FILE *file);
void load(TCharHolder &value, std::FILE *file);
void load(wxPoint &value, std::FILE *file);
void load(wxRect &value, std::FILE *file);
void load(TSprite &value, std::FILE *file);
void load(TLink &value, int field, std::FILE *file);
void load(std::vector<TLink> &values, int field, std::FILE *file);
void load(std::vector<wxRect> &values, std::FILE *file);
void load(std::vector<wxPoint> &values, std::FILE *file);
void load(std::vector<TSprite> &values, std::FILE *file);
void load(std::vector<TCharHolder> &values, std::FILE *file);
void load(std::vector<float> &values, std::FILE *file);
void load(std::vector<int> &values, std::FILE *file);
void load(std::vector<bool> &values, std::FILE *file);
void load(std::vector<TTextLanguage> &values, std::FILE *file);

/** Reads a value of the given eTypeData kind into `data` (the field's
 *  storage); `field` is the field's description id (links need it). */
void loadObject(std::FILE *file, void *data, int type, int field);

/** The writing side: everything is appended to `membuf`. */
void writeStructure(bin_structure &structure, std::FILE *file);
void savec(const wxString &value, std::FILE *file);
void save(int value, std::FILE *file);
void save(long value, std::FILE *file);
void save(char value, std::FILE *file);
void save(bool value, std::FILE *file);
void save(float value, std::FILE *file);
void save(const wxString &value, std::FILE *file);
void save(TCharHolder &value, std::FILE *file);
void save(wxFileName &value, std::FILE *file);
void save(const wxPoint &value, std::FILE *file);
void save(wxRect &value, std::FILE *file);
void save(TSprite &value, std::FILE *file);
void save(TLink &value, std::FILE *file);
void save(std::vector<TLink> &values, std::FILE *file);
void save(std::vector<wxRect> &values, std::FILE *file);
void save(std::vector<wxPoint> &values, std::FILE *file);
void save(std::vector<TSprite> &values, std::FILE *file);
void save(std::vector<TCharHolder> &values, std::FILE *file);
void save(std::vector<float> &values, std::FILE *file);
void save(std::vector<int> &values, std::FILE *file);
void save(std::vector<bool> &values, std::FILE *file);
void save(std::vector<wxString> &values, std::FILE *file);
void save(std::vector<TTextLanguage> &values, std::FILE *file);
/** Writes a value of the given eTypeData kind from `data` (the field's storage). */
void saveObject(std::FILE *file, void *data, int type);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_BINARY_PROJECT_READER_H
