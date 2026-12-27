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

#ifndef VISIONNAIRE_BASELIB_FILE_H
#define VISIONNAIRE_BASELIB_FILE_H

#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

// Content-flag bits. Named for their observed role; the original's own CONTENTFLAG_* names are known only for
// the one in an assert string.
enum TFileContentFlags {
	kContentCompressed = 1,
	kContentEncrypted = 2,
	// The first 0x12C bytes (a composed file's header) are encrypted even if
	// the rest isn't - the original's "CONTENTFLAG_ENCRYPTED_HEADER".
	kContentEncryptedHeader = 4,
	kContentPNGHeaderEncrypted = 8,
	kContentCompressedChunks = 0x10
};

class TFile {
public:
	TFile();
	virtual ~TFile();

	// Seek within the window (wxFromStart = 0, wxFromCurrent = 1, wxFromEnd =
	// 2; any other mode just re-seeks to the current position). Fails if the
	// file isn't open.
	bool Seek(unsigned long offset, int mode);

	void SetContentFlags(long flags) {
		_contentFlags = flags;
	}
	void SetUncompressedLength(long length) {
		_uncompressedLength = length;
	}
	long GetUncompressedLength() const {
		return _uncompressedLength;
	}
	bool IsContentCompressed() const {
		return (_contentFlags & kContentCompressed) != 0;
	}
	bool IsContentCompressedChunks() const {
		return (_contentFlags & kContentCompressedChunks) != 0;
	}
	bool IsContentEncrypted() const {
		return (_contentFlags & kContentEncrypted) != 0;
	}
	bool IsPNGHeaderEncrypted() const {
		return (_contentFlags & kContentPNGHeaderEncrypted) != 0;
	}

	// The file's last-modified time in milliseconds since the epoch (the raw
	// value inside a wxDateTime), or 0 if it can't be read. Static in effect
	// - the body never touches `this`.
	static long long GetFileTime(const wxFileName &path);

	bool OpenRead(const wxFileName &path);
	// Opens `composedFile` and positions at `offset`; the window is the
	// `length` bytes from there. `name` is the entry's name.
	bool OpenReadFromComposedFile(const wxFileName &composedFile, const wxString &name, long offset, long length);
	bool OpenWrite(const wxFileName &path);
	void Close();
	bool IsOpened() const;
	bool Eof() const;

	const wxFile &GetFilePointer() const {
		return _file;
	}
	long GetFileLength() const {
		return static_cast<long>(_length);
	}
	long GetCurrentPos() const;
	const wxFileName &GetPath() const {
		return _path;
	}
	void SetOriginalPath(const wxFileName &path);
	const wxFileName &GetOriginalPath() const {
		return _originalPath;
	}

	// Reads the first 0x12C (300) bytes of `path`, XOR-decrypts them in place via the real
	// TMemoryBuffer::Decrypt() cipher keyed by `key`, then writes them straight back - decrypting (or, since the
	// cipher is its own inverse, equally encrypting) a composed-file's on-disk header.
	bool DecryptHeader(const wxFileName &path, const wxString &key);
	// A pure tail call to DecryptHeader() - the cipher is its own inverse, so encryption and decryption are the
	// same operation.
	bool EncryptHeader(const wxFileName &path, const wxString &key) {
		return DecryptHeader(path, key);
	}

	// Copies this file's window out to an existing file (opened read-write),
	// 512 KiB at a time.
	bool WriteToFile(const wxFileName &path);
	// Reads up to `size` bytes (the whole window if 0 or more than is left)
	// into `buffer`, 512 KiB at a time; returns how many were read.
	unsigned long ReadToBuf(TMemoryBuffer &buffer, unsigned long size);
	unsigned long WriteFromBuf(const TMemoryBuffer &buffer, bool keepPosition);

	// Fixed-size reads (clamped to the window); true only if every byte was read. The 2-and 4-byte ones are
	// big-endian.
	bool ReadByte(char &out);
	bool ReadByte(unsigned char &out);
	bool ReadShort(short &out);
	bool ReadShort(unsigned short &out);
	bool ReadLong(long &out);
	bool ReadLong(unsigned long &out);
	unsigned long ReadMem(void *dest, unsigned long size);

	// Appends the contents of `source` to this (write-mode) file the way the composed-file writer needs, and
	// reports the bytes the entry takes in `outLength`. `flags` is a TFileContentFlags mask
	bool PasteFile(const wxFileName &source, const wxString &password, long flags, unsigned long &outLength);
	// The same for data already in memory (always whole, never chunked).
	bool PasteData(TMemoryBuffer &data, const wxString &password, long flags, unsigned long &outLength);

protected:
	// Reads up to `size` bytes at the window position, clamped to the window;
	// advances the position if the file is open. Returns the byte count (0 if
	// nothing can be read).
	unsigned long readClamped(void *dest, unsigned long size);

	wxFile _file;
	wxFileName _path;
	wxFileName _originalPath;
	int _flag30 = 0;
	int _mode = 0;
	long long _contentFlags = 0;
	long long _start = 0;
	long long _position = 0;
	long long _length = -1;
	long long _uncompressedLength = 0;
	wxString _composedName;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_FILE_H
