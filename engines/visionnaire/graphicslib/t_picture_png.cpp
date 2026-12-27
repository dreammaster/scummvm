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

// The PNG reader of the pictures (the same as the one of the other trees of this repository).
#include "visionnaire/graphicslib/t_picture_format.h"

#include <cstdlib>
#include <cstring>
#include <vector>

#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/baselib/file.h"
#include "visionnaire/baselib/zlibShim.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

// The biggest picture the reader accepts (as the WebP reader's).
static const int kMaxSize = 19999;

static unsigned long readBigEndian(const unsigned char *p) {
	return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) | ((unsigned long)p[2] << 8) | p[3];
}

static void writeBigEndian(unsigned char *p, unsigned long value) {
	p[0] = (unsigned char)(value >> 24);
	p[1] = (unsigned char)(value >> 16);
	p[2] = (unsigned char)(value >> 8);
	p[3] = (unsigned char)value;
}

// A picture of a composed file may have the content flag "PNG header encrypted": then the width and height of the IHDR chunk (two
// big endian numbers at 0x10) are encrypted with the name of the file (see t_picture_format.h). They are decrypted in place.
static void decryptPictureHeader(TFile &file, unsigned char *at) {
	TMemoryBuffer buffer;

	buffer << (long)readBigEndian(at);
	buffer << (long)readBigEndian(at + 4);
	buffer.Decrypt(file.GetOriginalPath().GetName(), nullptr, 0);

	writeBigEndian(at, readBigEndian(buffer.GetData()));
	writeBigEndian(at + 4, readBigEndian(buffer.GetData() + 4));
	buffer.ReleaseMemory();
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

	if (size < 33 || std::memcmp(data, kSignature, 8) != 0 || std::memcmp(data + 12, "IHDR", 4) != 0)
		return false;

	_width = (int)readBigEndian(data + 16);
	_height = (int)readBigEndian(data + 20);
	_bitDepth = data[24];
	_colorType = data[25];
	_interlace = data[28];

	if (_width < 1 || _width > kMaxSize || _height < 1 || _height > kMaxSize) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded(L"error invalid size %d %d", _width, _height);
		return false;
	}

	*outWidth = _width;
	*outHeight = _height;
	return true;
}

bool TPicturePNG::ReadHeader(TFile &file, int *outWidth, int *outHeight) {
	unsigned char head[40];

	file.Seek(0, 0);
	std::memset(head, 0, sizeof(head));
	file.ReadMem(head, 33);

	if (file.IsPNGHeaderEncrypted())
		decryptPictureHeader(file, head + 0x10);

	return parse(head, 33, outWidth, outHeight);
}

