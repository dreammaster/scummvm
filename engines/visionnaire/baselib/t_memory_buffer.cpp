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

#include "common/compression/deflate.h"
#include "common/endian.h"
#include "common/md5.h"
#include "common/memstream.h"

#include "visionnaire/baselib/t_memory_buffer.h"

#include "visionnaire/vsplayer/main/app_globals.h"

namespace Visionnaire {

TMemoryBuffer::~TMemoryBuffer() {
	delete[] _data;
}

void TMemoryBuffer::ReleaseMemory() {
	delete[] _data;
	_data = nullptr;
	_len = 0;
	_capacity = 0;
}

void TMemoryBuffer::ClearMemory() {
	_len = 0;
}

void TMemoryBuffer::Reserve(unsigned long size) {
	if (_capacity < size || !_data) {
		delete[] _data;
		_data = new unsigned char[size];
		_capacity = size;
		_len = 0;
	}
}

void TMemoryBuffer::EnsureBufferSize(unsigned long size) {
	if (_capacity < size) {
		unsigned char *newData = new unsigned char[size];
		if (_data && _len != 0)
			memcpy(newData, _data, _len);
		delete[] _data;
		_data = newData;
		_capacity = size;
	} else if (!_data) {
		_data = new unsigned char[size];
		_capacity = size;
	}
}

unsigned char *TMemoryBuffer::Init(unsigned long size) {
	if (_capacity < size || !_data) {
		delete[] _data;
		_data = new unsigned char[size];
		_capacity = size;
	}
	_len = 0;
	return _data;
}

void TMemoryBuffer::growForAppend(unsigned long extraBytes) {
	unsigned long newLen = _len + extraBytes;
	if (newLen > _capacity || !_data) {
		unsigned long newCapacity = newLen + 0x400000;
		unsigned char *newData = new unsigned char[newCapacity];
		if (_data && _len != 0)
			memcpy(newData, _data, _len);
		delete[] _data;
		_data = newData;
		_capacity = newCapacity;
	}
}

void TMemoryBuffer::AppendData(const void *data, unsigned long size) {
	growForAppend(size);
	if (size != 0)
		memcpy(_data + _len, data, size);
	_len += size;
}

void TMemoryBuffer::AppendByte(unsigned char value) {
	growForAppend(1);
	_data[_len] = value;
	_len += 1;
}

TMemoryBuffer &TMemoryBuffer::operator<<(char value) {
	AppendByte(static_cast<unsigned char>(value));
	return *this;
}

TMemoryBuffer &TMemoryBuffer::operator<<(const char *value) {
	AppendData(value, static_cast<unsigned long>(strlen(value)));
	return *this;
}

TMemoryBuffer &TMemoryBuffer::operator<<(unsigned char value) {
	AppendByte(value);
	return *this;
}

TMemoryBuffer &TMemoryBuffer::operator<<(short value) {
	return *this << static_cast<unsigned short>(value);
}

TMemoryBuffer &TMemoryBuffer::operator<<(unsigned short value) {
	unsigned char bytes[2] = {static_cast<unsigned char>(value >> 8), static_cast<unsigned char>(value)};
	AppendData(bytes, sizeof(bytes));
	return *this;
}

TMemoryBuffer &TMemoryBuffer::operator<<(long value) {
	return *this << static_cast<unsigned long>(value);
}

TMemoryBuffer &TMemoryBuffer::operator<<(unsigned long value) {
	unsigned char bytes[4] = {static_cast<unsigned char>(value >> 24), static_cast<unsigned char>(value >> 16),
	                          static_cast<unsigned char>(value >> 8), static_cast<unsigned char>(value)};
	AppendData(bytes, sizeof(bytes));
	return *this;
}

TMemoryBuffer &TMemoryBuffer::operator<<(const wxFileName &value) {
	Common::String narrow(static_cast<const char *>(value.GetFullPath().mb_str()));
	AppendData(narrow.c_str(), static_cast<unsigned long>(narrow.size()));
	return *this;
}

TMemoryBuffer &TMemoryBuffer::operator<<(const wxString &value) {
	Common::String narrow(static_cast<const char *>(value.mb_str()));
	AppendData(narrow.c_str(), static_cast<unsigned long>(narrow.size()));
	return *this;
}

void TMemoryBuffer::AppendStringWithLen(const wxString &value) {
	Common::String narrow(static_cast<const char *>(value.mb_str()));
	*this << static_cast<short>(narrow.size());
	AppendData(narrow.c_str(), static_cast<unsigned long>(narrow.size()));
}

// ScummVM has no compressor for the zlib format, so this makes a valid stream of blocks that are not compressed.
static bool storeAsZlib(unsigned char *dest, unsigned long &destLen, const unsigned char *source, unsigned long sourceLen) {
	const unsigned long kMaxBlock = 65535;
	const unsigned long blocks = sourceLen == 0 ? 1 : (sourceLen + kMaxBlock - 1) / kMaxBlock;

	if (2 + blocks * 5 + sourceLen + 4 > destLen)
		return false;

	unsigned char *out = dest;
	uint32 a = 1, b = 0;

	*out++ = 0x78;
	*out++ = 0x01;

	for (unsigned long i = 0; i < blocks; i++) {
		const unsigned long size = MIN(sourceLen, kMaxBlock);

		*out++ = i + 1 == blocks;
		WRITE_LE_UINT16(out, size);
		WRITE_LE_UINT16(out + 2, ~size);
		out += 4;

		for (unsigned long k = 0; k < size; k++) {
			a = (a + source[k]) % 65521;
			b = (b + a) % 65521;
			*out++ = source[k];
		}

		source += size;
		sourceLen -= size;
	}

	WRITE_BE_UINT32(out, (b << 16) | a);
	destLen = out + 4 - dest;
	return true;
}

// Decompresses this buffer's contents into `dest`, whose buffer is first replaced by a fresh `expectedSize`-byte
// one if it's smaller than that.
bool TMemoryBuffer::Uncompress(TMemoryBuffer &dest, long expectedSize) {
	unsigned long wanted = static_cast<unsigned long>(expectedSize);
	if (wanted > dest._capacity || !dest._data) {
		delete[] dest._data;
		dest._data = new unsigned char[wanted];
		dest._len = 0;
		dest._capacity = wanted;
	}

	unsigned long outLength = wanted;
	if (Common::inflateZlib(dest._data, &outLength, _data, _len))
		return true;

	if (wxLog::loglevel >= 0)
		wxLog::logexpanded("Could not uncompress the data");
	return false;
}

// Decompresses in place into a new `expectedSize`-byte buffer; on failure the old contents are kept.
bool TMemoryBuffer::Uncompress(long expectedSize) {
	unsigned long outLength = static_cast<unsigned long>(expectedSize);
	unsigned char *out = new unsigned char[outLength];
	if (Common::inflateZlib(out, &outLength, _data, _len)) {
		delete[] _data;
		_data = out;
		_len = outLength;
		_capacity = outLength;
		return true;
	}

	if (wxLog::loglevel >= 0)
		wxLog::logexpanded("Could not uncompress the data");
	delete[] out;
	return false;
}

// Into a buffer of zlib's own worst-case size (len * 1.001 + 12); the compressed bytes replace
// this buffer's contents.
bool TMemoryBuffer::Compress() {
	unsigned long outLength = static_cast<unsigned long>(static_cast<int>(static_cast<double>(_len) * 1.001)) + 12;
	unsigned char *out = new unsigned char[outLength];
	if (storeAsZlib(out, outLength, _data, _len)) {
		delete[] _data;
		_data = out;
		_len = outLength;
		_capacity = outLength;
		return true;
	}

	if (wxLog::loglevel >= 0)
		wxLog::logexpanded("Could not compress the data");
	delete[] out;
	return false;
}

// The bytes are XORed with the first 16 characters of the text of the MD5 of the key, over and over.
bool TMemoryBuffer::Decrypt(const wxString &key, unsigned long *cursor, unsigned long offset) {
	if (key.IsEmpty())
		return true;

	// The build of 2009 hashes the key as UTF-16, the later ones as narrow text
	Common::String narrowKey = key.mb_str().c_str();
	Common::Array<byte> wideKey;
	const byte *keyData = reinterpret_cast<const byte *>(narrowKey.c_str());
	uint32 keySize = narrowKey.size();

	if (g_engineVersion == EngineVersion::k2009) {
		for (uint32 c : key.ToU32String()) {
			wideKey.push_back(c & 0xFF);
			wideKey.push_back((c >> 8) & 0xFF);
		}

		keyData = wideKey.data();
		keySize = wideKey.size();
	}

	Common::MemoryReadStream keyStream(keyData, keySize);
	const Common::String digest = Common::computeStreamMD5AsString(keyStream);

	unsigned char *target = _data + offset;
	unsigned long count = cursor ? *cursor : 0;
	const char *next = digest.c_str();

	for (unsigned long i = 0; i < _len; i++) {
		if (count == 16) {
			next = digest.c_str();
			count = 1;
		} else {
			count++;
		}
		target[i] ^= *next++;
	}
	if (cursor)
		*cursor = count;

	return true;
}

bool TMemoryBuffer::Encrypt(const wxString &key, unsigned long *cursor, unsigned long offset) {
	Decrypt(key, cursor, offset);
	return true;
}

} // End of namespace Visionnaire
