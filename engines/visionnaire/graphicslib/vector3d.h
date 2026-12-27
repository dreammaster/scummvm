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

#ifndef VISIONNAIRE_GRAPHICSLIB_VECTOR3D_H
#define VISIONNAIRE_GRAPHICSLIB_VECTOR3D_H

// The file names of the original are not known; the names here are invented.

namespace Visionnaire {

struct idVec3 {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
};

class TMatrix3;

class kexVec3 : public idVec3 {
public:
	kexVec3 operator+(const kexVec3 &other) const;
	kexVec3 &operator+=(const kexVec3 &other);
	kexVec3 operator-(const kexVec3 &other) const;
	kexVec3 &operator-=(const kexVec3 &other);
	float Dot(const kexVec3 &other) const;
	kexVec3 operator*(float scale) const;
	kexVec3 &operator*=(float scale);
	kexVec3 operator/(float divisor) const;
};

class TVector3D : public kexVec3 {
public:
	TVector3D() = default;
	TVector3D(float x_, float y_, float z_) {
		x = x_;
		y = y_;
		z = z_;
	}
	TVector3D(const kexVec3 &other) : kexVec3(other) {
	}

	float Length() const;
	/** Makes the vector one long (no check for a vector of no length). */
	void Unit();
	/** The part of `other` that is along this vector: (this . other) / |this|^2 times this. */
	TVector3D Project(const TVector3D &other) const;
	/** The vector becomes the matrix times it (the matrix on the left of the column). */
	void Rotate(const TMatrix3 &matrix);
	/** Turns the vector round an axis by an angle (the other two coordinates turn). */
	void RotateX(float angle);
	void RotateY(float angle);
	void RotateZ(float angle);
	bool operator==(const TVector3D &other) const;
	/** The vector (as a row) times the matrix. */
	TVector3D operator*(const TMatrix3 &matrix) const;
	TVector3D &operator/=(float divisor);
	/** The cross product. */
	TVector3D operator%(const TVector3D &other) const;
};

/** Four floats (what a TMatrix4 multiplies). */
struct TVector4 {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float w = 0.0f;
};

class idMat3 {
public:
	bool Compare(const idMat3 &other) const;
	/** The row `vector` times the matrix. */
	idVec3 operator*(const idVec3 &vector) const;

	float _m[9];  // the nine elements, in row order
};

class TMatrix3 : public idMat3 {
public:
	TMatrix3 operator+(const TMatrix3 &other) const;
	TMatrix3 &operator+=(const TMatrix3 &other);
	TMatrix3 operator-(const TMatrix3 &other) const;
	TMatrix3 &operator-=(const TMatrix3 &other);
	TMatrix3 operator*(const TMatrix3 &other) const;
	TMatrix3 &operator*=(const TMatrix3 &other);
	TMatrix3 operator*(float scale) const;
	TMatrix3 &operator*=(float scale);

	void Identity();
	void Transpose();
	void RotationX(float angle);
	void RotationY(float angle);
	void RotationZ(float angle);
};

TMatrix3 operator*(float scale, const TMatrix3 &matrix);

class TMatrix4 {
public:
	/** A camera: the matrix turns the way that `up` is made right-angled to `direction` (the position is not used). The columns are
	 *  the cross product of up and direction, up, and direction; the translation row is 0. */
	void SetCamera(const TVector3D &position, const TVector3D &direction, const TVector3D &up);
	/** The same with the direction from two angles: (cos a sin b, sin a sin b, cos b). */
	void SetCamera(float angleA, float angleB, const TVector3D &up);
	/** A perspective projection: m00 = m11 = nearPlane / halfSize, m22 = far / (far - near), m23 = 1, m32 = -near * far / (far - near). */
	void SetProjection(float nearPlane, float farPlane, float halfSize);
	/** The same for a frustum of a width and a height at the near plane. */
	void SetProjection(float nearPlane, float farPlane, float width, float height);
	void Identity();
	void Transpose();
	void RotationX(float angle);
	void RotationY(float angle);
	void RotationZ(float angle);
	void Translate(float x, float y, float z);
	void Scale(float x, float y, float z);

	bool operator==(const TMatrix4 &other) const;
	TMatrix4 operator+(const TMatrix4 &other) const;
	TMatrix4 &operator+=(const TMatrix4 &other);
	TMatrix4 operator-(const TMatrix4 &other) const;
	TMatrix4 &operator-=(const TMatrix4 &other);
	TMatrix4 operator*(const TMatrix4 &other) const;
	TMatrix4 &operator*=(const TMatrix4 &other);
	/** The row `vector` times the matrix. */
	TVector4 operator*(const TVector4 &vector) const;
	TMatrix4 operator*(float scale) const;
	TMatrix4 &operator*=(float scale);

	float _m[16];  // the sixteen elements, in row order
};

TMatrix4 operator*(float scale, const TMatrix4 &matrix);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_GRAPHICSLIB_VECTOR3D_H
