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

#include "visionnaire/graphicslib/t_picture_format.h"

#include "common/memstream.h"
#include "graphics/surface.h"
#include "image/webp.h"

#include "visionnaire/baselib/t_memory_buffer.h"
#include "visionnaire/baselib/file.h"
#include "visionnaire/graphicslib/t_picture_mem.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/utils/diagnostics.h"

namespace Visionnaire {

// The biggest picture the reader accepts: width and height from 1 to 19999.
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

// A picture of a composed file may have the content flag "PNG header encrypted": then the eight bytes at 0x10 of the file (two
// big endian numbers: for a WebP the size of the first chunk and the first four bytes of its data) are encrypted with the name
// of the file (see t_picture_format.h). They are decrypted in place.
void decryptPictureHeader(TFile &file, unsigned char *at) {
	TMemoryBuffer buffer;

	buffer << (long)readBigEndian(at);
	buffer << (long)readBigEndian(at + 4);
	buffer.Decrypt(file.GetOriginalPath().GetName(), nullptr, 0);

	writeBigEndian(at, readBigEndian(buffer.GetData()));
	writeBigEndian(at + 4, readBigEndian(buffer.GetData() + 4));
	buffer.ReleaseMemory();
}

TPictureWebP::TPictureWebP() {
	_format = 5;
}

TPictureWebP::~TPictureWebP() {
	CleanUp();
}

bool TPictureWebP::CleanUp() {
	delete[] _data;
	_data = nullptr;
	return true;
}

// The size of a lossy picture (a "VP8 " chunk) and of one with extended features ("VP8X") is read from the first
// 30 bytes of the file; of any other (a lossless "VP8L") libwebp reads it from the whole file, which stays in
// the format for the pixels.
bool TPictureWebP::ReadHeader(TFile &file, int *outWidth, int *outHeight) {
	unsigned char head[32];

	file.Seek(0, 0);
	memset(head, 0, sizeof(head));
	file.ReadMem(head, 30);

	if (file.IsPNGHeaderEncrypted())
		decryptPictureHeader(file, head + 0x10);

	if (memcmp(head + 12, "VP8X", 4) == 0) {
		*outWidth = (head[0x18] | (head[0x19] << 8) | (head[0x1A] << 16)) + 1;
		*outHeight = (head[0x1B] | (head[0x1C] << 8) | (head[0x1D] << 16)) + 1;
		_width = *outWidth;
		_height = *outHeight;

		if (*outWidth < 1 || *outWidth > kMaxSize || *outHeight < 1 || *outHeight > kMaxSize) {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("error invalid size %d %d", *outWidth, *outHeight);
			return false;
		}
		return true;
	}

	if (memcmp(head + 12, "VP8 ", 4) == 0) {
		if (head[0x17] != 0x9D || head[0x18] != 1 || head[0x19] != 0x2A) {
			if (wxLog::loglevel >= 0)
				wxLog::logexpanded("error VP8 detected but no chunk signature");
			return false;
		}
		*outWidth = (head[0x1A] | (head[0x1B] << 8)) & 0x3FFF;
		*outHeight = (head[0x1C] | (head[0x1D] << 8)) & 0x3FFF;
		return true;
	}

	CleanUp();
	file.Seek(0, 0);
	_size = (int)file.GetFileLength();
	_data = new unsigned char[_size];
	file.ReadMem(_data, _size);

	if (file.IsPNGHeaderEncrypted())
		decryptPictureHeader(file, _data + 0x10);

	if (!Image::WebPDecoder::getSize(_data, _size, _width, _height)) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("File %s %s has wrong format", file.GetOriginalPath().GetName().mb_str().c_str(),
			                   file.GetOriginalPath().GetFullName().mb_str().c_str());
		return false;
	}

	*outWidth = _width;
	*outHeight = _height;
	return true;
}

// The data and its size are the format's own (the lua function loadMemoryWEBP does not set them: the original
// asks libwebp about no data and fails here, as the arguments are not used).
bool TPictureWebP::ReadHeader(char * /*data*/, unsigned long /*size*/, int *outWidth, int *outHeight) {
	if (!Image::WebPDecoder::getSize(_data, _size, _width, _height)) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("Load from memory failed");
		return false;
	}

	*outWidth = _width;
	*outHeight = _height;
	return true;
}

