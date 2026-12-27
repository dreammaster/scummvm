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

#include "visionnaire/baselib/t_field_value.h"

#include <clocale>
#include <cstdio>

namespace Visionnaire {

TFieldValue::TFieldValue(bool value) : _bool(value), _kind(kBool) {
}

TFieldValue::TFieldValue(long value) : _int(value), _kind(kInt) {
}

TFieldValue::TFieldValue(float value) : _float(value), _kind(kFloat) {
}

TFieldValue::TFieldValue(const wxString &value) : _string(value), _kind(kString) {
}

TFieldValue::TFieldValue(const wxFileName &value) : _kind(kPath) {
	if (value.IsOk())
		_path = value;
}

TFieldValue::TFieldValue(const wxFileName &value, const wxFileName &base) : _path(value), _kind(kPath) {
	if (base.IsOk() && value.IsOk()) {
		wxFileName baseDir(base.GetFullPath().ToStdWstring());
		baseDir.NormalizePath();
		_path.MakeRelativeTo(baseDir);
	}
}

wxString TFieldValue::ToString() const {
	wxString result;

	switch (_kind) {
	case kInt: {
		wchar_t buffer[32];
		swprintf(buffer, 32, L"%ld", _int);
		return wxString(buffer);
	}
	case kBool:
		return wxString(_bool ? L"T" : L"F");
	case kFloat: {
		setlocale(LC_NUMERIC, "C");
		wchar_t buffer[64];
		swprintf(buffer, 64, L"%f", (double)_float);
		return wxString(buffer);
	}
	case kString:
		result = _string;
		break;
	case kPath:
		result = _path.GetFullPath();
		break;
	default:
		return result;
	}

	// The replacement order matters: '&' first, so the entities added by the
	// later passes aren't escaped again.
	result.Replace(L"&", L"&amp;", true);
	result.Replace(L"<", L"&lt;", true);
	result.Replace(L">", L"&gt;", true);
	result.Replace(L"\"", L"&quot;", true);
	result.Replace(L"'", L"&apos;", true);
	return result;
}

} // End of namespace Visionnaire
