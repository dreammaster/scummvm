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

#ifndef VISIONNAIRE_GRAPHICSLIB_T_PICTURE_FORMAT_H
#define VISIONNAIRE_GRAPHICSLIB_T_PICTURE_FORMAT_H

namespace Visionnaire {

class TPictureMEM;
class TFile;
class wxFileName;

/** The kinds of picture the engine reads and writes. */
enum class TPictureKind { kPNG, kWebP, kJPG, kGIF, kPCX };

class TPictureFormat {
public:
	TPictureFormat() = default;
	virtual ~TPictureFormat() = default;

	int GetFormat() const {
		return _format;
	}

	/** The size of the picture in `file`. */
	virtual bool ReadHeader(TFile &file, int *outWidth, int *outHeight) = 0;
	/** The size of the picture in `size` bytes at `data`. */
	virtual bool ReadHeader(char *data, unsigned long size, int *outWidth, int *outHeight) = 0;
	/** The pixels of the picture in `file` into `picture` (made by InitMemory(true): RGBA). */
	virtual bool ReadData(TFile &file, TPictureMEM &picture) = 0;
	/** The pixels of the picture whose header was read with the memory form. */
	virtual bool ReadData(TPictureMEM &picture) = 0;
	/** Writes `picture` (`width` x `height`, `bytesPerPixel` bytes to a pixel; `flag`: the picture is a loaded image) to a file. */
	virtual bool Write(const wxFileName &file, TPictureMEM &picture, int width, int height, int bytesPerPixel, bool flag) = 0;

protected:
	int _format = 0;
};

class TPictureFormatStub : public TPictureFormat {
public:
	bool ReadHeader(TFile &, int *, int *) override {
		return false;
	}
	bool ReadHeader(char *, unsigned long, int *, int *) override {
		return false;
	}
	bool ReadData(TFile &, TPictureMEM &) override {
		return false;
	}
	bool ReadData(TPictureMEM &) override {
		return false;
	}
	bool Write(const wxFileName &, TPictureMEM &, int, int, int, bool) override {
		return false;
	}
};

class TPicturePNG : public TPictureFormat {
public:
	TPicturePNG();
	~TPicturePNG() override;

	/** The PNG colour type of the header that was read (6: RGBA). */
	int GetColorType() const {
		return _colorType;
	}

	bool ReadHeader(TFile &file, int *outWidth, int *outHeight) override;
	bool ReadHeader(char *data, unsigned long size, int *outWidth, int *outHeight) override;
	bool ReadData(TFile &file, TPictureMEM &picture) override;
	bool ReadData(TPictureMEM &picture) override;
	bool Write(const wxFileName &file, TPictureMEM &picture, int width, int height, int bytesPerPixel, bool flag) override;

private:
	bool parse(const unsigned char *data, unsigned long size, int *outWidth, int *outHeight);
	bool decode(TPictureMEM &picture);

	unsigned char *_data = nullptr;     // the file, kept between the header and the pixels
	unsigned long _size = 0;
	int _width = 0;
	int _height = 0;
	int _bitDepth = 0;
	int _colorType = 0;
	int _interlace = 0;
};

/**
 * WebP, read and written with libwebp. Layout of the original: the format code, the size of the data, the
 * picture's size and the file data that was read.
 */
class TPictureWebP : public TPictureFormat {
public:
	TPictureWebP();
	~TPictureWebP() override;

	/** Frees the data of the file. */
	bool CleanUp();

	bool ReadHeader(TFile &file, int *outWidth, int *outHeight) override;
	bool ReadHeader(char *data, unsigned long size, int *outWidth, int *outHeight) override;
	bool ReadData(TFile &file, TPictureMEM &picture) override;
	bool ReadData(TPictureMEM &picture) override;
	bool Write(const wxFileName &file, TPictureMEM &picture, int width, int height, int bytesPerPixel, bool flag) override;

private:
	int _size = 0;
	int _width = 0;
	int _height = 0;
	unsigned char *_data = nullptr;
};

class TPictureJPG : public TPictureFormatStub {
};

class TPictureGIF : public TPictureFormatStub {
};

class TPicturePCX : public TPictureFormatStub {
};

/**
 * The port's decoders: when this is set, it is asked for the decoder of every picture the engine opens; the
 * engine deletes what it is given.
 */
extern TPictureFormat *(*g_createPictureFormat)(TPictureKind kind);

TPictureFormat *CreatePictureFormat(TPictureKind kind);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_T_PICTURE_FORMAT_H
