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

#include "krondor/src/gen/gfxctx.h"
#include "krondor/src/gen/rndvtbl.h"
#include "krondor/src/gfx/font/font.h"
#include "krondor/src/include/structs.h"
#include "krondor/src/gfx/raster/polyfill.h"
#include "krondor/src/gfx/raster/polygon.h"

namespace Krondor {
namespace Src {

void draw_polygon_textured(int vertex_count, int *verts_x, int *verts_y, int texture) {
	Slot27Fn far *saved;
	Slot27Fn far *src;

	saved = g_renderer_vtable.pfn_fill_spans_dithered_modey;
	g_renderer_vtable.pfn_fill_spans_dithered_modey =
		(Slot27Fn far *)g_renderer_vtable.pfn_fill_world_textured_span_modey;
	g_graphics_context.wTextureIdx = texture;
	draw_polygon(vertex_count, verts_x, verts_y);
	g_renderer_vtable.pfn_fill_spans_dithered_modey = saved;
	return;
}

} // namespace Src
} // namespace Krondor
