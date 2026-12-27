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

#include "common/crc.h"
#include "common/memstream.h"
#include "graphics/surface.h"
#include "image/png.h"

#include "visionnaire/graphicslib/t_picture_format.h"

#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/baselib/file.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

// The biggest picture the reader accepts (as the WebP reader's).
static const int kMaxSize = 19999;

// A picture of a composed file may have the content flag "PNG header encrypted": then the width and height of the IHDR chunk (two
// big endian numbers at 0x10) are encrypted with the name of the file (see t_picture_format.h). They are decrypted in place.
static void decryptPictureHeader(TFile &file, unsigned char *at) {
	TMemoryBuffer buffer;

	buffer.AppendData(at, 8);
	buffer.Decrypt(file.GetOriginalPath().GetName(), nullptr, 0);
	memcpy(at, buffer.GetData(), 8);
}

// Whether the chunk (length, type, data and checksum) is whole; the checksum of an optional one is not looked at.
static bool isChunkValid(const unsigned char *chunk, unsigned long size) {
	if (size < 12)
		return false;

	const uint32 length = READ_BE_UINT32(chunk);

	if (length > size - 12)
		return false;

	return (chunk[4] & 0x20) || Common::CRC32().crcFast(chunk + 4, length + 4) == READ_BE_UINT32(chunk + 8 + length);
}

TPicturePNG::TPicturePNG() {
	_format = 3;
}

TPicturePNG::~TPicturePNG() {
	delete[] _data;
}

// The size and the colour type from the IHDR chunk, which is the first of the file: 8 bytes of signature, 4 of length, "IHDR", then width,
// height, depth, colour type, compression, filter, interlace.
bool TPicturePNG::parse(const unsigned char *data, unsigned long size, int *outWidth, int *outHeight) {
	static const unsigned char kSignature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};

	if (size < 33 || memcmp(data, kSignature, 8) != 0 || memcmp(data + 12, "IHDR", 4) != 0)
		return false;

	// The size is still encrypted if the name of the file is not the right one
	if (!isChunkValid(data + 8, size - 8)) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("error invalid picture header");
		return false;
	}

	_width = (int)READ_BE_UINT32(data + 16);
	_height = (int)READ_BE_UINT32(data + 20);
	_colorType = data[25];

	if (_width < 1 || _width > kMaxSize || _height < 1 || _height > kMaxSize) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("error invalid size %d %d", _width, _height);
		return false;
	}

	*outWidth = _width;
	*outHeight = _height;
	return true;
}

bool TPicturePNG::ReadHeader(TFile &file, int *outWidth, int *outHeight) {
	unsigned char head[40];

	file.Seek(0, 0);
	memset(head, 0, sizeof(head));
	file.ReadMem(head, 33);

	if (file.IsPNGHeaderEncrypted())
		decryptPictureHeader(file, head + 0x10);

	return parse(head, 33, outWidth, outHeight);
}

// The data is the picture's file; it stays for the pixels (ReadData(picture)).
bool TPicturePNG::ReadHeader(char *data, unsigned long size, int *outWidth, int *outHeight) {
	delete[] _data;
	_data = new unsigned char[size];
	memcpy(_data, data, size);
	_size = size;
	return parse(_data, _size, outWidth, outHeight);
}

bool TPicturePNG::ReadData(TFile &file, TPictureMEM &picture) {
	delete[] _data;
	file.Seek(0, 0);
	_size = (unsigned long)file.GetFileLength();
	_data = new unsigned char[_size];
	file.ReadMem(_data, (int)_size);

	if (file.IsPNGHeaderEncrypted())
		decryptPictureHeader(file, _data + 0x10);

	int width, height;

	if (!parse(_data, _size, &width, &height))
		return false;

	bool result = decode(picture);

	delete[] _data;
	_data = nullptr;
	return result;
}

bool TPicturePNG::ReadData(TPictureMEM &picture) {
	if (!_data)
		return false;

	bool result = decode(picture);

	delete[] _data;
	_data = nullptr;
	return result;
}

bool TPicturePNG::Write(const wxFileName &, TPictureMEM &, int, int, int, bool) {
	return false;
}

bool TPicturePNG::decode(TPictureMEM &picture) {
	// The decoder of ScummVM quits when the data is damaged, so that is looked for first
	unsigned long at = 8;
	bool ended = false;

	while (!ended) {
		if (at >= _size || !isChunkValid(_data + at, _size - at))
			return false;

		ended = READ_BE_UINT32(_data + at + 4) == MKTAG('I', 'E', 'N', 'D');
		at += READ_BE_UINT32(_data + at) + 12;
	}

	Common::MemoryReadStream stream(_data, _size);
	Image::PNGDecoder decoder;

	if (!decoder.loadStream(stream))
		return false;

	const Graphics::Surface &surface = *decoder.getSurface();
	const Graphics::Palette &palette = decoder.getPalette();
	byte *out = reinterpret_cast<byte *>(picture.GetMemoryData());

	if (!out || surface.w != _width || surface.h != _height || picture.GetMemorySize() < _width * _height * 4)
		return false;

	const bool premultiply = picture.IsField70();
	const int bytesPerPixel = surface.format.bytesPerPixel;

	for (int y = 0; y < _height; y++) {
		const byte *in = static_cast<const byte *>(surface.getBasePtr(0, y));

		for (int x = 0; x < _width; x++, in += bytesPerPixel, out += 4) {
			out[3] = 255;

			if (bytesPerPixel == 1) {
				palette.get(*in < palette.size() ? *in : 0, out[0], out[1], out[2]);
			} else {
				memcpy(out, in, bytesPerPixel);

				if (premultiply && out[3] != 255) {
					out[0] = out[0] * out[3] / 255;
					out[1] = out[1] * out[3] / 255;
					out[2] = out[2] * out[3] / 255;
				}
			}
		}
	}

	return true;
}

} // End of namespace Visionnaire
