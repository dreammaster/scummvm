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

#include "visionnaire/vsplayer/particles_game.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

namespace {

const int kBufferSize = 0x100000;
const int kCurveEntries = 100;
const int kFileVersion = 6;

/** The fields in the order of the file, up to the four colour curves. */
const struct {
	bool isFloat;
	int field;
} kHeaderFields[] = {
	{false, kParticleMaterialMode}, {false, kParticleTilesX}, {false, kParticleTilesY}, {false, kParticleType},
	{false, kParticlePosX}, {false, kParticlePosY}, {false, kParticleRotationX}, {false, kParticleRotationZ},
	{false, kParticleEmitterType}, {false, kParticlePhiX}, {false, kParticlePhiY}, {false, kParticleEmitterSizeX},
	{false, kParticleEmitterSizeY}, {false, kParticleEmitterSizeZ}, {false, kParticleMaxParticles}, {true, kParticlePerTime},
	{true, kParticleMinSize}, {true, kParticleMaxSize}, {true, kParticleMinVelocity}, {true, kParticleMaxVelocity},
	{false, kParticleMinLife}, {false, kParticleMaxLife}, {false, kParticleMinColor}, {false, kParticleMaxColor},
	{false, kParticleBlendColor0}, {false, kParticleBlendColor1}, {false, kParticleBlendColor2}, {false, kParticleBlendColor3},
};
const int kHeaderCount = sizeof(kHeaderFields) / sizeof(kHeaderFields[0]);

/** The field that Load() sets at a place of the header: the same as Save() reads, except that the position is set in the
 *  fields kParticleXPos and kParticleYPos (Save() reads kParticlePosX and kParticlePosY there). */
int loadField(int index) {
	if (index == 4)
		return kParticleXPos;
	if (index == 5)
		return kParticleYPos;
	return kHeaderFields[index].field;
}

const int kForceFields[] = {kParticleForceStrength, kParticleForceRotationX, kParticleForceRotationZ, kParticleForceXPos,
                            kParticleForceYPos, kParticleForceZPos, kParticleForceBlend};

/** Puts a curve (a float and an int for each of the 100 control points). A curve of another size is `fillValue` for every
 *  point, and only the first and the last point are set. */
void putCurve(uint8_t *&at, const TVisObjRef &particle, int floats, int ints, float fillValue) {
	std::vector<float> curve;
	std::vector<int> points;

	particle.GetFloats(floats, curve);
	particle.GetInts(ints, points);

	bool fromData = curve.size() == kCurveEntries && points.size() >= kCurveEntries;

	for (int i = 0; i < kCurveEntries; i++) {
		float value = fromData ? curve[i] : fillValue;
		int flag = fromData ? points[i] : ((i == 0 || i == kCurveEntries - 1) ? 1 : 0);

		memcpy(at, &value, 4);
		memcpy(at + 4, &flag, 4);
		at += 8;
	}
}

void getCurve(const uint8_t *&at, TVisObjRef &particle, int floats, int ints) {
	std::vector<float> curve(kCurveEntries);
	std::vector<int> points(kCurveEntries);

	for (int i = 0; i < kCurveEntries; i++) {
		memcpy(&curve[i], at, 4);
		memcpy(&points[i], at + 4, 4);
		at += 8;
	}
	particle.SetValue(floats, curve, TSendEventEnum::kSendEvent);
	particle.SetValue(ints, points, TSendEventEnum::kSendEvent);
}

void defaultCurve(TVisObjRef &particle, int floats, int ints) {
	std::vector<float> curve(kCurveEntries, 0.0f);
	std::vector<int> points(kCurveEntries, 0);

	points[0] = 1;
	points[kCurveEntries - 1] = 1;
	particle.SetValue(floats, curve, TSendEventEnum::kSendEvent);
	particle.SetValue(ints, points, TSendEventEnum::kSendEvent);
}

} // End of anonymous namespace

