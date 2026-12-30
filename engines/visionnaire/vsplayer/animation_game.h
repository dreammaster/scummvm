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

#ifndef VISIONNAIRE_VSPLAYER_ANIMATION_GAME_H
#define VISIONNAIRE_VSPLAYER_ANIMATION_GAME_H

// An animation shown in the game. TODO: 3D model and Spine animations are not implemented.

#include "common/std/list.h"
#include "common/std/vector.h"
#include "visionnaire/vsplayer/managed/t_animation_owner.h"
#include "visionnaire/stubs/wx_stub.h"
#include "visionnaire/datastruct/v_list.h"
#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/vscommon/c_animation.h"

namespace Visionnaire {

class TManagedObject;

class TGAnimation : public TCAnimation {
public:
	TGAnimation(const TVisObjRef &active, const TVisObjRef &animation);
	~TGAnimation() override;

	/** Starts the animation (see TCAnimation) and calls the "animation started"
	 *  hook. */
	void Start(bool reverse, float scale) override;
	/** The shown sprite is not needed again: a last loop of an animation that
	 *  is not preloaded, not random and has started. */
	bool CanRemoveCurrentSprite() const override;
	/** Plays what the animation's frames hold for the sprite that was just
	 *  selected: its sound (when the object is on the shown scene) and its
	 *  action. */
	void NextSpriteSelected() const override;

	/** Tells all owners that the animation has stopped, and forgets them. */
	void NotifyOwnersAnimationFinished();
	/** Removes an owner (it must be one). */
	void DetachOwner(TAnimationOwner *owner);
	void SetParallax(int x, int y);

	/** Called before drawing: makes sure the current sprite's picture is loaded. */
	void Prepare();
	/** Draws the current sprite with the properties of the owning object. */
	void Draw(float alpha, unsigned int color, int frame);
	/** Draws the skeleton of a Spine animation mixed with those of `overlays`; does nothing without one. */
	void DrawMixed(float alpha, unsigned int color, const Std::vector<TGAnimation *> &overlays);
	void DrawWithLightMap(float alpha, void *lightMap, int frame);

	/** After the game was paused (a menu) the timer is moved on by the time it was
	 *  stopped. */
	void ContinueStoppedAnimation();
	bool IsPreloaded() const;
	void SetStartedByUser(bool startedByUser);

	/** Restores the running state from its saved TSAnimation record (the
	 *  timer, the current sprite). */
	void Load();
	/** Prepares the record for saving: keeps it (with the time it was called) when
	 *  the animation is preloaded or was started by the player and still runs,
	 *  else marks it temporary. */
	void Save();

	static void ClearAnimations();
	static void SaveAnimations();
	/** Rebuilds the running animations from the saved TSAnimation records. */
	static void LoadAnimations();
	/** The per-frame update of all running animations; ends and deletes them. */
	static void ContinueAnimations();
	/** Suspend/resume every running animation on entering/leaving a menu scene
	 *  (animations of the scenes that are menus keep running). */
	static void StopRunningAnimations();
	static void ContinueStoppedAnimations();
	/** Hands an animation that was running on `object` before the object was
	 *  rebuilt to the new object. */
	static void ReattachAnimations(TManagedObject &object);

	/** Starts (or shows again) the animation `dataObject` on behalf of `owner` and
	 *  returns it (null when it has no frames, or is a stale one). `frame` (1 based;
	 *  negative: from the start) only applies to a preloaded one that is shown. */
	static TGAnimation *StartAnimation(const TVisObjRef &dataObject, TAnimationOwner *owner, bool reverse,
	                                   float scale, int frame);
	/** Starts an animation for the script interface; always a new one, owned by
	 *  nobody. */
	static TGAnimation *StartLuaAnimation(const TVisObjRef &dataObject, bool reverse, float scale);

