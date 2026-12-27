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

#ifndef VISIONNAIRE_BASELIB_SORT_H
#define VISIONNAIRE_BASELIB_SORT_H

#include <stdint.h>

namespace Visionnaire {

class RadixSort {
public:
	RadixSort();
	~RadixSort();

	/** Makes room for `size` keys, `maxUsed` of which are used, `stride` floats apart (the ranks are made again). */
	void Resize(unsigned size, unsigned maxUsed, unsigned stride);
	/** As Resize(), but only when the room has to grow or the stride changes; false for no keys. */
	bool Grow(unsigned size, unsigned maxUsed, unsigned stride);
	/** The ranks are the order of the input again, for `used` keys. */
	void ResetIndices(unsigned used);
	/** Sorts `count` keys (smallest first); the ranks are in GetRanks(). */
	bool Sort(const float *input, unsigned count);

	/** The ranks of the last sort. */
	const uint32_t *GetRanks() const {
		return _ranks;
	}

private:
	unsigned _size;
	unsigned _currentSize;
	unsigned _stride;
	uint32_t *_ranks;
	uint32_t *_ranks2;
	uint32_t _histogram[4][256];
	uint32_t _offset[256];
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_BASELIB_SORT_H
