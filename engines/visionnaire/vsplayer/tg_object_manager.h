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

#ifndef VISIONNAIRE_VSPLAYER_TG_OBJECT_MANAGER_H
#define VISIONNAIRE_VSPLAYER_TG_OBJECT_MANAGER_H

#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/vsplayer/tg_detect_info.h"

namespace Visionnaire {

class TGCharacter;
class TManagedObject;
enum class TMouseEventEnum;

class TGObjectManager {
public:
	// Assigns straight into the registered hook name.
	void RegisterHookFunctionGetActionText(const wxString &name) {
		_actionTextHookName = name;
	}

	// Clears the game's own "reached object" link (0x2AE, sending events), releases whatever the cursor is
	// holding, and marks the "held" flag false (without sending events).
	void ResetEventInfo();
	// Clears the game's "reached object" link the same way, without touching the cursor/held flag.
	void ResetCurrentObject();

	// If `item` is the game's current "reached object" link, clears it; if something was also held at that
	// point, releases it via the cursor and clears the "held" flag.
	void RemoveItem(const TVisObjRef &item);
	// A second overload - does nothing at all when nothing is held and `keepIfNotHeld` is true; otherwise clears
	// the "reached object" link, and if something was held, releases it via the cursor and clears the "held"
	// flag (same cleanup as the overload above, just unconditionally on the link).
	void RemoveItem(bool keepIfNotHeld);

	// Sets the game's "reached object" link to `item` and its "held" flag to whether `held` was requested and
	// `item` is non-empty; tells the cursor to pick `item` up or drop whatever it was holding accordingly.
	void SetItem(const TVisObjRef &item, bool held);

	// Builds a TGEventInfo from the game's own current action (0x262)/reached object (0x2AE)/ held (0x2DA) state
	// plus `event`, and dispatches it to _currentObject.
	void HandleEvent(TMouseEventEnum event);

	void ObjectReached(TManagedObject *object);
	// Only forwards to the TManagedObject* overload above when the current character is both in the current
	// scene and is `character` itself; looks up `target`'s own object in the current scene first.
	void ObjectReached(TGCharacter &character, TVisObjRef &target);

	// Snapshots the game's current "action" (0x262), "reached object" (0x2AE), and "held" (0x2DA) state into its
	// own saved fields (0x1E3/0x1E4/0x1E5), plus the mouse event that triggered it (0x267).
	void SaveEventInfo(TMouseEventEnum event);

	// Fires a "mouse left" TGEventInfo dispatch on the old _currentObject (if its own game-data reference
	// resolves to a real TVisionaire) and a "mouse entered" one on `object`, then updates _currentObject and the
	// game's "reached object" link (0x2AF).
	void MouseMove(TManagedObject *object);

	// Clears whichever of _savedObject/_currentObject refers to the same object as `item`, plus the matching
	// saved game-data link (0x1E6 for _savedObject, 0x2AF for _currentObject).
	void NotifyObjectRemoved(const TVisObjRef &item);

	// Snapshots _currentObject into _savedObject, and mirrors it into the game's own "saved object" link (0x1E6,
	// without sending events) - cleared if there's no current object.
	void SaveCurrentObject();

	// Fires the same "mouse left" dispatch as MouseMove() on _currentObject when it's about to be replaced by a
	// different object, then makes _savedObject the new _currentObject, mirrors it into the game's "reached
	// object" link (0x2AF), and fires HandleEvent() to replay it.
	void ExecuteSavedObject();

	// Resolves the game's "saved object" link (0x1E6) back to a real TManagedObject* via
	// TGameControl::GetObject(), or clears _savedObject if the link is empty.
	void SavedObjectChanged();

	// True if there's no current object, or its own game-data reference is empty.
	bool IsCurrentObjectEmpty() const;
	// The current object's packed id's 4th byte must be 2, and its "0x129" field non-zero.
	bool IsCurrentObjectDetectable() const;
	// The current object itself must report walkable, the game's current "action" button must be a standard
	// command, and nothing must currently be held.
	bool IsCurrentObjectWalkable() const;

	// The current object's own reference, or the game's empty-object sentinel if there is none.
	TVisObjRef GetCurrentObject() const;

	void GetDetectInfo(TGDetectInfo &info) const;

	// The current character, but only if it's the one actually in the current scene right now.
	TGCharacter *GetEventCharacter() const;
	// The game's current "action" link (0x262).
	TVisObjRef GetEventCommand() const;
	wxString GetActionText() const;

private:
	TManagedObject *_currentObject = nullptr;
	TManagedObject *_savedObject = nullptr;
	wxString _actionTextHookName;
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_TG_OBJECT_MANAGER_H
