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

#include "visionnaire/datastruct/ved_file.h"

namespace Visionnaire {

void TVedFile::CheckBinary() {
	if (_isBinary)
		return;

	char magic[4] = {0, 0, 0, 0};
	ReadByte(magic[0]);
	ReadByte(magic[1]);
	ReadByte(magic[2]);
	ReadByte(magic[3]);
	if (magic[0] == 'V' && magic[1] == 'B' && magic[2] == 'I' && magic[3] == 'N')
		_isBinary = true;

	if (_mode != 0) {
		_position = 0;
		_file.Seek(static_cast<unsigned long>(_start), 0);
	}
}

bool TVedFile::GetVersionOk(int versionIn, int versionOut) const {
	int version;
	if (_mode == 2)
		version = _writeVersion;
	else if (_mode <= 1)
		version = _readVersion;
	else
		return false;

	if (version < versionIn)
		return false;
	return version < versionOut || versionOut == -1;
}

} // End of namespace Visionnaire
