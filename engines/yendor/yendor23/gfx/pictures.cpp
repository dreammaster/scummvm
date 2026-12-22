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

#include "common/file.h"
#include "yendor/detection.h"
#include "yendor/yendor23/gfx/pictures.h"

namespace Yendor {
namespace Yendor23 {
namespace Gfx {

struct PictureCategory {
	uint16 width, height;
	uint32 base; /* file offset of picture 0 */
	uint count;
};

/* From ida_scripts/dump_picture_dir.py; counts are (next base - base) / (width * height), the last up to the file's end
 * (12,550,618 bytes in Chapter 2, 17,221,076 in Chapter 3). */
static const PictureCategory kYendor2[PictureCategoryCount] = {
	{318, 198, 0, 15},        {210, 105, 944460, 101},   {140, 155, 3171510, 215},  {190, 110, 7837010, 162}, {224, 74, 11222810, 18},
	{224, 62, 11521178, 12},  {56, 136, 11687834, 55},   {32, 32, 12106714, 270},   {16, 16, 12383194, 510},  {8, 8, 12513754, 576},
};

static const PictureCategory kYendor3[PictureCategoryCount] = {
	{318, 198, 0, 23},        {210, 105, 1448172, 156},  {140, 155, 4887972, 270},  {190, 110, 10746972, 238}, {224, 74, 15721172, 28},
	{224, 62, 16185300, 14},  {56, 136, 16379732, 70},   {32, 32, 16912852, 180},   {16, 16, 17097172, 340},   {8, 8, 17184212, 576},
};

struct Slot {
	uint16 category, id;
	byte *pixels;
	bool used;
};

struct PictureFile {
	Common::SeekableReadStream *file;
	int game;
	Slot slots[PictureFileCacheSlots];
	uint16 next;
};

PictureFile *pictureFileOpen(const char *path, int game) {
	Common::File *f = new Common::File();
	if (!f->open(path)) {
		delete f;
		return nullptr;
	}

	PictureFile *pf = new PictureFile();
	pf->file = f;
	pf->game = game;
	return pf;
}

void pictureFileClose(PictureFile *pf) {
	if (!pf) {
		return;
	}
	for (uint i = 0; i < PictureFileCacheSlots; i++) {
		free(pf->slots[i].pixels);
	}
	delete pf->file;
	delete pf;
}

uint32 pictureMasterPaletteOffset(int game) {
	return game == GameYendor3 ? 0x95BDA : 0x8270A;
}

static const PictureCategory *pictureCategory(int game, unsigned category) {
	if (category >= PictureCategoryCount) {
		return nullptr;
	}
	return (game == GameYendor3 ? kYendor3 : kYendor2) + category;
}

static bool pictureLocate(int game, unsigned category, unsigned id, uint32 *offset, uint32 *size) {
	const PictureCategory *c = pictureCategory(game, category);
	if (!c || id >= c->count) {
		return false;
	}
	*size = (uint32)c->width * c->height;
	*offset = c->base + id * *size;
	return true;
}

const uint8_t *pictureFileGet(void *file, uint16 category, uint16 id) {
	PictureFile *pf = static_cast<PictureFile *>(file);
	for (uint16 i = 0; i < PictureFileCacheSlots; i++) {
		if (pf->slots[i].used && pf->slots[i].category == category && pf->slots[i].id == id) {
			return pf->slots[i].pixels;
		}
	}

	uint32 offset, size;
	if (!pictureLocate(pf->game, category, id, &offset, &size)) {
		return nullptr;
	}

	Slot *slot = &pf->slots[pf->next];
	pf->next = (pf->next + 1) % PictureFileCacheSlots;

	delete[] slot->pixels;
	slot->used = false;
	slot->pixels = new byte[size];
	if (!slot->pixels || !pf->file->seek(offset, SEEK_SET) != 0 || pf->file->read(slot->pixels, size) != size) {
		delete[] slot->pixels;
		slot->pixels = nullptr;
		return nullptr;
	}

	slot->category = category;
	slot->id = id;
	slot->used = true;

	return slot->pixels;
}

} // namespace Gfx
} // namespace Yendor23
} // namespace Yendor
