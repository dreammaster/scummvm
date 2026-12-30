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

#include "visionnaire/graphicslib/opengl_effects.h"

namespace Visionnaire {

#define PRECISION \
	"#ifdef GL_ES\n" \
	"#ifdef GL_FRAGMENT_PRECISION_HIGH\n" \
	"precision highp float;\n" \
	"#else\n" \
	"precision mediump float;\n" \
	"#endif\n" \
	"#endif\n" \
	"uniform sampler2D composite;\n" \
	"varying vec2 texcoord;\n"

const char *const kEffectVertexShader =
	"attribute vec2 position;\n"
	"attribute vec2 uv;\n"
	"uniform mat4 mvp_mat;\n"
	"varying vec2 texcoord;\n"
	"void main() {\n"
	"	texcoord = uv;\n"
	"	gl_Position = mvp_mat * vec4(position, 0.0, 1.0);\n"
	"}\n";

const char *const kCopyShader =
	PRECISION
	"void main() {\n"
	"	gl_FragColor = texture2D(composite, texcoord);\n"
	"}\n";

// shader_coeff: the turn of the hue (1 is a full circle), saturation, contrast, brightness.
// weights: how strongly the picture is colorized, and with which hue.
static const char *const kColor =
	PRECISION
	"uniform vec4 shader_coeff;\n"
	"uniform vec2 weights;\n"
	"uniform float noise;\n"
	"uniform float noiseFactor;\n"
	"uniform float iTime;\n"
	"void main() {\n"
	"	vec4 pixel = texture2D(composite, texcoord);\n"
	"	float angle = shader_coeff.x * 6.2831853;\n"
	"	vec3 grey = vec3(0.57735027);\n"
	"	vec3 color = pixel.rgb * cos(angle) + cross(grey, pixel.rgb) * sin(angle) +\n"
	"		grey * dot(grey, pixel.rgb) * (1.0 - cos(angle));\n"
	"	float light = dot(color, vec3(0.299, 0.587, 0.114));\n"
	"	color = mix(vec3(light), color, shader_coeff.y);\n"
	"	color = (color - 0.5) * shader_coeff.z + 0.5 + shader_coeff.w;\n"
	"	vec3 hue = clamp(abs(fract(weights.y + vec3(0.0, 0.6666667, 0.3333333)) * 6.0 - 3.0) - 1.0, 0.0, 1.0);\n"
	"	vec3 tinted = light < 0.5 ? hue * (light * 2.0) : mix(hue, vec3(1.0), light * 2.0 - 1.0);\n"
	"	color = mix(color, tinted, weights.x);\n"
	"	if (noise > 0.5)\n"
	"		color += (fract(sin(dot(texcoord + fract(iTime), vec2(12.9898, 78.233))) * 43758.5453) - 0.5) * noiseFactor;\n"
	"	gl_FragColor = vec4(color, pixel.a);\n"
	"}\n";

// Waves as on water. The games leave `intensity` at 0, which gives the smallest ones.
static const char *const kRipple =
	PRECISION
	"uniform float time;\n"
	"uniform float strength;\n"
	"uniform float speed;\n"
	"uniform float speed_x;\n"
	"uniform float speed_y;\n"
	"uniform float intensity;\n"
	"uniform float frequency;\n"
	"void main() {\n"
	"	vec2 phase = texcoord.yx * frequency * 6.2831853 + time * (vec2(speed_x, speed_y) + speed) * 10.0;\n"
	"	vec2 offset = sin(phase) * (0.004 + intensity * 0.02) * strength;\n"
	"	gl_FragColor = texture2D(composite, clamp(texcoord + offset, 0.0, 1.0));\n"
	"}\n";

// Red and blue drift apart towards the edges
static const char *const kChroma =
	PRECISION
	"uniform float time;\n"
	"uniform float strength;\n"
	"void main() {\n"
	"	vec2 shift = (texcoord - 0.5) * strength * (0.012 + 0.004 * sin(time * 3.0));\n"
	"	vec4 pixel = texture2D(composite, texcoord);\n"
	"	pixel.r = texture2D(composite, clamp(texcoord - shift, 0.0, 1.0)).r;\n"
	"	pixel.b = texture2D(composite, clamp(texcoord + shift, 0.0, 1.0)).b;\n"
	"	gl_FragColor = pixel;\n"
	"}\n";

// The look of an old computer: large pixels and few colors, dithered
static const char *const kFourBit =
	PRECISION
	"uniform vec2 resolution;\n"
	"uniform float strength;\n"
	"void main() {\n"
	"	vec2 cell = floor(texcoord * resolution / 4.0);\n"
	"	vec4 pixel = texture2D(composite, (cell + 0.5) * 4.0 / resolution);\n"
	"	vec2 odd = mod(cell, 2.0);\n"
	"	float dither = (odd.x * 2.0 + odd.y * 3.0 - odd.x * odd.y * 4.0 + 0.5) / 4.0;\n"
	"	vec3 reduced = floor(pixel.rgb * 3.0 + dither) / 3.0;\n"
	"	vec4 original = texture2D(composite, texcoord);\n"
	"	gl_FragColor = vec4(mix(original.rgb, reduced, strength), original.a);\n"
	"}\n";

const char *FindEffect(const Common::String &name) {
	static const struct {
		const char *name;
		const char *code;
	} kEffects[] = {
		{ "sht_color.bin", kColor },
		{ "sht_ripple1.bin", kRipple },
		{ "sht_chroma.bin", kChroma },
		{ "sht_fourbit.bin", kFourBit },
		// loaded by games that have the Shader Toolkit, but not turned on by the ones known
		{ "sht_blur.bin", kCopyShader },
		{ "sht_glow.bin", kCopyShader },
		{ "sht_glowradial.bin", kCopyShader }
	};

	for (const auto &effect : kEffects) {
		if (name == effect.name)
			return effect.code;
	}

	return nullptr;
}

} // End of namespace Visionnaire
