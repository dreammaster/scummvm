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

#ifndef VISIONNAIRE_VSPLAYER_TG_WAY_SYSTEM_H
#define VISIONNAIRE_VSPLAYER_TG_WAY_SYSTEM_H

#include "common/std/vector.h"
#include "visionnaire/stubs/glm_stub.h"
#include "visionnaire/vscommon/t_point_size.h"
#include "visionnaire/baselib/t_polygon_list.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/p2t/p2t.h"

namespace Visionnaire {

class TVisionaireObject;

class TGWaySystem : public TPointSize {
public:
	TGWaySystem();
	~TGWaySystem();

	/** Builds the outline polygons, the way points and the triangulation from a
	 *  TTWaySystem object; false when it has no outline (and fewer than three
	 *  points). */
	bool SetWaySystem(const TVisObjRef &waySystem);

	/** Finds a way from `from` to `to` (both positions on the scene) that ends at
	 *  the way point `wayPoint`; false when there is none. */
	bool CalculateWay(const TVisObjRef &wayPoint, const wxPoint &from, const wxPoint &to);
	/** The way to a `to` that is outside the walkable area: to the point of its
	 *  outline that lies nearest the direction of `to` (within 80 degrees); true
	 *  also when `to` is inside the area (the way is `to` itself). */
	bool CalculateWayTriangles(const wxPoint &from, const wxPoint &to);
	/** Moves `position` by `speed` along the way; sets `angle` to the direction
	 *  (degrees) it is going. True when the destination has been reached. */
	bool GetNextPosition(wxRealPoint &position, int *angle, float speed);

	/** A position that is inside the walkable area: the one given, or the nearest
	 *  point of the nearest triangle. */
	wxPoint CheckPosition(const wxPoint &position);

	/** Walk straight to `destination` (no way). */
	void SetDestination(const wxPoint &destination);
	/** Where the way ends: the last way point when walking along way points,
	 *  else the destination ((-1, -1) when the way is empty). */
	wxPoint GetDestination() const;
	/** (Night of the Rabbit) The way is the list of points that a script gave: they are walked to from the first. */
	void SetPath(const Std::vector<wxPoint> &path);
	/** The direction (degrees) from `position` to the destination. */
	int GetDirectionToNextDestination(const wxPoint &position) const;
	bool IsWalkingToWayPoint() const;

	/** Whether the segment crosses the outline. */
	bool CheckCrossBorders(const wxPoint &first, const wxPoint &second) const;
	/** Whether two way points are linked, directly or through others. */
	bool IsConnected(const TVisObjRef &first, const TVisObjRef &second) const;

	/** The way point nearest to the position. */
	TVisObjRef GetPointNextTo(const wxPoint &position);
	/** The way point nearest to the position that can be seen from it; `points`
	 *  gets every way point that can be. */
	TVisObjRef GetAllPointsNextTo(const wxPoint &position, TVList &points);

	// The size system of TPointSize, forwarded.
	void SetNoLines(int lines);
	int GetNoLines() const;
	float GetCalculatedSize(const wxPoint &position) const;
	void UpdateSizeSystem();

	/** The comparison the way points are sorted by: nearer to destinationForCmp. */
	static bool ClosestPoint(const TVisionaireObject *first, const TVisionaireObject *second);
	/** The position ClosestPoint() measures from (the end way point's). */
	static wxPoint destinationForCmp;

private:
	/** The depth first search over the linked way points, from `wayPoint` to
	 *  _targetWayPoint; keeps the shortest way found (in _path). */
	bool SearchWay(TVisionaireObject *wayPoint);

	TPolygonList _borders;
	TVList _wayPoints;
	Std::vector<wxPoint> _path;
	int _pathIndex;
	bool _angleKnown;
	int _bestLength;
	int _currentLength;
	TVisObjRef _targetWayPoint;
	TVList _route;
	Std::vector<p2t::CDT *> _triangulations;
	Std::vector<p2t::Triangle *> _triangles;
	Std::vector<Std::vector<p2t::Point *> > _trianglePoints;
	wxPoint _destination;
	bool _headingForDestination;
	bool _walkingToWayPoint;
};

/** Positions of the candidates CalculateWayTriangles() considered (a debug aid:
 *  the overlay draws them). */
extern Std::vector<wxPoint> *drawPoints;

/** A float pair (the original's `point`). */
struct point {
	float x, y;
};

/** Whether the point is inside the triangle (the sign of its barycentric
 *  coordinates); caches the area in the triangle. */
bool PointInTriangle(p2t::Triangle &triangle, const wxPoint &position);
/** The same with a tolerance of 0.2 outside the edges. */
bool PointInTriangleTolerant(p2t::Triangle &triangle, const wxPoint &position);
/** The point of the triangle nearest to the position. */
point closesPointOnTriangle(p2t::Point *first, p2t::Point *second, p2t::Point *third, const wxPoint &position);
/** The intersections of the segment p1-p2 with the circle of the given radius
 *  around `center`; both set when it crosses twice (twice the same when once);
 *  false when none is on the segment. */
bool circleLineSegmentIntersection(const glm::vec2 &first, const glm::vec2 &second, const glm::vec2 &center,
                                   double radius, glm::vec2 &intersection1, glm::vec2 &intersection2);
/** The difference of two directions in degrees (0 to 180). */
int angleDist(int first, int second);
/** The indices of the values in ascending order of the values. */
void argsort(const Std::vector<int> &values, Std::vector<size_t> &indices);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_WAY_SYSTEM_H