// The file is the int array of the original.
bool TGParticleEmitter::Save(const char *filename, const TVisObjRef &particle) {
	std::vector<uint8_t> buffer(kBufferSize, 0);
	uint8_t *at = buffer.data();
	int version = kFileVersion;

	memcpy(at, &version, 4);
	at += 4;

	for (int i = 0; i < kHeaderCount; i++) {
		if (kHeaderFields[i].isFloat) {
			float value = particle.GetFloat(kHeaderFields[i].field);

			memcpy(at, &value, 4);
		} else {
			int value = particle.GetInt(kHeaderFields[i].field);

			memcpy(at, &value, 4);
		}
		at += 4;
	}

	for (int curve = 0; curve < 4; curve++)
		putCurve(at, particle, kParticleBlendColorCurve0 + curve, kParticleColorControlPoints0 + curve, 0.0f);

	int forceType = particle.GetInt(kParticleForceType);

	memcpy(at, &forceType, 4);
	at += 4;
	for (int field : kForceFields) {
		float value = particle.GetFloat(field);

		memcpy(at, &value, 4);
		at += 4;
	}
	putCurve(at, particle, kParticleBlendSizeCurve, kParticleSizeControlPoints, 1.0f);

	std::wstring path = particle.GetPath(kParticleTexture).GetFullPath().ToStdWstring();

	for (wchar_t character : path) {
		uint32_t unit = (uint32_t)character;

		memcpy(at, &unit, 4);
		at += 4;
	}
	at += 4; // (the null character: the buffer is zero)

	int stages = particle.GetInt(kParticleActiveStages);

	memcpy(at, &stages, 4);
	at += 4;
	putCurve(at, particle, kParticleBlendTilesCurve, kParticleBlendTilesControlPoints, 1.0f);

	int maxTile = particle.GetInt(kParticleBlendMaxTile);

	memcpy(at, &maxTile, 4);
	at += 4;

	FILE *file = fopen(filename, "wb");

	if (!file)
		return false;

	fwrite(buffer.data(), 4, (size_t)(at - buffer.data()) / 4, file);
	fclose(file);
	return true;
}

// An older version ends earlier: 1 has no path (it is empty), 2 has no active stages (1), 3 has no tiles curve
// (the defaults: zeros, the first and the last point set), 4 has no largest tile, 5 no camera.
bool TGParticleEmitter::Load(const char *filename, TVisObjRef &particle) {
	std::vector<uint8_t> buffer(kBufferSize, 0);
	FILE *file = fopen(filename, "rb");

	if (!file)
		return false;

	fread(buffer.data(), 1, kBufferSize, file);

	int version;

	memcpy(&version, buffer.data(), 4);
	const uint8_t *at = buffer.data() + 4;

	auto readInt = [&](int field) {
		int value;

		memcpy(&value, at, 4);
		particle.SetValue(field, value, TSendEventEnum::kSendEvent);
	};
	auto readFloat = [&](int field, int offset) {
		float value;

		memcpy(&value, at + offset, 4);
		particle.SetValue(field, value, TSendEventEnum::kSendEvent);
	};

	if (version > 0) {
		for (int i = 0; i < kHeaderCount; i++) {
			if (kHeaderFields[i].isFloat)
				readFloat(loadField(i), 0);
			else
				readInt(loadField(i));
			at += 4;
		}

		for (int curve = 0; curve < 4; curve++)
			getCurve(at, particle, kParticleBlendColorCurve0 + curve, kParticleColorControlPoints0 + curve);

		readInt(kParticleForceType);
		at += 4;
		for (int field : kForceFields) {
			readFloat(field, 0);
			at += 4;
		}
		getCurve(at, particle, kParticleBlendSizeCurve, kParticleSizeControlPoints);
	}

	if (version <= 1) {
		particle.SetValue(kParticleTexture, TCharHolder(), TSendEventEnum::kSendEvent);
		particle.SetValue(kParticleActiveStages, 1, TSendEventEnum::kSendEvent);
	} else {
		std::wstring path;
		size_t length = 0;

		for (;; length++) {
			uint32_t unit;

			memcpy(&unit, at + length * 4, 4);
			if (!unit)
				break;
			path += (wchar_t)unit;
		}
		at += (length + 1) * 4;

		wxFileName name(path);

		name.NormalizePath();
		particle.SetValue(kParticleTexture, TCharHolder(name), TSendEventEnum::kSendEvent);

		if (version == 2) {
			particle.SetValue(kParticleActiveStages, 1, TSendEventEnum::kSendEvent);
		} else {
			readInt(kParticleActiveStages);
			at += 4;
		}
	}

	if (version > 3)
		getCurve(at, particle, kParticleBlendTilesCurve, kParticleBlendTilesControlPoints);
	else
		defaultCurve(particle, kParticleBlendTilesCurve, kParticleBlendTilesControlPoints);

	if (version > 4) {
		readInt(kParticleBlendMaxTile);
		if (version > 5) {
			readFloat(kParticleContainerCameraZPosition, 4);
			readFloat(kParticleContainerCameraZoom, 8);
		}
	}

	fclose(file);
	return true;
}

} // End of namespace Visionnaire
