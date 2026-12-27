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

#ifndef VISIONNAIRE_DATASTRUCT_VED_FILE_H
#define VISIONNAIRE_DATASTRUCT_VED_FILE_H

#include "visionnaire/baselib/file.h"

namespace Visionnaire {

class TVedFile : public TFile {
public:
	TVedFile() = default;
	~TVedFile() override = default;

	void SetReferencePath(const wxFileName &path) {
		_referencePath = path;
	}
	// Sets the version a file being read (first) / written (second) is in.
	void SetVersion(int readVersion, int writeVersion) {
		_readVersion = readVersion;
		_writeVersion = writeVersion;
	}
	bool IsBinary() const {
		return _isBinary;
	}
	// Reads the first four bytes: "VBIN" marks a binary project. The file is
	// rewound to its window's start either way (if it's open).
	void CheckBinary();
	// Whether a field/type that exists from file version `versionIn` up to (but not including) `versionOut` (-1
	// = open-ended) is present in this file's format version: the write-side version for a file open for
	// writing, the read-side one otherwise (and never for a mode above 2).
	bool GetVersionOk(int versionIn, int versionOut) const;
	void SetSaveGame(bool saveGame) {
		_isSaveGame = saveGame;
	}
	bool IsSaveGame() const {
		return _isSaveGame;
	}

private:
	bool _isBinary = false;
	int _readVersion = -1;
	int _writeVersion = -1;
	bool _isSaveGame = false;
	wxFileName _referencePath;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_DATASTRUCT_VED_FILE_H
