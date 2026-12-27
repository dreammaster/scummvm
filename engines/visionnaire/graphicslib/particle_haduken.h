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

#ifndef VISIONNAIRE_GRAPHICSLIB_PARTICLE_HADUKEN_H
#define VISIONNAIRE_GRAPHICSLIB_PARTICLE_HADUKEN_H

#include <stdint.h>

#include <string>
#include <vector>

namespace Visionnaire {

class TPictureIO;
class TSubSysTexture;

struct vec2 {
	float x = 0.0f;
	float y = 0.0f;
};

/**
 * xorshift64* on `_state` (rand()), `_state` made from a seed with the 64-bit integer hash of Thomas Wang. The
 * one that all of the emitters use is the global `generator`.
 */
class RandomGenerator {
public:
	typedef uint64_t Seed;

	RandomGenerator();

	void setSeed(Seed seed);
	/** The next 64 random bits. */
	uint64_t rand();

	Seed _seed;
	uint64_t _state;
	double _spare;
};

extern RandomGenerator generator;

/** A random number from 0 up to (not including) `limit`. */
float RandF(float limit);

/** A line of (time, value) pairs; the value for a time is the linear mix of the two values around it. */
class FloatCurveEvaluater {
public:
	/** The value at `time`: no point 0, one point that point, else before the first point (and in the first segment) the
	 *  line of the first two points is followed backwards. After the last point it is the last value. */
	float eval(float time) const;
	/** `values` is time, value, time, value ... */
	void ParseFloatArray(const std::vector<float> &values);

	std::vector<float> _values;
	std::vector<float> _times;
};

/** The same with a colour (0xBBGGRR) at the times; the channels are mixed on their own. */
class ColorCurveEvaluater {
public:
	uint32_t eval(float time) const;
	/** `values` is time, colour, time, colour ... (colours as numbers) */
	void ParseFloatArray(const std::vector<float> &values);

	std::vector<float> _times;
	std::vector<uint32_t> _colors;
};

/** Points in a plane. */
class PointCurveEvaluater {
public:
	vec2 eval(float time) const;

	std::vector<float> _times;
	std::vector<vec2> _points;
};

/** A pair of curves: `eval(time, mix)` is the lower one at `time` times (1 - mix) plus the upper one times `mix`. */
class MinMaxFloatCurveEvaluater {
public:
	float eval(float time, float mix) const;
	/** An odd number of values has -10000 between the array of the lower curve and the array of the upper one, an even
	 *  number is cut in two. Each of them is time, value, time, value ... */
	void ParseFloatArray(const std::vector<float> &values);

	FloatCurveEvaluater _min;
	FloatCurveEvaluater _max;
};

/** 0x50 bytes. A pool slot is free when its `_age` is -1. */
struct Particle {
	float _x = 0.0f;
	float _y = 0.0f;
	float _size = 0.0f;
	float _rotation = 0.0f;
	float _alpha = 0.0f;
	uint8_t _r = 0;
	uint8_t _g = 0;
	uint8_t _b = 0;
	uint8_t _pad17 = 0;
	float _age = 0.0f;
	float _life = 0.0f;
	float _frameTime = 0.0f;
	float _spin = 0.0f;
	float _weight = 0.0f;
	float _velocity = 0.0f;
	float _direction = 0.0f;
	float _angularVelocity = 0.0f;
	float _motionRandomness = 0.0f;
	float _baseSize = 0.0f;
	float _visibility = 0.0f;
	float _pad44 = 0.0f;
	int64_t _frame = 0;
};

/** The picture of a particle in the texture of its container (0x24 bytes): where it is, in parts of the texture. */
struct ParticleSprite {
	float _u = 0.0f;
	float _v = 0.0f;
	float _w = 0.0f;
	float _h = 0.0f;
	float _half1 = 0.5f;
	float _half2 = 0.5f;
	float _centerX = 0.5f;
	float _centerY = 0.5f;
	float _aspect = 1.0f;
};

/** The basic emitter: it makes particles from nothing (the position of the particle stays what it was). 0x5B8 bytes. */
class Emitter {
public:
	Emitter();
	virtual ~Emitter();

	virtual void Update(Particle &particle);
	virtual void Emit(Particle &particle);
	virtual void UpdateEmitter(float step);

	/** The things that every kind of emitter does for a new particle (everything but its place, direction and speed). */
	void EmitBasic(Particle &particle);
	/** The direction and the speed of a new particle (the last of what each Emit() does). */
	void emitDirection(Particle &particle);