	/** Stops `animation` being displayed on behalf of `owner`: when it has other owners it keeps running. */
	static void HideAnimation(TGAnimation *animation, TManagedObject *owner);
	/** The same for an owner that only implements the narrower TAnimationOwner
	 *  interface (TCursorControl isn't a TManagedObject). */
	static void HideAnimation(TGAnimation *animation, TAnimationOwner *owner);
	/** Hides whatever animation is currently tied to `dataObject`, wherever it is
	 *  being shown. */
	static void HideAnimation(const TVisObjRef &dataObject);
	/** Frees what was preloaded for `dataObject`'s animation (a running one that
	 *  is preloaded is stopped and deleted). */
	static void UnloadAnimation(const TVisObjRef &dataObject);
	/** Keeps the pictures of `dataObject`'s animation loaded: marks the running
	 *  animation as preloaded, or creates an idle preloaded one. */
	static void PreloadAnimation(const TVisObjRef &dataObject);

	/** Whether the animation of `dataObject` is running. */
	static bool AnimationIsRunning(const TVisObjRef &dataObject);
	/** The animation whose running state (TSAnimation record) is `state`, or the
	 *  one that plays the data object; null when there is none. */
	static TGAnimation *GetAnimationByObject(const TVisObjRef &state);
	static TGAnimation *GetAnimation(const TVisObjRef &dataObject);
	/** The animation `name` of a scene object; with a second name the one of
	 *  that name below the first. An empty reference when there is none. */
	static TVisObjRef GetObjectAnimationByName(const TVisObjRef &object, const wxString &name);
	static TVisObjRef GetObjectAnimationByName(const TVisObjRef &object, const wxString &name,
	                                           const wxString &subName);
	/** The animation `name` of a character, looked up in the animations of its
	 *  outfits. */
	static TVisObjRef GetCharacterAnimationByName(TVisObjRef &character, wxString &name);
	/** The running state of the running animation of that name / data id. */
	static TVisObjRef GetAnimationByName(const wxString &name);
	static TVisObjRef GetAnimationById(int id);
	/** The running state of every running animation. */
	static void GetAnimations(TVList &list);

	static void RegisterEventHandlerAnimStarted(const wxString &handler);
	static void RegisterEventHandlerAnimStopped(const wxString &handler);
	/** The registered names of the Lua event handlers called when an animation
	 *  starts / stops. */
	static wxString GetEventHandlerAnimStarted();
	static wxString GetEventHandlerAnimStopped();

	/** The lines of text the debugger shows for the animation at `position` of the running ones (added to `lines`). */
	static void GetAnimationDetails(Std::list<TGAnimation *>::iterator position, Std::list<wxString> &lines);
	/** The details of all running animations (with `onlyPreloaded` only the preloaded ones that are not cursors). */
	static void PrintRunningAnimations(Std::list<wxString> &lines, bool onlyPreloaded);
	/** Draws the running animation number `index` in a 256 by 256 frame at `position` (and moves that down by a frame)
	 *  and adds its details to `lines`. */
	static void DrawAnimation(int index, wxPoint &position, unsigned int color, float alpha, Std::list<wxString> &lines,
	                          bool drawFirstSprite);

	static unsigned long GetAnimationCount();
	/** The memory the pictures of all running animations take. */
	static long GetSizeOfAllAnimations();
	static Std::list<TGAnimation *> &GetRunningAnimations();

private:
	/** The shared tail of the hide functions: ends the animation at `position` of
	 *  the list (and removes it unless it is preloaded). */
	static void hideAnimation(Std::list<TGAnimation *>::iterator position, const TVisObjRef &dataObject);

	Std::vector<TAnimationOwner *> _owners;
	TVList _frames;
	TVisObjRef _ownerObject;

	static Std::list<TGAnimation *> *RunningAnimations;
	static wxString *EventHandlerAnimStarted;
	static wxString *EventHandlerAnimStopped;

public:
	/** The objects the class keeps: made and freed by the engine. */
	static void initStatics();
	static void deinitStatics();
};

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSPLAYER_ANIMATION_GAME_H
