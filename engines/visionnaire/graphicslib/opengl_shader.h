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

#ifndef VISIONNAIRE_GRAPHICSLIB_OPENGL_SHADER_H
#define VISIONNAIRE_GRAPHICSLIB_OPENGL_SHADER_H

#include "common/hashmap.h"
#include "common/hash-str.h"
#include "graphics/opengl/system_headers.h"
#include "visionnaire/graphicslib/sub_sys.h"

namespace OpenGL {
class Shader;
}

namespace Visionnaire {

/** A shader of the scripts. The values they set are kept, and given to the program each time it draws. */
class TOpenGLShader : public TShader {
public:
	explicit TOpenGLShader(GLuint quad) : _quad(quad) {}
	~TOpenGLShader() override;

	/** `name` is one of the shaders that games expect the engine to have. */
	void Compile(const Common::String &name) override;
	void CompileFromMemory(const Common::String &data, const char *name) override;
	void Compile(const Common::String &fragment, const Common::String &vertex, int param1, int param2) override;
	void CompileFromCode(const char *name, const char *vertex, const char *fragment);
	void Use() override {}
	void AfterUse() override {}
	void SetUniform(const char *name, int value) override;
	void SetUniform(const char *name, float value) override;
	void SetUniform(const char *name, float x, float y) override;
	void SetUniform(const char *name, float x, float y, float z) override;
	void SetUniform(const char *name, float x, float y, float z, float w) override;
	void SetUniformMatrix3(const char *name, const float *values) override;
	void SetUniformMatrix4(const char *name, const float *values) override;
	void SetUniformTexture(const char *name, const char *path) override;
	void SetUniformFramebuffer(const char *name, TFramebuffer *framebuffer) override;
	int GetAttrib(const char *name) override;

	bool IsReady() const {
		return _shader != nullptr;
	}
	/** Draws the quad of a render pass: the texture that is bound over the whole of the target. */
	void DrawPass(int number);

private:
	struct Uniform {
		int count = 0;      // of the floats; 0 for an integer
		int integer = 0;
		float values[16];
	};

	void set(const char *name, const float *values, int count);

	OpenGL::Shader *_shader = nullptr;
	GLuint _quad;
	Common::HashMap<Common::String, Uniform> _uniforms;
};

class TOpenGLSubSys : public TSubSys {
public:
	TOpenGLSubSys();
	~TOpenGLSubSys() override;

	TShader *CreateShader() override;
	void WindowResized(int width, int height, bool fullscreen) override {}
	Common::String GetGPUName() override;

	/** Draws the picture as it is: for a pass without a shader. */
	TOpenGLShader &GetCopyShader() {
		return *_copy;
	}
	/** The part of the texture the next passes read, from its start in both directions. */
	void SetQuadScale(float scale);

private:
	GLuint _quad = 0;
	TOpenGLShader *_copy = nullptr;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_OPENGL_SHADER_H