	vec2 _center;
	int _currentLoop = 0;
	int _loops = 0;
	float _length = 0.0f;
	float _angle = 0.0f;
	float _radius = 0.0f;
	float _innerRadius = 0.0f;
	float _sizeX = 0.0f;
	float _sizeY = 0.0f;
	bool _directionToRotation = false;
	float _directionToRotationOffset = 0.0f;
	float _time = 0.0f;
	float _duration = 1.0f;
	float _phase = 0.0f;
	float _emitRemainder = 0.0f;

	MinMaxFloatCurveEvaluater _emissionDirection;
	MinMaxFloatCurveEvaluater _life;
	MinMaxFloatCurveEvaluater _velocity;
	MinMaxFloatCurveEvaluater _size;
	MinMaxFloatCurveEvaluater _weight;
	MinMaxFloatCurveEvaluater _spin;
	MinMaxFloatCurveEvaluater _angularVelocity;
	MinMaxFloatCurveEvaluater _motionRandomness;
	MinMaxFloatCurveEvaluater _visibility;
	MinMaxFloatCurveEvaluater _rotation;
	FloatCurveEvaluater _velocityOverLife;
	FloatCurveEvaluater _sizeOverLife;
	FloatCurveEvaluater _weightOverLife;
	FloatCurveEvaluater _spinOverLife;
	FloatCurveEvaluater _angularVelocityOverLife;
	FloatCurveEvaluater _motionRandomnessOverLife;
	FloatCurveEvaluater _visibilityOverLife;
	FloatCurveEvaluater _numberOfEmitted;
	ColorCurveEvaluater _colorOverLife;
};

/** Particles on a square ring (`_radius` the outside, `_innerRadius` the inside half-size). */
class SquareEmitter : public Emitter {
public:
	void Emit(Particle &particle) override;
};

/** Particles on a disk (a ring when `_innerRadius` is more than 0). */
class CircleEmitter : public Emitter {
public:
	void Emit(Particle &particle) override;
};

/** Particles in a box of `_sizeX` x `_sizeY` around the center. */
class BoxEmitter : public Emitter {
public:
	void Emit(Particle &particle) override;
};

/** Particles on a line of `_length` through the center at `_angle`. 0x5C0 bytes. */
class LineEmitter : public Emitter {
public:
	void Emit(Particle &particle) override;
	void UpdateEmitter(float step) override;

	float _cos = 0.0f;
	float _sin = 0.0f;
};

/** Particles at the center. */
class PointEmitter : public Emitter {
public:
	void Emit(Particle &particle) override;
};

/** Particles at the places of a picture whose alpha is 128 or more. 0x600 bytes. */
class ImageEmitter : public Emitter {
public:
	void Emit(Particle &particle) override;

	/** Reads the picture `path` and keeps the places of its pixels: `mode` 1 also keeps their colours (they become the
	 *  colours of the particles). */
	void CreateWithImage(const char *path, int mode);

	struct Point {
		float _x;
		float _y;
	};

	std::vector<Point> _points;
	std::vector<uint32_t> _colors;
	int _width = 0;
	int _height = 0;
	int _imageType = 0;
	std::string _path;
};

/** The value on the way from `a` to `b` when `f` (0 to 1) of it is gone. */
float EaseLinear(float f, float a, float b);
vec2 EaseLinear(float f, vec2 a, vec2 b);
uint32_t EaseLinearColor(float f, uint32_t a, uint32_t b);

class ParticleContainer {
public:
	ParticleContainer();
	~ParticleContainer();

	ParticleContainer(const ParticleContainer &) = delete;
	ParticleContainer &operator=(const ParticleContainer &) = delete;

	/** One step. */
	void Update(bool usePhase, const vec2 &pos, float phase, bool updateChildren);
	void Draw();

	int _creationRate = 0;
	int _maximum = 0;
	int _count = 0;
	int _warmup = 0;
	float _unknown10 = 1.0f;
	Emitter *_emitter = nullptr;
	std::vector<Particle> _particles;
	std::vector<ParticleSprite> _sprites;
	std::vector<ParticleContainer> _children;
	std::vector<float> _vertices;
	std::vector<std::string> _images;
	TPictureIO *_picture = nullptr;
	TSubSysTexture *_texture = nullptr;
	bool _imageRandom = false;
	bool _additive = true;
	double _imageInterval = 0.0;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_PARTICLE_HADUKEN_H
