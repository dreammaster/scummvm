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

#ifndef VISIONNAIRE_BASELIB_MEM_FILE_H
#define VISIONNAIRE_BASELIB_MEM_FILE_H

namespace Visionnaire {

class TMemoryFile {
public:
	TMemoryFile() = default;
	~TMemoryFile();

	TMemoryFile(const TMemoryFile &) = delete;
	TMemoryFile &operator=(const TMemoryFile &) = delete;

	// Asserts m_pData is non-null, logging a (real, if terse - just "A") warning first if it isn't and logging
	// is verbose; returns it either way.
	unsigned char *GetBuffer();
	unsigned long GetSize() const {
		return _size;
	}
	// Frees the buffer without reallocating.
	void ReleaseMemory();
	// Grows the buffer to at least `size` bytes, discarding any existing contents; returns whether a buffer
	// exists afterward (always true after a successful grow, or reflects the existing buffer's presence if
	// already large enough).
	bool Reserve(long size);
	// Gives up ownership of the buffer without freeing it - the caller is expected to have already taken the
	// pointer via GetBuffer().
	void DetachBuffer();

private:
	unsigned char *_data = nullptr;
	unsigned long _size = 0;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_MEM_FILE_H
