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

#ifndef VISIONNAIRE_VSPLAYER_ACTIONS_TG_ACTION_INFO_H
#define VISIONNAIRE_VSPLAYER_ACTIONS_TG_ACTION_INFO_H

namespace Visionnaire {

enum class TypeActionExecution {
	kValue0 = 0, kValue1 = 1, kValue2 = 2, kValue3 = 3, kValue4 = 4, kValue5 = 5,
	kValue6 = 6, kValue7 = 7, kValue8 = 8, kValue9 = 9, kValue10 = 10, kValue11 = 11,
	kValue12 = 12, kValue13 = 13, kValue14 = 14, kValue15 = 15, kValue16 = 16, kValue17 = 17,
	kValue18 = 18, kValue19 = 19, kValue20 = 20, kValue21 = 21, kValue22 = 22, kValue23 = 23,
	kValue24 = 24, kValue25 = 25, kValue26 = 26, kValue27 = 27, kValue28 = 28, kValue29 = 29,
	kValue30 = 30, kValue31 = 31, kValue32 = 32, kValue33 = 33, kValue34 = 34, kValue35 = 35,
	kValue36 = 36
};

class TGActionInfo {
public:
	int matchedType = 0;
	bool flag4 = false;
	bool flag5 = false;
	bool flag6 = false;
	bool flag7 = false;
	bool flag8 = false;
	// Always false here.
	bool flag9 = false;
	bool flagA = false;
	bool flagB = false;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_ACTIONS_TG_ACTION_INFO_H
