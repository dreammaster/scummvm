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

#ifndef VISIONNAIRE_VSTABLES_RECORDS_H
#define VISIONNAIRE_VSTABLES_RECORDS_H

#include "common/std/list.h"
#include "visionnaire/datastruct/type_grp.h"
#include "visionnaire/datastruct/vis_obj_ref.h"

namespace Visionnaire {

class TVisionaireObject;

class TSAction : public TVisObjRef {
public:
	TSAction() = default;
	explicit TSAction(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TSAnimation : public TVisObjRef {
public:
	TSAnimation() = default;
	explicit TSAnimation(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTActionArea : public TVisObjRef {
public:
	TTActionArea() = default;
	explicit TTActionArea(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTActionPart : public TVisObjRef {
public:
	TTActionPart() = default;
	explicit TTActionPart(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
	static wxString GetNameInList(const TVisionaireObject *object);
};

class TTAnimation : public TVisObjRef {
public:
	TTAnimation() = default;
	explicit TTAnimation(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
	void SetMirrored(bool mirrored);
	/** Whether the animation (data object) plays a 3D model: it belongs to an
	 *  outfit that has a model file. */
	static bool IsModelAnimation(const TVisObjRef &animation);
	/** Whether it plays a skeleton: it belongs to an outfit with model files, or to
	 *  an object that has a model. */
	static bool IsBonesAnimation(const TVisObjRef &animation);
};

class TTAnimationFrame : public TVisObjRef {
public:
	TTAnimationFrame() = default;
	explicit TTAnimationFrame(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTAreaAction : public TVisObjRef {
public:
	TTAreaAction() = default;
	explicit TTAreaAction(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTAudioBus : public TVisObjRef {
public:
	TTAudioBus() = default;
	explicit TTAudioBus(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TVisionaireGame;

class TTBlock : public TVisObjRef {
public:
	TTBlock() = default;
	explicit TTBlock(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTBlockContainer : public TVisObjRef {
public:
	TTBlockContainer() = default;
	explicit TTBlockContainer(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TVisionaireGame;

class TTCharacter : public TVisObjRef {
public:
	/** The lines of the console's list of the characters (by name). */
	static void PrintCharacters(Std::list<wxString> &lines, TVisionaireGame &game);
	TTCharacter() = default;
	explicit TTCharacter(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
	bool AddItem(const TVisObjRef &item, bool scrollIntoView);
	void AddItems(const TVList &items);
	bool RemoveItem(const TVisObjRef &item);
	/** (Night of the Rabbit) Whether the item is one of the character's items. */
	bool HasItem(const TVisObjRef &item) const;
};

class TTClipboardObject : public TVisObjRef {
public:
	TTClipboardObject() = default;
	explicit TTClipboardObject(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
};

class TTCommentSet : public TVisObjRef {
public:
	TTCommentSet() = default;
	explicit TTCommentSet(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTCommentSetEntry : public TVisObjRef {
public:
	TTCommentSetEntry() = default;
	explicit TTCommentSetEntry(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTComponent : public TVisObjRef {
public:
	TTComponent() = default;
	explicit TTComponent(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTCondition : public TVisObjRef {
public:
	/** The lines of the console's list of the conditions (by name). */
	static void PrintConditions(Std::list<wxString> &lines, TVisionaireGame &game);
	TTCondition() = default;
	explicit TTCondition(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
	bool IsTrue(TVList &evaluating) const;
	bool IsTrue() const;
	bool SetTo(bool value);
};

class TTCursor : public TVisObjRef {
public:
	TTCursor() = default;
	explicit TTCursor(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTCurve : public TVisObjRef {
public:
	TTCurve() = default;
	explicit TTCurve(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTDialog : public TVisObjRef {
public:
	TTDialog() = default;
	explicit TTDialog(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTDialogPart : public TVisObjRef {
public:
	TTDialogPart() = default;
	explicit TTDialogPart(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	/** The name an editor gives the part: the position of each dialog part on the way to it ("1.2."),
	 *  then the start of its text. */
	wxString GenerateName() const;

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTEvent : public TVisObjRef {
public:
	TTEvent() = default;
	explicit TTEvent(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTFont : public TVisObjRef {
public:
	TTFont() = default;
	explicit TTFont(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTGame : public TVisObjRef {
public:
	TTGame() = default;
	explicit TTGame(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTInterface : public TVisObjRef {
public:
	TTInterface() = default;
	explicit TTInterface(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
	void SetNextCommand();
};

class TTInterfaceClass : public TVisObjRef {
public:
	TTInterfaceClass() = default;
	explicit TTInterfaceClass(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTLanguage : public TVisObjRef {
public:
	TTLanguage() = default;
	explicit TTLanguage(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTLoading : public TVisObjRef {
public:
	TTLoading() = default;
	explicit TTLoading(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTModel : public TVisObjRef {
public:
	TTModel() = default;
	explicit TTModel(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTObject : public TVisObjRef {
public:
	TTObject() = default;
	explicit TTObject(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
	static bool cmpY(const TVisionaireObject *a, const TVisionaireObject *b);

	/** The name of the object as shown to the player: the text of its name (kObjectName), or the name it has in the
	 *  data when that text is empty. Empty for an empty object. */
	wxString GetLanguageName() const;
};

class TTOutfit : public TVisObjRef {
public:
	TTOutfit() = default;
	explicit TTOutfit(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTParticleContainer : public TVisObjRef {
public:
	TTParticleContainer() = default;
	explicit TTParticleContainer(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTPlugin : public TVisObjRef {
public:
	TTPlugin() = default;
	explicit TTPlugin(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTParticles : public TVisObjRef {
public:
	TTParticles() = default;
	explicit TTParticles(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTPoint : public TVisObjRef {
public:
	TTPoint() = default;
	explicit TTPoint(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTScript : public TVisObjRef {
public:
	TTScript() = default;
	explicit TTScript(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTScriptVariable : public TVisObjRef {
public:
	TTScriptVariable() = default;
	explicit TTScriptVariable(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTShader : public TVisObjRef {
public:
	TTShader() = default;
	explicit TTShader(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTSprite : public TVisObjRef {
public:
	TTSprite() = default;
	explicit TTSprite(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
	void SetPosition(const wxPoint &position);
};

class TTTextLanguage : public TVisObjRef {
public:
	TTTextLanguage() = default;
	explicit TTTextLanguage(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

class TTValue : public TVisObjRef {
public:
	/** The lines of the console's list of the values (by name). */
	static void PrintValues(Std::list<wxString> &lines, TVisionaireGame &game);
	TTValue() = default;
	explicit TTValue(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
	void SetRandomValue(int minimum, int maximum);
};

class TTWaySystem : public TVisObjRef {
public:
	TTWaySystem() = default;
	explicit TTWaySystem(const TVisObjRef &ref) : TVisObjRef(ref) {
	}

	static TTypeGroup &GetTypeGroup();
	static void InitType(int versionLow, int versionHigh);
	static void OnCreate(TVisionaireObject *object);
	static void OnInit(TVisionaireObject *object);
};

/** Builds every record type for a file-version range. */
void InitRecordTypes(int versionLow, int versionHigh);

} // End of namespace Visionnaire

#endif // VISIONNAIRE_VSTABLES_RECORDS_H
