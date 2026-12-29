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

// The headers of libwebp need the C library
#define FORBIDDEN_SYMBOL_ALLOW_ALL
#include "common/scummsys.h"

#ifdef USE_WEBP

#include <webp/decode.h>
#include <webp/encode.h>

#include "common/array.h"
#include "common/stream.h"
#include "graphics/surface.h"
#include "image/webp.h"

namespace Image {

WebPDecoder::WebPDecoder() : _outputSurface(nullptr), _palette(0) {
}

WebPDecoder::~WebPDecoder() {
	destroy();
}

void WebPDecoder::destroy() {
	if (_outputSurface) {
		_outputSurface->free();
		delete _outputSurface;
		_outputSurface = nullptr;
	}
}

bool WebPDecoder::getSize(const byte *data, uint32 size, int &width, int &height) {
	return WebPGetInfo(data, size, &width, &height) != 0;
}

bool WebPDecoder::loadStream(Common::SeekableReadStream &stream) {
	destroy();

	const int64 length = stream.size() - stream.pos();
	if (length <= 0)
		return false;

	Common::Array<byte> data(length);
	int width, height;

	if (stream.read(data.data(), data.size()) != data.size() || !getSize(data.data(), data.size(), width, height))
		return false;

	_outputSurface = new Graphics::Surface();
	_outputSurface->create(width, height, Graphics::PixelFormat::createFormatRGBA32());

	if (!WebPDecodeRGBAInto(data.data(), data.size(), (uint8_t *)_outputSurface->getPixels(),
	                        (size_t)_outputSurface->pitch * height, _outputSurface->pitch)) {
		destroy();
		return false;
	}

	return true;
}

bool writeWebP(Common::WriteStream &out, const Graphics::Surface &input, float quality) {
	Graphics::Surface *rgba = input.convertTo(Graphics::PixelFormat::createFormatRGBA32());
	uint8_t *data = nullptr;
	const size_t size = WebPEncodeRGBA((const uint8_t *)rgba->getPixels(), rgba->w, rgba->h, rgba->pitch, quality, &data);

	rgba->free();
	delete rgba;

	const bool result = size != 0 && out.write(data, size) == size;

	WebPFree(data);
	return result;
}

} // End of namespace Image

#endif // USE_WEBP
