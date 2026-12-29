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

#ifndef IMAGE_WEBP_H
#define IMAGE_WEBP_H

#include "graphics/palette.h"
#include "image/image_decoder.h"

#ifdef USE_WEBP

namespace Common {
class SeekableReadStream;
class WriteStream;
}

namespace Graphics {
struct Surface;
}

namespace Image {

/**
 * @defgroup image_webp WebP decoder
 * @ingroup image
 *
 * @brief Decoder and encoder for WebP images.
 *
 * This decoder has a dependency on the libwebp library.
 *
 * Used in engines:
 * - Visionnaire
 * @{
 */

class WebPDecoder : public ImageDecoder {
public:
	WebPDecoder();
	~WebPDecoder();

	bool loadStream(Common::SeekableReadStream &stream) override;
	void destroy() override;
	const Graphics::Surface *getSurface() const override { return _outputSurface; }
	const Graphics::Palette &getPalette() const override { return _palette; }

	/** The size of the image in `size` bytes at `data`, without decoding it. */
	static bool getSize(const byte *data, uint32 size, int &width, int &height);

private:
	Graphics::Surface *_outputSurface;
	Graphics::Palette _palette;
};

/**
 * Outputs a lossy WebP stream of the given input surface.
 *
 *  @param out     Stream to which to write the WebP image.
 *  @param input   The surface to save, not paletted.
 *  @param quality From 0 to 100.
 */
bool writeWebP(Common::WriteStream &out, const Graphics::Surface &input, float quality = 85.0f);
/** @} */
} // End of namespace Image

#endif // USE_WEBP

#endif
