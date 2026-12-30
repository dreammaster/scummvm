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

#ifndef VISIONNAIRE_GRAPHICSLIB_SHADER_H
#define VISIONNAIRE_GRAPHICSLIB_SHADER_H

#include "common/std/list.h"
#include "common/std/vector.h"
#include "common/str.h"

namespace Visionnaire {

class TFramebuffer;

/**
 * One pass of a render configuration (shaderSetOptions): a shader draws the picture of the buffer `source` into
 * the buffer `target`, which it combines with what the target has by `compSrc` and `compDst`; `downsize` is the
 * factor of the size of the buffer, `clear` tells whether the target is cleared first.
 */
struct TRenderPass {
	int shader = 0;
	float downsize = 1.0f;
	int source = 0;
	int target = 0;
	unsigned short compSrc = 2;
	unsigned short compDst = 1;
	unsigned short clear = 1;
};

/**
 * A shader of the GL backend. The functions are the ones that the commands call through the table of virtual
 * functions (the slot is in the comment); what they do belongs to the backend.
 */
class TShader {
public:
	virtual ~TShader() {}

	virtual void Compile(const Common::String &source) = 0;
	virtual void CompileFromMemory(const Common::String &data, const char *name) = 0;
	virtual void Compile(const Common::String &second, const Common::String &first, int param1, int param2) = 0;
	virtual void Use() = 0;
	virtual void AfterUse() = 0;
	virtual void SetUniform(const char *name, int value) = 0;
	virtual void SetUniform(const char *name, float value) = 0;
	virtual void SetUniform(const char *name, float x, float y) = 0;
	virtual void SetUniform(const char *name, float x, float y, float z) = 0;
	virtual void SetUniform(const char *name, float x, float y, float z, float w) = 0;
	virtual void SetUniformMatrix3(const char *name, const float *values) = 0;
	virtual void SetUniformMatrix4(const char *name, const float *values) = 0;
	virtual void SetUniformTexture(const char *name, const char *path) = 0;
	virtual void SetUniformFramebuffer(const char *name, TFramebuffer *framebuffer) = 0;
	virtual int GetAttrib(const char *name) = 0;

	/** The Lua functions that the shader calls (graphics.shaderDrawCallback and shaderCallback). */
	Common::String _drawCallback;
	Common::String _callback;
};

/** The shaders that the scripts made (`shader_list`); the number a script knows is the position in it, from 1. */
extern Std::list<TShader *> *shader_list;
/** The render configurations of shaderSetOptions (`shader_renderpasses`). */
extern Std::vector<Std::vector<TRenderPass> > *shader_renderpasses;
/** `shader_buffers`: the number of the buffers of the render configurations ("renderbuffers" of shaderSetOptions). */
extern int shader_buffers;
/** `shader_transition`: the "transition" option of shaderSetOptions (-1 without one). */
extern int shader_transition;

int CompositeEnums(int value);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_SHADER_H
