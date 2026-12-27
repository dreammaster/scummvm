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

#ifndef VISIONNAIRE_GRAPHICSLIB_T_PICTURE_MEM_H
#define VISIONNAIRE_GRAPHICSLIB_T_PICTURE_MEM_H

#include <stdint.h>

#include "visionnaire/datastruct/t_sprite.h"

namespace Visionnaire {

/** A block of memory that pictures are put into one after the other (the engine's picture buffers; see
 *  TGraphicsInterface::GetMainMemBlock()). 0x18 bytes in the original. */
struct TPictureMemBlock {
	uint8_t *data = nullptr;
	int64_t size = 0;
	int64_t used = 0;
};

class TPictureMEM : public TSprite {
public:
	TPictureMEM();
	explicit TPictureMEM(const TSprite &sprite);
	virtual ~TPictureMEM();

	/** Lets the pixels go (a buffer of the picture's own is deleted). */
	void ClearMemData();
	/** The picture puts its pixels into this block (or into a buffer of its own: null). */
	void SetMemoryBlock(TPictureMemBlock *block);

	/** Makes the buffer for a picture of GetWidth() x GetHeight() (TSprite's image size): 4 bytes to a pixel with alpha,
	 *  else 3. False when the size is not valid (0 to 100000) or there is no room. */
	bool InitMemory(bool hasAlpha);
	/** The picture is `width` x `height` pixels at `data` (that it does not own... it deletes the buffer when it lets
	 *  go: the buffer is new[] of the caller's). `hasAlpha`: 4 bytes to a pixel; `rgbOrder`; the last flag of the
	 *  original is not used. A picture with alpha is flipped. */
	void SetMemoryData(char *data, int width, int height, bool hasAlpha, bool rgbOrder, bool flag);
	/** The picture forgets its pixels without freeing them (they belong to someone else now). */
	void DropMemData() {
		_data = nullptr;
	}
	/** Frees the pixels of the picture (if it has no memory block) and lets go of the block. */
	void ReleasePixels();
	/** The picture is these `width` x `height` pixels (`bytesPerPixel` bytes each); they are not copied. */
	void TakePixels(char *data, int width, int height, int bytesPerPixel);
	TPictureMemBlock *GetMemoryBlock() const {
		return _memBlock;
	}
	int GetPitch() const {
		return _pitch;
	}
	/** The pixels (null when there are none). */
	char *GetMemoryData() const {
		return reinterpret_cast<char *>(_data);
	}
	/** How many bytes the pixels take (0 when there are none). */
	int GetMemorySize() const;
	/** The pixels of line `y` (the lines are counted from the top; null when the line is not in the picture). */
	char *GetLine(int y) const;

	/**
	 * The colour (0x00BBGGRR) of the pixel at `pos`, with each part of it multiplied by `brightness` when that
	 * is below 1.0; white outside of the picture.
	 */
	unsigned int GetPixel(const wxPoint &pos, float brightness) const;
	/** The parts of the pixel at `pixel` (alpha only if the pixels have it). */
	void GetPixel(const char *pixel, unsigned char &red, unsigned char &green, unsigned char &blue,
	              unsigned char &alpha) const;
	/** The alpha of the pixel at `pos` (0 if the pixels have none or `pos` is outside; the lines are NOT turned for a
	 *  flipped picture). */
	int GetAlphaAt(const wxPoint &pos) const;
	/** Puts a pixel at `pixel`; returns where the next one is (null if `pixel` was null). */
	char *InsertPixel(char *pixel, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha) const;

	/** Turns every line round. */
	void Mirror();

	/** A 1-bit-a-pixel picture of every 4th pixel of every 4th line: `mode` kColorKey: a bit is set where the pixel is
	 *  `color` (the parts compared in the order red, blue, green - as the original does), kAlpha: where the alpha is
	 *  below 128. `rowBytes` gets how many bytes a line of the bitmap has. The bitmap is new[]. */
	bool CreateTransparencyBitmap(unsigned int color, eTransparencyMode mode, unsigned char **bitmap,
	                              int &rowBytes) const;

	/** Copies the part `srcRect` of `source` (an empty rectangle: all of it) to `destPos` of this picture, the colour
	 *  key of this picture becoming alpha 0. False if one of the pictures has no pixels. */
	bool Paste(const TPictureMEM &source, const wxRect &srcRect, const wxPoint &destPos);
	/** This picture is `size` big, filled with `color` (alpha 0), and the part `srcRect` of `source` is pasted at
	 *  `destPos`. */
	bool CopyFrom(const TPictureMEM &source, const wxRect &srcRect, const wxSize &size, const wxPoint &destPos,
	              const unsigned int &color);
	/** This picture is made from the part `srcRect` of `source`. */
	bool CopyFrom(const TPictureMEM &source, const wxRect &srcRect);
	/** This picture is `source` scaled to `size` (see above: bilinear). `flipped` is the setting of the new picture; `bgr`
	 *  (the colour order) is replaced by the source's by the original. */
	bool ResizeImage(const TPictureMEM &source, const wxPoint &size, bool bgr, bool flipped);

	/** The weight of the B-spline of a bicubic scaling (not used by the player). */
	static double WeightingFunction(double x);

	/** TPictureIO uses these. */
	int GetMemWidth() const {
		return _width;
	}
	int GetMemHeight() const {
		return _height;
	}
	int GetBytesPerPixel() const {
		return _bytesPerPixel;
	}
	bool IsRgbOrder() const {
		return _rgbOrder;
	}
	bool IsFlipped() const {
		return _flipped;
	}
	bool IsField70() const {
		return _field70;
	}

protected:
	int _width = 0;
	int _height = 0;

private:
	TPictureMemBlock *_memBlock = nullptr;
	uint8_t *_data = nullptr;
	signed char _bytesPerPixel = 0;
	int _pitch = 0;
	bool _field70 = true;
	bool _flipped = false;
	bool _rgbOrder = true;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_T_PICTURE_MEM_H
