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

#ifndef VISIONNAIRE_BASELIB_T_CHAR_HOLDER_H
#define VISIONNAIRE_BASELIB_T_CHAR_HOLDER_H

#include "visionnaire/stubs/wx_stub.h"

namespace Visionnaire {

class TCharHolder {
public:
	TCharHolder() = default;
	TCharHolder(const TCharHolder &other);
	// narrow-converts via wxString::mb_str() before copying, exactly like the wxString overload below.
	explicit TCharHolder(const wchar_t *value);
	explicit TCharHolder(const char *value);
	TCharHolder(const char *first, const char *last);
	explicit TCharHolder(const wxFileName &value);
	explicit TCharHolder(const wxString &value);
	~TCharHolder();

	// Replaces the contents with a copy of the null-terminated string, same shape as operator=(const char*)
	// below.
	void copy(const char *value);
	// Replaces the contents with an exact `length`-byte copy (no implied/added terminator), same shape as the
	// copy constructor's payload copy.
	void copy(const char *value, int length);
	// Discards any existing contents and allocates a fresh, uninitialized `size`-byte buffer (or frees and
	// clears outright when `size == 0`) - a raw reservation, not a content-preserving resize.
	void resize(unsigned long size);
	unsigned long size() const {
		return _size;
	}
	// True iff a buffer is currently held (see the class's null/empty invariant above).
	bool IsOk() const {
		return _size != 0;
	}

	// The stored bytes, UTF-8-decoded into a wxString (empty when unset).
	wxString GetFullPath() const;
	wxString GetFullPath(int format) const;

	// strcmp()-equivalent, except a null value is treated as strictly less than any non-null one (both null
	// compares equal).
	int Cmp(const TCharHolder &other) const;
	// case-insensitive counterpart of Cmp() above (tolower() per byte), same null-handling.
	int CmpNoCase(const TCharHolder &other) const;
	wxString c_str() const;
	// The raw stored bytes directly (or "" when unset) - already narrow, unlike wxString::mb_str() this needs no
	// conversion.
	const char *mb_str() const;
	// A lowercased copy, converting via wxString::MakeLower() (locale-dependent for non-ASCII bytes, matching
	// real wx) - returns a new wxString rather than modifying in place, despite the unprefixed name.
	wxString Lower() const;
	// Parses the stored bytes (UTF-8-decoded first) as a double via wxString::ToDouble(); false (and *out
	// untouched) when unset or unparseable.
	bool ToDouble(double *out) const;

	// Moves `other`'s buffer into this (freeing this's own first), leaving `other` empty - a move-assign, not a
	// symmetric swap despite the name.
	void exchange(TCharHolder &other);
	TCharHolder &operator=(const char *value);
	TCharHolder &operator=(const wxFileName &value);
	TCharHolder &operator=(const TCharHolder &other);
	void Assign(const char *first, const char *last);
	// narrow-converts then copies as a null-terminated string, same shape as operator=(const char*).
	void Assign(const wxString &value);

	// Equality via Cmp() semantics (fast-pathing on a stored-size mismatch before ever calling strcmp).
	bool operator==(const TCharHolder &other) const;
	// narrow-converts `other` first, then compares byte-for-byte with the same null-is-never-equal rule.
	bool operator==(const wxString &other) const;
	bool operator==(const wchar_t *other) const;
	// Compares directly against a raw C string, where a literal nullptr `other` counts as "no value" too (unlike
	// the TCharHolder/wxString overloads, whose argument can never itself be null).
	bool operator==(const char *other) const;
	bool operator!=(const TCharHolder &other) const;
	// byte-for-byte identical to operator==(const TCharHolder&) - a differently-named alias for the same
	// case-sensitive comparison.
	bool SameAs(const TCharHolder &other) const;

	operator wxString() const;
	// Like GetFullPath(), but through an actual wxFileName, additionally calling wxFileName::NormalizePath() on
	// the result.
	operator wxFileName() const;

private:
	void assignCString(const char *value);

	char *_data = nullptr;
	unsigned long _size = 0;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_T_CHAR_HOLDER_H
