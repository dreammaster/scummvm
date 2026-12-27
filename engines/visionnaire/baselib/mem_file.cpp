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

#include "common/scummsys.h"

#include "visionnaire/baselib/mem_file.h"

#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

TMemoryFile::~TMemoryFile() {
	delete[] _data;
}

unsigned char *TMemoryFile::GetBuffer() {
	x_assert(_data != nullptr, "m_pData", "src/baselib/memfile.cpp", 0x52);
	if (_data == nullptr && wxLog::loglevel >= 0)
		wxLog::logexpanded("A");
	return _data;
}

void TMemoryFile::ReleaseMemory() {
	delete[] _data;
	_data = nullptr;
	_size = 0;
}

bool TMemoryFile::Reserve(long size) {
	if (static_cast<long>(_size) >= size)
		return _data != nullptr;
	delete[] _data;
	_size = size;
	_data = new unsigned char[size];
	return true;
}

void TMemoryFile::DetachBuffer() {
	_data = nullptr;
	_size = 0;
}

} // End of namespace Visionnaire
