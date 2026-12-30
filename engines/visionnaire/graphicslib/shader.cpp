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

#include "visionnaire/graphicslib/shader.h"
#include "visionnaire/graphicslib/sub_sys.h"

namespace Visionnaire {

TSubSys *g_subSys = nullptr;

Std::list<TShader *> *shader_list = nullptr;
Std::vector<Std::vector<TRenderPass> > *shader_renderpasses = nullptr;
int shader_buffers = 0;
int shader_transition = -1;

// The blend modes of the engine for the numbers 0 to 10 of the scripts.
int CompositeEnums(int value) {
	static const int kModes[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 8, 11};

	if (value < 0 || value > 10)
		return 2;

	return kModes[value];
}

void initShaderStatics() {
	shader_list = new Std::list<TShader *>();
	shader_renderpasses = new Std::vector<Std::vector<TRenderPass> >();
}

void deinitShaderStatics() {
	delete shader_renderpasses;
	shader_renderpasses = nullptr;
	delete shader_list;
	shader_list = nullptr;
}

} // End of namespace Visionnaire
