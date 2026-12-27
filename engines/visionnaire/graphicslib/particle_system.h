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

#ifndef VISIONNAIRE_GRAPHICSLIB_PARTICLE_SYSTEM_H
#define VISIONNAIRE_GRAPHICSLIB_PARTICLE_SYSTEM_H

#include "common/std/vector.h"
#include "visionnaire/baselib/sort.h"
#include "visionnaire/graphicslib/vector3d.h"

namespace Visionnaire {

class TPictureIO;

/** A number from 0 to 65535 from the generator of the particles. */
unsigned Rand0();
/** A number from 0 to `limit` - 1 (the product of Rand0() and `limit`, less the 16 low bits). */
unsigned Rand(unsigned limit);
void Randomize();
/** The colour (0xRRGGBB) that is `factor` of `a` and the rest of `b`, each channel cut to a whole number. */
int BlendColors(int a, int b, float factor);

class TParticleEmitter {
public:
	/** What a particle has (see above). */
	enum ParticleType {
		kBillboard = 0,     ///< 5 numbers
		kRandomTile = 1,    ///< 7: a tile of the picture, by chance
		kStreak = 2,        ///< 8: the place it was
		kAnimatedTile = 3   ///< 10: two tiles that it goes through
	};

	TParticleEmitter();
	virtual ~TParticleEmitter();

	/** The emitter has room for `maxParticles` of this type (the particles it had are let go). */
	void InitEmitter(int maxParticles, ParticleType type);
	/** Lets all of the particles go. */
	void Clear();
	/** The emitter makes particles at a point, going `direction` (the matrix of the emitter is made from it) in a cone
	 *  of two angles. */
	void SetEmitter(const TVector3D &position, const TVector3D &direction, float spreadX, float spreadY);
	/** The emitter makes particles in the box between two corners. */
	void SetEmitter(const TVector3D &corner1, const TVector3D &corner2, const TVector3D &direction, float spreadX,
	                float spreadY);
	/** The matrix that turns a direction made for the cone round z into the direction (a yaw, then a pitch, transposed). */
	void SetDirection(const TVector3D &direction);
	/** One step: the particles move, change and die; new ones are made; the keys for the sorting by depth are made. */
	bool IncTime();
	/** The ranks of the particles, the farthest from the viewer first (z, smallest first); a rank is the index times the
	 *  stride of `_particles`. */
	const uint32 *GetSorterIndices();
	int Update() {
		return 0;
	}
	int Paint() {
		return 0;
	}

	float _emitRemainder = 0.0f;
	TVector3D _position;
	TVector3D _boxMin;
	TVector3D _boxMax;
	TVector3D _boxSize;
	TVector3D _direction;
	float _spreadX = 0.0f;
	float _spreadY = 0.0f;
	TMatrix3 _rotation;
	RadixSort _sorter;
	int _tilesX = 1;
	int _tilesY = 1;
	int _maxTile = 0;
	int _geometry = 0;
	int _particleType = 0;
	int _forceType = 0;
	int _materialMode = 0;
	int _unknown14B4 = -1;
	float _unknown14B8 = 1.0f;
	float *_particles = nullptr;
	int _particleStride = 0;
	float *_motions = nullptr;
	int _motionStride = 7;
	int _maxParticles = 0;
	int _count = 0;
	float _perTime = 10.0f;
	TVector3D _forcePosition;
	TVector3D _force;
	float _forceRotationX = 0.0f;
	float _forceRotationZ = 0.0f;
	float _forceStrength = 0.0f;
	float _forceBlend = 0.99899f;
	float _minSize = 0.03f;
	float _maxSize = 0.3f;
	float _unknown1518 = 1.0f;
	float _minVelocity = 1.0f;
	float _maxVelocity = 1.0f;
	int _minLife = 10000;
	int _maxLife = 10000;
	int _minColor = 0xFFFFFF;
	int _maxColor = 0xFFFFFF;
	int _activeStages = 1;
	int _stageColors[4];
	float _stageCurves[4][100];
	float _sizeCurve[100];
	float _tileCurve[100];
	float _pixelScale = 0.0f;
	float _scaleFactor = 1.0f;
};

class TParticleSystem {
public:
	TParticleSystem();
	virtual ~TParticleSystem();

	/** Lets the emitters and their textures go. */
	void Clear();
	/** One step of each emitter. */
	bool IncTime();
	void SetScaleFactor(float factor);
	/** The game is `width` x `height`: the emitters get the scale that the camera has for the height. */
	void SetWindowSize(int width, int height);
	TVector3D GetWindowSize() const;

	Std::vector<TParticleEmitter *> _emitters;
	Std::vector<TPictureIO *> _textures;
	float _scrollX = 0.0f;
	float _scrollY = 0.0f;
	float _cameraZ = -3.0f;
	float _cameraZoom = 0.66666669f;
	float _windowWidth = 0.0f;
	float _windowHeight = 0.0f;
	float _unknown50 = 0.0f;
	float _scaleFactor = 1.0f;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_PARTICLE_SYSTEM_H
