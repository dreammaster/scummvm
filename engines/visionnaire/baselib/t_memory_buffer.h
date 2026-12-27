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

#ifndef VISIONNAIRE_BASELIB_T_MEMORY_BUFFER_H
#define VISIONNAIRE_BASELIB_T_MEMORY_BUFFER_H

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TMemoryBuffer {
public:
	TMemoryBuffer() = default;
	~TMemoryBuffer();

	// Frees the buffer outright (dtor's own logic).
	void ReleaseMemory();
	// Marks the buffer logically empty without freeing it.
	void ClearMemory();
	// Ensures capacity >= size, discarding any existing content (and resetting the used length to 0) only when
	// it actually has to grow; a no-op when capacity already suffices and a buffer exists.
	void Reserve(unsigned long size);
	// Ensures capacity >= size like Reserve() above, but PRESERVES existing content (memcpy on grow) and never
	// touches the used length.
	void EnsureBufferSize(unsigned long size);
	// Like Reserve(), but always resets the used length to 0 even when no reallocation was needed.
	unsigned char *Init(unsigned long size);
	/** Sets the used length (after the data was filled in directly). */
	void SetLen(unsigned long length) {
		_len = length;
	}

	// Appends `size` bytes, growing the buffer when needed.
	void AppendData(const void *data, unsigned long size);
	void AppendByte(unsigned char value);

	unsigned char *GetData() {
		return _data;
	}
	const unsigned char *GetData() const {
		return _data;
	}
	unsigned long GetLen() const {
		return _len;
	}

	// byte-for-byte identical growth logic to AppendByte() above, just returning *this for chaining.
	TMemoryBuffer &operator<<(char value);
	// Appends strlen(value) bytes - no null terminator.
	TMemoryBuffer &operator<<(const char *value);
	TMemoryBuffer &operator<<(unsigned char value);
	// The numeric overloads append BIG-ENDIAN bytes - 2 for short/unsigned short, 4 for long/unsigned long (only
	// the low 32 bits of the 64-bit `long`).
	TMemoryBuffer &operator<<(short value);
	TMemoryBuffer &operator<<(unsigned short value);
	TMemoryBuffer &operator<<(long value);
	TMemoryBuffer &operator<<(unsigned long value);
	// narrow-converts via GetFullPath() + mb_str(), then appends like operator<<(const char*) - no length
	// prefix, no terminator.
	TMemoryBuffer &operator<<(const wxFileName &value);
	TMemoryBuffer &operator<<(const wxString &value);
	// narrow-converts, appends a 2-byte big-endian length prefix (via the same logic as operator<<(short)), then
	// the raw narrow bytes (no terminator).
	void AppendStringWithLen(const wxString &value);

	bool Uncompress(TMemoryBuffer &dest, long expectedSize);
	bool Uncompress(long expectedSize);
	bool Compress();

	// A no-op returning true when `key` is empty.
	bool Decrypt(const wxString &key, unsigned long *cursor, unsigned long offset);
	// Just calls Decrypt() (XOR is its own inverse) and always returns true.
	bool Encrypt(const wxString &key, unsigned long *cursor, unsigned long offset);

private:
	void growForAppend(unsigned long extraBytes);

	unsigned char *_data = nullptr;
	unsigned long _len = 0;
	unsigned long _capacity = 0;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_T_MEMORY_BUFFER_H
