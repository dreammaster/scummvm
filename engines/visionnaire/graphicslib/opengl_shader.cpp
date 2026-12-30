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

#include "common/textconsole.h"
#include "graphics/opengl/shader.h"
#include "visionnaire/graphicslib/opengl_effects.h"
#include "visionnaire/graphicslib/opengl_shader.h"

namespace Visionnaire {

static const char *const kAttributes[] = { "position", "uv", nullptr };

// Reads a field of a shader file, ended by a semicolon
static bool readField(const Common::String &data, uint &at, Common::String &value) {
	const size_t end = data.findFirstOf(';', at);

	if (end == Common::String::npos)
		return false;

	value = data.substr(at, end - at);
	at = end + 1;
	return true;
}

// A shader file of the engine: "VSBIN\n", then for each section `api;stage;length of the attributes;attributes;length
// of the code;code`
static bool findSection(const Common::String &data, const char *stage, Common::String &code) {
	if (!data.hasPrefix("VSBIN\n"))
		return false;

	uint at = 6;

	while (at < data.size()) {
		Common::String api, sectionStage, length;

		if (!readField(data, at, api) || !readField(data, at, sectionStage) || !readField(data, at, length))
			return false;

		at += atoi(length.c_str());
		if (at > data.size() || !readField(data, at, length))
			return false;

		const uint size = atoi(length.c_str());

		if (size > data.size() - at)
			return false;

		if (api == "glsl" && sectionStage == stage) {
			code = data.substr(at, size);
			return true;
		}

		at += size;
		if (at < data.size() && data[at] == '\n')
			at++;
	}

	return false;
}

TOpenGLShader::~TOpenGLShader() {
	delete _shader;
}

void TOpenGLShader::Compile(const Common::String &name) {
	const char *code = FindEffect(name);

	if (code)
		CompileFromCode(name.c_str(), kEffectVertexShader, code);
	else
		warning("There is no shader '%s'", name.c_str());
}

void TOpenGLShader::CompileFromMemory(const Common::String &data, const char *name) {
	Common::String vertex, fragment;

	if (findSection(data, "vs", vertex) && findSection(data, "ps", fragment))
		CompileFromCode(name, vertex.c_str(), fragment.c_str());
	else
		warning("The shader '%s' has no GLSL code", name);
}

void TOpenGLShader::Compile(const Common::String &fragment, const Common::String &vertex, int, int) {
	CompileFromCode("script", vertex.c_str(), fragment.c_str());
}

// A shader that does not compile is reported by ScummVM, and draws nothing of its own
void TOpenGLShader::CompileFromCode(const char *name, const char *vertex, const char *fragment) {
	OpenGL::Shader *shader = new OpenGL::Shader();

	if (!shader->loadFromStrings(name, vertex, fragment, kAttributes)) {
		delete shader;
		return;
	}

	shader->enableVertexAttribute("position", _quad, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
	shader->enableVertexAttribute("uv", _quad, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 2 * sizeof(float));
	delete _shader;
	_shader = shader;
}

void TOpenGLShader::set(const char *name, const float *values, int count) {
	Uniform &uniform = _uniforms[name];

	uniform.count = count;
	memcpy(uniform.values, values, count * sizeof(float));
}

void TOpenGLShader::SetUniform(const char *name, int value) {
	Uniform &uniform = _uniforms[name];

	uniform.count = 0;
	uniform.integer = value;
}

void TOpenGLShader::SetUniform(const char *name, float value) {
	set(name, &value, 1);
}

void TOpenGLShader::SetUniform(const char *name, float x, float y) {
	const float values[] = { x, y };

	set(name, values, 2);
}

void TOpenGLShader::SetUniform(const char *name, float x, float y, float z) {
	const float values[] = { x, y, z };

	set(name, values, 3);
}

void TOpenGLShader::SetUniform(const char *name, float x, float y, float z, float w) {
	const float values[] = { x, y, z, w };

	set(name, values, 4);
}

void TOpenGLShader::SetUniformMatrix3(const char *name, const float *values) {
	set(name, values, 9);
}

void TOpenGLShader::SetUniformMatrix4(const char *name, const float *values) {
	set(name, values, 16);
}

void TOpenGLShader::SetUniformTexture(const char *name, const char *path) {
	warning("Shader textures are not supported yet: '%s' is '%s'", name, path);
}

void TOpenGLShader::SetUniformFramebuffer(const char *name, TFramebuffer *) {
	warning("Shader framebuffers are not supported yet: '%s'", name);
}

int TOpenGLShader::GetAttrib(const char *name) {
	for (int i = 0; kAttributes[i]; i++) {
		if (!strcmp(name, kAttributes[i]))
			return i;
	}

	return -1;
}

void TOpenGLShader::DrawPass(int number) {
	static const float kIdentity[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };

	// (ScummVM draws with programs of its own in between)
	_shader->use(true);

	for (const auto &entry : _uniforms) {
		const GLint location = _shader->getUniformLocation(entry._key);
		const Uniform &uniform = entry._value;

		if (location < 0)
			continue;

		switch (uniform.count) {
		case 0:
			glUniform1i(location, uniform.integer);
			break;
		case 1:
			glUniform1fv(location, 1, uniform.values);
			break;
		case 2:
			glUniform2fv(location, 1, uniform.values);
			break;
		case 3:
			glUniform3fv(location, 1, uniform.values);
			break;
		case 4:
			glUniform4fv(location, 1, uniform.values);
			break;
		case 9:
			glUniformMatrix3fv(location, 1, GL_FALSE, uniform.values);
			break;
		case 16:
			glUniformMatrix4fv(location, 1, GL_FALSE, uniform.values);
			break;
		default:
			break;
		}
	}

	// What the engine itself gives
	GLint location = _shader->getUniformLocation("composite");

	if (location >= 0)
		glUniform1i(location, 0);

	location = _shader->getUniformLocation("renderpass");
	if (location >= 0)
		glUniform1i(location, number);

	location = _shader->getUniformLocation("mvp_mat");
	if (location >= 0)
		glUniformMatrix4fv(location, 1, GL_FALSE, kIdentity);

	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	_shader->unbind();
}

TOpenGLSubSys::TOpenGLSubSys() {
	_quad = OpenGL::Shader::createBuffer(GL_ARRAY_BUFFER, 16 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
	SetQuadScale(1.0f);
	_copy = new TOpenGLShader(_quad);
	_copy->CompileFromCode("copy", kEffectVertexShader, kCopyShader);
}

TOpenGLSubSys::~TOpenGLSubSys() {
	delete _copy;
	OpenGL::Shader::freeBuffer(_quad);
}

TShader *TOpenGLSubSys::CreateShader() {
	return new TOpenGLShader(_quad);
}

Common::String TOpenGLSubSys::GetGPUName() {
	const char *name = reinterpret_cast<const char *>(glGetString(GL_RENDERER));

	return name ? name : "";
}

// The corners of the target, and of the part of the texture
void TOpenGLSubSys::SetQuadScale(float scale) {
	const float quad[16] = {
		-1.0f, -1.0f, 0.0f, 0.0f,
		1.0f, -1.0f, scale, 0.0f,
		-1.0f, 1.0f, 0.0f, scale,
		1.0f, 1.0f, scale, scale
	};

	glBindBuffer(GL_ARRAY_BUFFER, _quad);
	glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

} // End of namespace Visionnaire