// The data is the picture's file; it stays for the pixels (ReadData(picture)).
bool TPicturePNG::ReadHeader(char *data, unsigned long size, int *outWidth, int *outHeight) {
	delete[] _data;
	_data = new unsigned char[size];
	std::memcpy(_data, data, size);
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

static int paeth(int a, int b, int c) {
	int p = a + b - c;
	int pa = std::abs(p - a);
	int pb = std::abs(p - b);
	int pc = std::abs(p - c);

	if (pa <= pb && pa <= pc)
		return a;
	return (pb <= pc) ? b : c;
}

// Reads the chunks, inflates the pixels, takes the filters off and makes the RGBA picture.
bool TPicturePNG::decode(TPictureMEM &picture) {
	if (_interlace != 0) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded(L"interlaced PNG pictures are not read");
		return false;
	}

	int channels;

	switch (_colorType) {
	case 0:
		channels = 1;
		break;
	case 2:
		channels = 3;
		break;
	case 3:
		channels = 1;
		break;
	case 4:
		channels = 2;
		break;
	case 6:
		channels = 4;
		break;
	default:
		return false;
	}

	if (_bitDepth != 1 && _bitDepth != 2 && _bitDepth != 4 && _bitDepth != 8 && _bitDepth != 16)
		return false;

	std::vector<unsigned char> compressed;
	unsigned char palette[256 * 3];
	unsigned char paletteAlpha[256];
	int paletteSize = 0;
	bool hasKey = false;
	int key[3] = {0, 0, 0};

	std::memset(palette, 0, sizeof(palette));
	std::memset(paletteAlpha, 255, sizeof(paletteAlpha));

	unsigned long at = 8;

	while (at + 12 <= _size) {
		unsigned long length = readBigEndian(_data + at);
		const unsigned char *type = _data + at + 4;
		const unsigned char *body = _data + at + 8;

		if (length > _size - at - 12)
			return false;

		if (std::memcmp(type, "PLTE", 4) == 0) {
			paletteSize = (int)(length / 3);
			if (paletteSize > 256)
				paletteSize = 256;
			std::memcpy(palette, body, (size_t)paletteSize * 3);
		} else if (std::memcmp(type, "tRNS", 4) == 0) {
			if (_colorType == 3) {
				for (unsigned long i = 0; i < length && i < 256; i++)
					paletteAlpha[i] = body[i];
			} else if (_colorType == 0 && length >= 2) {
				hasKey = true;
				key[0] = (body[0] << 8) | body[1];
			} else if (_colorType == 2 && length >= 6) {
				hasKey = true;
				for (int i = 0; i < 3; i++)
					key[i] = (body[i * 2] << 8) | body[i * 2 + 1];
			}
		} else if (std::memcmp(type, "IDAT", 4) == 0) {
			compressed.insert(compressed.end(), body, body + length);
		} else if (std::memcmp(type, "IEND", 4) == 0) {
			break;
		}

		at += 12 + length;
	}

	if (compressed.size() < 6)
		return false;

	const size_t bitsPerPixel = (size_t)channels * _bitDepth;
	const size_t rowBytes = ((size_t)_width * bitsPerPixel + 7) / 8;
	const size_t step = (bitsPerPixel + 7) / 8;   // the bytes to a pixel for the filters (at least 1)
	unsigned long rawSize = (unsigned long)((rowBytes + 1) * (size_t)_height);
	std::vector<unsigned char> raw(rawSize);
	unsigned long gotSize = rawSize;

	// (a zlib stream: two bytes of header, the deflate data, four of checksum; the shim wants the whole stream)
	if (zlibUncompress(raw.data(), &gotSize, compressed.data(), (unsigned long)compressed.size()) != 0 || gotSize < rawSize)
		return false;

	unsigned char *pixels = reinterpret_cast<unsigned char *>(picture.GetMemoryData());
	size_t needed = (size_t)_width * _height * 4;

	if (!pixels || (size_t)picture.GetMemorySize() < needed)
		return false;

	std::vector<unsigned char> previous(rowBytes, 0);
	std::vector<unsigned char> row(rowBytes, 0);
	const bool premultiply = picture.IsField70();

	for (int y = 0; y < _height; y++) {
		const unsigned char *line = raw.data() + (size_t)y * (rowBytes + 1);
		int filter = line[0];

		line++;

		for (size_t i = 0; i < rowBytes; i++) {
			int left = (i >= step) ? row[i - step] : 0;
			int up = previous[i];
			int upLeft = (i >= step) ? previous[i - step] : 0;
			int value = line[i];

			switch (filter) {
			case 0:
				break;
			case 1:
				value += left;
				break;
			case 2:
				value += up;
				break;
			case 3:
				value += (left + up) / 2;
				break;
			case 4:
				value += paeth(left, up, upLeft);
				break;
			default:
				return false;
			}

			row[i] = (unsigned char)value;
		}

		unsigned char *out = pixels + (size_t)y * _width * 4;

		for (int x = 0; x < _width; x++) {
			int samples[4] = {0, 0, 0, 0};
			int maxValue = (1 << _bitDepth) - 1;

			for (int c = 0; c < channels; c++) {
				size_t index = (size_t)x * channels + c;

				if (_bitDepth == 8) {
					samples[c] = row[index];
				} else if (_bitDepth == 16) {
					samples[c] = (row[index * 2] << 8) | row[index * 2 + 1];
				} else {
					size_t bit = index * _bitDepth;
					samples[c] = (row[bit / 8] >> (8 - _bitDepth - (bit % 8))) & maxValue;
				}
			}

			int r, g, b, a = 255;

			switch (_colorType) {
			case 0:
				r = g = b = samples[0];
				if (hasKey && samples[0] == key[0])
					a = 0;
				break;
			case 2:
				r = samples[0];
				g = samples[1];
				b = samples[2];
				if (hasKey && r == key[0] && g == key[1] && b == key[2])
					a = 0;
				break;
			case 3: {
				int entry = samples[0];

				if (entry >= paletteSize)
					entry = 0;
				r = palette[entry * 3];
				g = palette[entry * 3 + 1];
				b = palette[entry * 3 + 2];
				a = paletteAlpha[entry];
				maxValue = 255;
				break;
			}
			case 4:
				r = g = b = samples[0];
				a = samples[1];
				break;
			default:
				r = samples[0];
				g = samples[1];
				b = samples[2];
				a = samples[3];
				break;
			}

			if (_colorType != 3) {
				// (to 8 bits: 16 bits keep their high byte, fewer bits are spread over the range)
				r = r * 255 / maxValue;
				g = g * 255 / maxValue;
				b = b * 255 / maxValue;
				if (_colorType == 4 || _colorType == 6)
					a = a * 255 / maxValue;
				else if (a != 255)
					a = 0;
			}

			if (premultiply) {
				r = r * a / 255;
				g = g * a / 255;
				b = b * a / 255;
			}

			out[x * 4] = (unsigned char)r;
			out[x * 4 + 1] = (unsigned char)g;
			out[x * 4 + 2] = (unsigned char)b;
			out[x * 4 + 3] = (unsigned char)a;
		}

		previous = row;
	}

	return true;
}

} // End of namespace Visionnaire