static bool decodeInto(const unsigned char *data, int size, int width, int height, TPictureMEM &picture) {
	unsigned char *pixels = reinterpret_cast<unsigned char *>(picture.GetMemoryData());
	size_t needed = (size_t)width * height * 4;

	if (!pixels || (size_t)picture.GetMemorySize() < needed)
		return false;

	Common::MemoryReadStream stream(data, size);
	Image::WebPDecoder decoder;

	if (!decoder.loadStream(stream))
		return false;

	const Graphics::Surface &surface = *decoder.getSurface();

	if (surface.w != width || surface.h != height)
		return false;

	for (int y = 0; y < height; y++)
		memcpy(pixels + (size_t)y * width * 4, surface.getBasePtr(0, y), (size_t)width * 4);

	if (picture.IsField70()) {
		for (size_t i = 0; i < (size_t)width * height; i++) {
			unsigned char *p = pixels + i * 4;
			unsigned int alpha = p[3];

			p[0] = (unsigned char)(p[0] * alpha / 255);
			p[1] = (unsigned char)(p[1] * alpha / 255);
			p[2] = (unsigned char)(p[2] * alpha / 255);
		}
	}
	return true;
}

bool TPictureWebP::ReadData(TFile &file, TPictureMEM &picture) {
	CleanUp();
	file.Seek(0, 0);
	_size = (int)file.GetFileLength();
	_data = new unsigned char[_size];
	file.ReadMem(_data, _size);

	if (file.IsPNGHeaderEncrypted())
		decryptPictureHeader(file, _data + 0x10);

	if (!Image::WebPDecoder::getSize(_data, _size, _width, _height)) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("File %s %s has wrong format", file.GetOriginalPath().GetName().mb_str().c_str(),
			                   file.GetOriginalPath().GetFullName().mb_str().c_str());
		return false;
	}

	bool result = decodeInto(_data, _size, _width, _height, picture);

	CleanUp();
	return result;
}

// Decodes the data that the header (the memory form) was read from.
bool TPictureWebP::ReadData(TPictureMEM &picture) {
	if (!_data)
		return false;

	bool result = decodeInto(_data, _size, _width, _height, picture);

	CleanUp();
	return result;
}

// The picture is encoded lossy. 3 bytes to a pixel are never turned; 4 are, when the lines are from the bottom.
bool TPictureWebP::Write(const wxFileName &path, TPictureMEM &picture, int width, int height, int bytesPerPixel, bool /*flag*/) {
	const bool packed = picture.GetBytesPerPixel() == 3 || bytesPerPixel == 3;
	const int size = packed ? 3 : 4;
	Graphics::PixelFormat format;

	if (packed)
		format = picture.IsRgbOrder() ? Graphics::PixelFormat::createFormatRGB24() : Graphics::PixelFormat::createFormatBGR24();
	else
		format = picture.IsRgbOrder() ? Graphics::PixelFormat::createFormatRGBA32() : Graphics::PixelFormat::createFormatBGRA32();

	const unsigned char *source = reinterpret_cast<const unsigned char *>(picture.GetMemoryData());

	if (!source)
		return false;

	Graphics::Surface surface;
	surface.create(width, height, format);

	for (int y = 0; y < height; y++) {
		const int line = (!packed && picture.IsFlipped()) ? height - 1 - y : y;

		memcpy(surface.getBasePtr(0, y), source + (size_t)line * width * size, (size_t)width * size);
	}

	Common::MemoryWriteStreamDynamic data(DisposeAfterUse::YES);
	const bool encoded = Image::writeWebP(data, surface);

	surface.free();

	if (!encoded)
		return false;

	wxFile file;

	if (!file.Open(path.GetFullPath(), wxString("w"))) {
		if (wxLog::loglevel >= 0)
			wxLog::logexpanded("Can not open %s for writing", path.GetFullPath().mb_str().c_str());
		return false;
	}

	const bool ok = file.Write(data.getData(), data.size()) == (unsigned long)data.size();

	file.Close();
	return ok;
}

} // End of namespace Visionnaire
