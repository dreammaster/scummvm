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

// The fixes that bring the data of a project saved by an older editor up to date. Each function below is what
// the file does for a version up to the number in its name.
#include "visionnaire/vstables/visionaire_game_upgrade.h"

#include <climits>
#include <cmath>

#include "visionnaire/baselib/t_text_language.h"
#include "visionnaire/vstables/tt_text.h"
#include "visionnaire/utils/diagnostics.h"
#include "visionnaire/datastruct/table.h"
#include "visionnaire/datastruct/visionaire_object.h"
#include "visionnaire/vstables/records.h"

#include "visionnaire/datastruct/vis_obj_ref.h"
#include "visionnaire/vstables/field_ids.h"

namespace Visionnaire {

namespace {

typedef TSendEventEnum Event;

const char *const kUpgradeSourceFile = "/home/simon/Documents/jenkins/branchPillars/src/vstables/visionaireGame.cpp";

/** Calls `fix` for every object of the table. */
template<typename F>
void forEach(TVisionaireGame &game, int table, F fix) {
	TVList list;

	game.GetList(table, list, false);

	for (TVisionaireObject *object : list) {
		TVisObjRef ref(object);

		fix(ref);
	}
}

/** All the places of `from` in `text` are `to`. */
wxString replaceAll(const wxString &text, const wxString &from, const wxString &to) {
	const std::wstring source = text.ToStdWstring();
	const std::wstring search = from.ToStdWstring();
	std::wstring result;
	size_t position = 0;

	while (!search.empty()) {
		size_t found = source.find(search, position);

		if (found == std::wstring::npos)
			break;

		result += source.substr(position, found - position);
		result += to.ToStdWstring();
		position = found + search.size();
	}

	result += source.substr(position);
	return wxString(result);
}

/** The links of two fields change places. */
void swapLinks(TVisObjRef &ref, int first, int second) {
	TVisObjRef a = ref.GetLink(first);
	TVisObjRef b = ref.GetLink(second);

	ref.SetLink(first, b, false);
	ref.SetLink(second, a, false);
}

void fix63(TVisionaireGame &game) {
	forEach(game, 0, [](TVisObjRef &character) {
		character.SetValue(kCharacterVisibility, 100, Event::kNoEvent);
		character.SetValue(kCharacterDestVisibility, 100, Event::kNoEvent);
	});

	forEach(game, 6, [](TVisObjRef &object) {
		object.SetValue(kObjectVisibility, 100, Event::kNoEvent);
		object.SetValue(kObjectDestVisibility, 100, Event::kNoEvent);
	});

	forEach(game, 4, [](TVisObjRef &scene) {
		scene.SetValue(kSceneBrightness, 100, Event::kNoEvent);
	});

	// the button type moves to the command type, the action to the type
	forEach(game, 2, [](TVisObjRef &button) {
		button.SetValue(kButtonCommandType, button.GetInt(kButtonType), Event::kNoEvent);
		button.SetValue(kButtonType, button.GetInt(kButtonAction), Event::kNoEvent);
		button.SetValue(kButtonUseOnCurrentCharacter, button.GetBool(kButtonUseOnOwnCharacter), Event::kNoEvent);
	});

	forEach(game, 12, [](TVisObjRef &part) {
		part.SetValue(kDialogPartConditionNegate, !part.GetBool(kDialogPartConditionValue), Event::kNoEvent);
	});

	// the commands that were renumbered, and the commands whose links changed their order
	forEach(game, 8, [](TVisObjRef &part) {
		switch (part.GetInt(kActionPartCommand)) {
		case 0x0B:
			part.SetValue(kActionPartCommand, 0x3B, Event::kNoEvent);
			break;

		case 0x32:
		case 0x61:
		case 0x1F:
		case 0x77:
		case 0x51:
			swapLinks(part, kActionPartLink, kActionPartAltLink);
			break;

		case 0x50: {
			TVisObjRef alt = part.GetLink(kActionPartAltLink);

			part.SetLink(kActionPartLink, alt, false);
			part.ClearLink(kActionPartAltLink, false);
			break;
		}

		default:
			break;
		}
	});

	// the width of a space is that of the letter a
	forEach(game, 3, [](TVisObjRef &font) {
		wxString alphabet = font.GetStr(kFontAlphabet);
		size_t index = 0;

		while (index < alphabet.Length() && alphabet.GetChar(index) != L'a')
			index++;

		if (index == alphabet.Length())
			index = 0;

		std::vector<wxRect> letters;

		font.GetRects(kFontLetters, letters);
		font.SetValue(kFontSpaceWidth, (index < letters.size()) ? letters[index].GetWidth() : 10, Event::kNoEvent);
	});

	TVisObjRef gameRef = game.GetGame();

	gameRef.SetValue(kGameSceneComposedFiles, 0, Event::kNoEvent);
	gameRef.SetValue(kGameCharacterComposedFiles, 0, Event::kNoEvent);
	gameRef.SetValue(kGameMovieComposedFiles, 0, Event::kNoEvent);
	gameRef.SetValue(kGameKeepCharacterSpritesDuringMenus, true, Event::kNoEvent);

	forEach(game, 1, [](TVisObjRef &interface) {
		interface.SetValue(kInterfaceVisible, true, Event::kNoEvent);
	});

	gameRef.SetValue(kGameAutoHideInterfacesInMenu, true, Event::kNoEvent);
	gameRef.SetValue(kGameDisableInteractionDuringAnim, 1, Event::kSendEvent);

	// the line breaks of the about text and of the texts are written <br/>
	const wxString oldBreak(L"<br>");
	const wxString newBreak(L"<br/>");

	game.GetGame().SetValue(kGameAbout, replaceAll(game.GetGame().GetStr(kGameAbout), oldBreak, newBreak), Event::kSendEvent);

	forEach(game, 19, [&](TVisObjRef &textLanguage) {
		wxString text = textLanguage.GetStr(kTextLanguageText);

		if (text.Length() != 0) {
			std::wstring changed = replaceAll(text, oldBreak, newBreak).ToStdWstring();

			// no spaces and line ends at the end of the text (not the first character)
			size_t last = changed.size() - 1;

			if (last != 0) {
				while (last > 0 && (changed[last] == L' ' || changed[last] == L'\n'))
					last--;

				changed = changed.substr(0, last + 1);
			}

			text = wxString(changed);
		}

		textLanguage.SetValue(kTextLanguageText, text, Event::kSendEvent);
	});

	// the animations of the cursors turn about the hotspot, once
	forEach(game, 15, [](TVisObjRef &cursor) {
		wxPoint hotspot = *cursor.GetPoint(kCursorHotspot);

		for (int field : {kCursorActiveAnimation, kCursorInactiveAnimation}) {
			TVisObjRef animation = cursor.GetLink(field);

			if (!animation.IsEmpty()) {
				animation.SetValue(kAnimationCenter, hotspot, Event::kSendEvent);
				animation.SetValue(kAnimationNumberOfLoops, 0, Event::kSendEvent);
			}
		}
	});
}

void fix64(TVisionaireGame &game) {
	// the "set interface part" commands got their own numbers (0x8B: the background, 0x8C: the buttons of an interface)
	forEach(game, 8, [](TVisObjRef &part) {
		int command = part.GetInt(kActionPartCommand);

		if (command == 1 || command == 2) {
			part.SetValue(kActionPartCommand, 0x8B, Event::kNoEvent);
			part.SetValue(kActionPartInt, (int)(command == 1), Event::kNoEvent);
		} else if (command == 3 || command == 4) {
			part.SetValue(kActionPartCommand, 0x8C, Event::kNoEvent);
			part.SetValue(kActionPartInt, (int)(command == 3), Event::kNoEvent);
		}
	});

	TVisObjRef gameRef = game.GetGame();

	gameRef.SetValue(kGameDisableInteractionDuringAnim, 0, Event::kNoEvent);

	if (gameRef.GetInt(kGameLeftMouseHolding) == 3)
		gameRef.SetValue(kGameLeftMouseHolding, 4, Event::kNoEvent);
}

void fix65(TVisionaireGame &game) {
	forEach(game, 8, [](TVisObjRef &part) {
		int command = part.GetInt(kActionPartCommand);

		if (command == 0x61) {
			part.SetValue(kActionPartCommand, 0x1F, Event::kNoEvent);
			command = 0x1F;
		}

		if (command == 0x1F) {
			part.SetValue(kActionPartInt, 0, Event::kNoEvent);
		} else {
			if (command == 0x60) {
				part.SetValue(kActionPartCommand, 0x2F, Event::kNoEvent);
				command = 0x2F;
			}

			if (command == 0x2F)
				part.SetValue(kActionPartAltInt2, 0, Event::kNoEvent);
		}
	});
}

void fix66(TVisionaireGame &game) {
	// the actions of the items: the execution types 6 and 3 are 0x11 and 0x14
	forEach(game, 6, [](TVisObjRef &object) {
		if (!object.GetBool(kObjectIsItem))
			return;

		TVList actions;

		object.GetLinks(kObjectActions, TypeOrder::kValue0, actions);

		for (TVisionaireObject *action : actions) {
			TVisObjRef ref(action);

			switch (ref.GetInt(kActionExecutionType)) {
			case 6:
				ref.SetValue(kActionExecutionType, 0x11, Event::kNoEvent);
				break;

			case 3:
				ref.SetValue(kActionExecutionType, 0x14, Event::kNoEvent);
				break;

			default:
				break;
			}
		}
	});
}

void fix67(TVisionaireGame &game) {
	// the action of a dialog part is now a linked action of its own, named like the part
	forEach(game, 12, [](TVisObjRef &part) {
		TVisObjRef action = part.GetLink(kDialogPartAction);

		if (action.IsEmpty())
			return;

		action.SetName(part.GetName());
		action.SetValue(kActionExecutionType, 5, Event::kNoEvent);
		part.SetLink(kDialogPartLinkedAction, action, false);
		part.ClearLink(kDialogPartAction, false);
	});
}

void fix68(TVisionaireGame &game) {
	forEach(game, 8, [](TVisObjRef &part) {
		int command = part.GetInt(kActionPartCommand);

		switch (command) {
		case 0x77:
			part.SetValue(kActionPartCommand, 0x1F, Event::kNoEvent);
			part.SetValue(kActionPartInt, 1, Event::kNoEvent);
			break;

		case 0x78:
			part.SetValue(kActionPartCommand, 0x2F, Event::kNoEvent);
			part.SetValue(kActionPartAltInt2, 1, Event::kNoEvent);
			break;

		case 0x76:
			part.SetValue(kActionPartCommand, 0x13, Event::kNoEvent);
			part.SetValue(kActionPartAltInt, 1, Event::kNoEvent);
			break;

		case 0x68:
			part.SetValue(kActionPartCommand, 0x1E, Event::kNoEvent);
			break;

		case 0x29:
		case 0x2A:
			part.SetValue(kActionPartCommand, 0x8D, Event::kNoEvent);
			part.SetValue(kActionPartInt, (int)(command == 0x29), Event::kNoEvent);
			break;

		case 0x2B:
		case 0x2C:
			part.SetValue(kActionPartCommand, 0x8E, Event::kNoEvent);
			part.SetValue(kActionPartInt, (int)(command == 0x2B), Event::kNoEvent);
			break;

		default:
			break;
		}
	});
}

void fix69(TVisionaireGame &game) {
	// the commands that were pairs ("on" and "off") become one command with a flag; (int, altInt, altInt2) are
	// those of the part before
	forEach(game, 8, [](TVisObjRef &part) {
		const int command = part.GetInt(kActionPartCommand);
		const int a = part.GetInt(kActionPartInt);
		const int b = part.GetInt(kActionPartAltInt);
		auto set = [&](int field, int value) {
			part.SetValue(field, value, Event::kNoEvent);
		};

		if (command == 0x6C || command == 0x6D) {
			set(kActionPartCommand, 0x8F);
			set(kActionPartInt, command != 0x6C);
			set(kActionPartAltInt, a);
			set(kActionPartAltInt2, b);
		} else if (command == 0x43 || command == 0x44) {
			set(kActionPartCommand, 0x90);
			set(kActionPartInt, command != 0x43);
		} else if (command == 0x40 || command == 0x41) {
			set(kActionPartCommand, 0x91);
			set(kActionPartInt, command != 0x41);
			set(kActionPartAltInt, a);
			set(kActionPartAltInt2, b);
		} else if (command == 0x23 || command == 0x24) {
			set(kActionPartCommand, 0x92);
			set(kActionPartInt, command != 0x24);
			set(kActionPartAltInt, a);
		} else if (command >= 0x4A && command <= 0x4C) {
			set(kActionPartCommand, 0x93);
			set(kActionPartInt, (command == 0x4A) ? 0 : (command == 0x4B) ? 1 : 2);
			set(kActionPartAltInt, a);
			set(kActionPartAltInt2, b);
		} else if (command == 0x5D || command == 0x0F) {
			set(kActionPartCommand, 0x94);
			set(kActionPartInt, command != 0x0F);
		} else if (command == 0x80 || command == 0x81) {
			set(kActionPartCommand, 0x95);
			set(kActionPartInt, command != 0x80);
		} else if (command == 0x11 || command == 0x12) {
			set(kActionPartCommand, 0x96);
			set(kActionPartInt, command != 0x11);
			set(kActionPartAltInt, a);
		} else if (command == 0x17) {
			set(kActionPartInt, 0);
		} else if (command == 0x65) {
			set(kActionPartCommand, 0x17);
			set(kActionPartInt, 1);
		} else if (command == 0x47) {
			set(kActionPartAltInt2, 0);
		} else if (command == 0x66) {
			set(kActionPartCommand, 0x47);
			set(kActionPartAltInt2, 1);
		} else if (command == 0x13) {
			set(kActionPartInt, 0);
			set(kActionPartAltInt, a);
			set(kActionPartAltInt2, b);
		} else if (command == 0x14 || command == 0x15) {
			set(kActionPartCommand, 0x13);
			set(kActionPartInt, 1);
			set(kActionPartAltInt, 0);
			set(kActionPartAltInt2, 0);
		} else if (command == 0x3E || command == 0x3F) {
			set(kActionPartCommand, 0x97);
			set(kActionPartInt, command != 0x3E);
		} else if (command == 0x8D || command == 0x8E) {
			set(kActionPartInt, a == 0);
		}
	});
}

void fix6a(TVisionaireGame &game) {
	// the font of the texts of actions is that of the first interface of the first character
	TVisObjRef gameRef = game.GetGame();
	TVisObjRef first = gameRef.GetLink(kGameFirstCharacter);

	if (!first.IsEmpty()) {
		TVList interfaces;

		first.GetLinks(kCharacterInterfaces, TypeOrder::kValue1, interfaces);

		if (!interfaces.empty()) {
			TVisObjRef font(interfaces.front()->GetLink(kInterfaceActionTextFont));

			gameRef.SetLink(kGameActionTextFont, font, false);
		}
	}

	// the integers of two commands change places
	forEach(game, 8, [](TVisObjRef &part) {
		const int command = part.GetInt(kActionPartCommand);
		const int a = part.GetInt(kActionPartInt);
		const int b = part.GetInt(kActionPartAltInt);
		const int c = part.GetInt(kActionPartAltInt2);

		if (command == 0x38) {
			part.SetValue(kActionPartInt, b, Event::kNoEvent);
			part.SetValue(kActionPartAltInt, (a == 0) ? 1 : (a == 1) ? 0 : a, Event::kNoEvent);
		} else if (command == 0x70) {
			part.SetValue(kActionPartInt, c, Event::kNoEvent);
			part.SetValue(kActionPartAltInt, a, Event::kNoEvent);
			part.SetValue(kActionPartAltInt2, b, Event::kNoEvent);
		}
	});

	forEach(game, 15, [](TVisObjRef &cursor) {
		TVisObjRef active = cursor.GetLink(kCursorActiveAnimation);
		TVisObjRef inactive = cursor.GetLink(kCursorInactiveAnimation);

		active.SetValue(kAnimationUseIndividualPause, true, Event::kNoEvent);
		inactive.SetValue(kAnimationUseIndividualPause, true, Event::kNoEvent);
	});
}

void fix6b(TVisionaireGame &game) {
	// the dialog parts get names that say where they are
	forEach(game, 12, [](TVisObjRef &part) {
		part.SetName(TCharHolder(TTDialogPart(part).GenerateName()));
	});

	// a dialog under a dialog part is named like the part
	forEach(game, 11, [](TVisObjRef &dialog) {
		TVisObjRef parent = dialog.GetParent();

		if (parent.GetId()[3] == 12)
			dialog.SetName(parent.GetName());
	});
}

void fix6c(TVisionaireGame &game) {
	forEach(game, 8, [](TVisObjRef &part) {
		const int command = part.GetInt(kActionPartCommand);

		if (command == 0x3B || command == 0x18 || command == 0x4D || command == 0x48) {
			const int a = part.GetInt(kActionPartInt);
			const int b = part.GetInt(kActionPartAltInt);

			part.SetValue(kActionPartInt, b, Event::kNoEvent);
			part.SetValue(kActionPartAltInt, a, Event::kNoEvent);
		} else if (command == 0x8B || command == 0x8C) {
			part.SetValue(kActionPartInt, (int)(part.GetInt(kActionPartInt) == 0), Event::kNoEvent);
		}
	});
}

void fix6d(TVisionaireGame &game) {
	// the time of a wait (a number of milliseconds) is given in minutes (AltInt 2), seconds (1) or milliseconds (0)
	forEach(game, 8, [](TVisObjRef &part) {
		if (part.GetInt(kActionPartCommand) != 0x1E)
			return;

		const int value = part.GetInt(kActionPartInt);

		if (part.GetLink(kActionPartLink).IsEmpty()) {
			if (value % 60000 == 0) {
				part.SetValue(kActionPartInt, value / 60000, Event::kNoEvent);
				part.SetValue(kActionPartAltInt, 2, Event::kNoEvent);
				return;
			}

			if (value % 1000 == 0) {
				part.SetValue(kActionPartInt, value / 1000, Event::kNoEvent);
				part.SetValue(kActionPartAltInt, 1, Event::kNoEvent);
				return;
			}
		}

		part.SetValue(kActionPartAltInt, 0, Event::kNoEvent);
	});
}

void fix6e(TVisionaireGame &game) {
	forEach(game, 17, [&](TVisObjRef &outfit) {
		TVList walkAnimations;

		outfit.GetLinks(kOutfitWalkAnimations, TypeOrder::kValue0, walkAnimations);

		// a walk animation with a standing sprite and no mirror gets a standing animation of its direction
		for (TVisionaireObject *item : walkAnimations) {
			TVisObjRef walk(item);

			if (walk.GetSprite(kAnimationStandingSprite).IsEmpty() || !walk.GetLink(kAnimationMirror).IsEmpty())
				continue;

			int direction = walk.GetInt(kAnimationDirection);
			TVList standing;
			bool exists = false;

			outfit.GetLinks(kOutfitStandingAnimations, TypeOrder::kValue0, standing);

			for (TVisionaireObject *candidate : standing) {
				if (TVisObjRef(candidate).GetInt(kAnimationDirection) == direction) {
					exists = true;
					break;
				}
			}

			if (exists)
				continue;

			TVisObjRef created = game.CreateObject(9, outfit, kOutfitStandingAnimations);
			std::vector<TSprite> sprites;

			created.SetName(walk.GetName());
			sprites.push_back(walk.GetSprite(kAnimationStandingSprite));
			created.SetValue(kAnimationSprites, sprites, Event::kNoEvent);
			created.SetValue(kAnimationCenter, *walk.GetPoint(kAnimationCenter), Event::kNoEvent);
			created.SetValue(kAnimationDirection, direction, Event::kNoEvent);
			created.SetValue(kAnimationNumberOfLoops, 0, Event::kNoEvent);
			created.GetObjectPointer()->SetOrder(direction);
		}

		// a walk animation that mirrors another one with a standing sprite gets a standing animation that mirrors the
		// standing animation of the direction of the other one
		for (TVisionaireObject *item : walkAnimations) {
			TVisObjRef walk(item);
			TVisObjRef mirror = walk.GetLink(kAnimationMirror);

			if (mirror.IsEmpty() || mirror.GetSprite(kAnimationStandingSprite).IsEmpty())
				continue;

			int direction = walk.GetInt(kAnimationDirection);
			int mirrorDirection = mirror.GetInt(kAnimationDirection);
			TVList standing;
			TVisObjRef mirrored;
			bool exists = false;

			outfit.GetLinks(kOutfitStandingAnimations, TypeOrder::kValue0, standing);

			for (TVisionaireObject *candidate : standing) {
				TVisObjRef other(candidate);

				if (other.GetInt(kAnimationDirection) == direction)
					exists = true;
				else if (mirrorDirection == other.GetInt(kAnimationDirection))
					mirrored = other;
			}

			x_assert(!mirrored.IsEmpty(), "!mirroredStandingAnim.IsEmpty()", kUpgradeSourceFile, 0x818);

			if (!exists && !mirrored.IsEmpty()) {
				TVisObjRef created = game.CreateObject(9, outfit, kOutfitStandingAnimations);

				created.SetName(walk.GetName());
				created.SetValue(kAnimationDirection, direction, Event::kNoEvent);
				created.SetLink(kAnimationMirror, mirrored, false);
				created.GetObjectPointer()->SetOrder(direction);
			}
		}

		// a walk animation with nothing in it and no mirror goes
		for (TVisionaireObject *item : walkAnimations) {
			TVisObjRef walk(item);
			std::vector<TSprite> sprites;

			walk.GetSprites(kAnimationSprites, sprites);

			if (sprites.empty() && walk.GetLink(kAnimationMirror).IsEmpty())
				walk.Remove();
		}
	});

	// an animation of an object in a scene, or of a button, that is not reset to its position and has moved its last
	// sprite, moves there with an action of the last frame
	forEach(game, 9, [&](TVisObjRef &animation) {
		TVisObjRef parent = animation.GetParent();
		bool applies;

		if (parent.GetId()[3] == 6)
			applies = (parent.GetParent().GetId()[3] == 4);
		else
			applies = (parent.GetId()[3] == 2);

		if (!applies || animation.GetBool(kAnimationResetPosition) || animation.GetInt(kAnimationNumberOfLoops) == 1)
			return;

		std::vector<TSprite> sprites;

		animation.GetSprites(kAnimationSprites, sprites);

		if (sprites.empty())
			return;

		wxPoint position = sprites.back().GetPosition();

		if (position.x == 0 && position.y == 0)
			return;

		int last = static_cast<int>(sprites.size()) - 1;
		TVList frames;
		TVisObjRef frame;

		animation.GetLinks(kAnimationPropertyFrames, TypeOrder::kValue0, frames);

		for (TVisionaireObject *item : frames) {
			if (item->GetInt(kAnimationFrameIndex) == last) {
				frame = TVisObjRef(item);
				break;
			}
		}

		if (frame.IsEmpty()) {
			frame = game.CreateObject(28, animation, kAnimationPropertyFrames);
			frame.SetValue(kAnimationFrameIndex, last, Event::kNoEvent);
		}

		TVisObjRef action = frame.GetLink(kAnimationFrameAction);

		if (action.IsEmpty())
			action = game.CreateObject(7, frame, kAnimationFrameAction);

		TVisObjRef part = game.CreateObject(8, action, kActionActionParts);

		part.SetValue(kActionPartCommand, 0x98, Event::kNoEvent);
		part.SetValue(kActionPartInt, position.x, Event::kNoEvent);
		part.SetValue(kActionPartAltInt, position.y, Event::kNoEvent);
		part.SetValue(kActionPartAltInt2, 1, Event::kNoEvent);

		while (part.ChangeOrder(TMoveOrderEnum::kUp)) {
		}
	});

	// the way the text of actions is drawn has 3 values
	TVisObjRef gameRef = game.GetGame();

	if (gameRef.GetInt(kGameDrawActionText) > 2)
		gameRef.SetValue(kGameDrawActionText, 0, Event::kNoEvent);
}

void fix6f(TVisionaireGame &game) {
	// random order and opposite direction are one setting: how the animation plays again
	forEach(game, 9, [](TVisObjRef &animation) {
		int replay = animation.GetBool(kAnimationRandomOrder) ? 2 : (animation.GetBool(kAnimationOppositeDirection) ? 1 : 0);

		animation.SetValue(kAnimationReplay, replay, Event::kNoEvent);
	});
}

void fix70(TVisionaireGame &game) {
	// only the animations of outfits and cursors keep their centre
	forEach(game, 9, [](TVisObjRef &animation) {
		int table = animation.GetParent().GetId()[3];

		if (table != 17 && table != 15)
			animation.SetValue(kAnimationCenter, wxPoint(), Event::kNoEvent);
	});
}

/** The place of `target` among the links of `field` of `owner` (-1 when it is not one of them). */
int linkPosition(const TVisObjRef &owner, int field, const TVisObjRef &target) {
	TVList links;
	int position = 0;

	owner.GetLinks(field, TypeOrder::kValue1, links);

	for (TVisionaireObject *link : links) {
		if (target == *link)
			return position;

		position++;
	}

	return -1;
}

/**
 * The `field` links of `copy`, an interface copied from `old`, in order. WORKAROUND: CopyObject() also copies
 * the links to the children of `old`; those are left out.
 */
void copiedLinks(const TVisObjRef &copy, const TVisObjRef &old, int field, TVList &out) {
	TVList links;

	copy.GetLinks(field, TypeOrder::kValue1, links);

	const TId oldId = old.GetObjectPointer()->GetTId();

	for (TVisionaireObject *link : links) {
		const TId parentId = link->GetParentId();

		if (parentId.getId() == oldId.getId() && parentId.getTable() == oldId.getTable())
			continue;

		out.push_back(link);
	}
}

/**
 * The link `linkField` of `holder` pointed at the link of `position` among the `field` links of an interface
 * that has been copied: it points at the same place in the copy.
 */
void moveLinkToCopy(TVisObjRef &holder, int linkField, const TVisObjRef &old, const TVisObjRef &copy, int field, int position, int line) {
	TVList links;

	copiedLinks(copy, old, field, links);

	if ((size_t)position >= links.size()) {
		x_assert(false, "false", kUpgradeSourceFile, line);
		return;
	}

	TVisObjRef target(links.at(position));

	holder.SetLink(linkField, target, false);
}

/** What `holder` links in `linkField` is a part of the old interface (a button, a condition, a value): the copy's. */
void moveToCopy(TVisObjRef &holder, int linkField, const TVisObjRef &old, const TVisObjRef &copy, int field, int line) {
	TVisObjRef link = holder.GetLink(linkField);

	if (link.IsEmpty())
		return;

	int position = linkPosition(old, field, link);

	if (position >= 0)
		moveLinkToCopy(holder, linkField, old, copy, field, position, line);
}

/**
 * The interfaces: before this version each character had its own, now they are kept by the game and have a class
 * (the main interface, the inventory, ...).
 */
void fix71(TVisionaireGame &game) {
	TVisObjRef gameRef = game.GetGame();
	const wchar_t *const names[] = {L"MainInterface", L"Inventory", L"SecondaryInterface", L"OptionsInterface", L"Miscellaneous"};
	TVisObjRef classes[5];

	for (int i = 0; i < 5; i++) {
		classes[i] = game.CreateObject(31, gameRef, kGameInterfaceClasses);
		classes[i].SetValue(kInterfaceClassName, wxString(names[i]), Event::kSendEvent);
	}

	TVisObjRef &mainClass = classes[0];
	TVisObjRef &inventoryClass = classes[1];
	TVisObjRef &miscClass = classes[4];

	forEach(game, 0, [&](TVisObjRef &character) {
		TVList interfaces;
		TVList kept;
		int place = 1;

		character.GetLinks(kCharacterInterfaces, TypeOrder::kValue1, interfaces);

		for (TVisionaireObject *object : interfaces) {
			TVisObjRef old(object);
			TVisObjRef copy;

			if (old.GetParent().GetId()[3] == 0) {
				copy = game.CopyObject(old, gameRef, kGameInterfaces);
			} else {
				// (already the game's own: it stays, and nothing is moved)
				copy = old;
				old.Clear();
			}

			kept.push_back(copy);

			if (place == 1)
				copy.SetLink(kInterfaceInterfaceClass, mainClass, false);
			else if (place == 2)
				copy.SetLink(kInterfaceInterfaceClass, inventoryClass, false);
			else
				copy.SetLink(kInterfaceInterfaceClass, miscClass, false);

			place++;

			if (old.IsEmpty())
				continue;

			TVList parts;
			TVList actions;
			TVList interfaceList;
			TVList objects;
			TVList buttons;

			game.GetList(8, parts, false);

			for (TVisionaireObject *partObject : parts) {
				TVisObjRef part(partObject);
				const int command = part.GetInt(kActionPartCommand);

				if (command == 0x70 || command == 0x38 || command == 0x5A) {
					if (part.GetLink(kActionPartLink) == old)
						part.SetLink(kActionPartLink, copy, false);
				} else if (command == 0x2D || command == 0x5F || command == 0x69) {
					moveToCopy(part, kActionPartLink, old, copy, kInterfaceButtons, 0x8DD);
				}
			}

			game.GetList(7, actions, false);

			for (TVisionaireObject *actionObject : actions) {
				TVisObjRef action(actionObject);

				moveToCopy(action, kActionCommand, old, copy, kInterfaceButtons, 0x8FE);
			}

			game.GetList(1, interfaceList, false);

			for (TVisionaireObject *interfaceObject : interfaceList) {
				TVisObjRef other(interfaceObject);

				moveToCopy(other, kInterfaceStandardCommand, old, copy, kInterfaceButtons, 0x91D);
			}

			for (TVisionaireObject *partObject : parts) {
				TVisObjRef part(partObject);

				moveToCopy(part, kActionPartLink, old, copy, kInterfaceConditions, 0x93B);
				moveToCopy(part, kActionPartLink, old, copy, kInterfaceValues, 0x94F);
				moveToCopy(part, kActionPartAltLink, old, copy, kInterfaceConditions, 0x967);
				moveToCopy(part, kActionPartAltLink, old, copy, kInterfaceValues, 0x97B);
			}

			game.GetList(6, objects, false);

			for (TVisionaireObject *objectObject : objects) {
				TVisObjRef gameObject(objectObject);

				moveToCopy(gameObject, kObjectCondition, old, copy, kInterfaceConditions, 0x99B);
			}

			game.GetList(2, buttons, false);

			for (TVisionaireObject *buttonObject : buttons) {
				TVisObjRef button(buttonObject);

				moveToCopy(button, kButtonCondition, old, copy, kInterfaceConditions, 0x9BB);
			}

			// the groups of buttons
			for (TVisionaireObject *buttonObject : buttons) {
				TVisObjRef button(buttonObject);
				TVList group;
				TVList moved;
				bool changed = false;

				button.GetLinks(kButtonGroup, TypeOrder::kValue1, group);

				if (group.empty())
					continue;

				for (TVisionaireObject *memberObject : group) {
					TVisObjRef member(memberObject);
					int position = linkPosition(old, kInterfaceButtons, member);

					if (position < 0) {
						moved.push_back(member);
						continue;
					}

					TVList copied;

					copiedLinks(copy, old, kInterfaceButtons, copied);

					if ((size_t)position < copied.size()) {
						TVisObjRef target(copied.at(position));

						moved.push_back(target);
					} else {
						x_assert(false, "false", kUpgradeSourceFile, 0x9E1);
					}

					changed = true;
				}

				if (changed)
					button.SetValue(kButtonGroup, moved, false);
			}

			old.Remove();
		}

		character.SetValue(kCharacterInterfaces, kept, false);
	});

	// the action parts that show and hide an interface name its class, not the place of the interface in the list
	forEach(game, 8, [&](TVisObjRef &part) {
		const int command = part.GetInt(kActionPartCommand);

		if (command == 0x5A) {
			part.ClearLink(kActionPartAltLink, false);
			part.SetValue(kActionPartInt, 0, Event::kNoEvent);
			return;
		}

		if (command != 0x70 && command != 0x38)
			return;

		TVisObjRef link = part.GetLink(kActionPartLink);

		if (link.IsEmpty()) {
			const int place = part.GetInt(kActionPartInt);

			if (place == 1)
				part.SetLink(kActionPartLink, mainClass, false);
			else if (place == 2)
				part.SetLink(kActionPartLink, inventoryClass, false);
			else
				part.SetLink(kActionPartLink, miscClass, false);
		} else {
			TVisObjRef interfaceClass = link.GetLink(kInterfaceInterfaceClass);

			if (interfaceClass.IsEmpty())
				part.SetLink(kActionPartLink, miscClass, false);
			else
				part.SetLink(kActionPartLink, interfaceClass, false);
		}

		const int altInt = part.GetInt(kActionPartAltInt);
		const int altInt2 = part.GetInt(kActionPartAltInt2);

		part.SetValue(kActionPartInt, altInt, Event::kNoEvent);
		part.SetValue(kActionPartAltInt, (command == 0x70) ? altInt2 : 0, Event::kNoEvent);
		part.SetValue(kActionPartAltInt2, 0, Event::kNoEvent);
	});
}

void fix72(TVisionaireGame &game) {
	forEach(game, 0, [](TVisObjRef &character) {
		character.SetValue(kCharacterTint, -1, Event::kNoEvent);
	});
}

void fix75(TVisionaireGame &game) {
	game.GetGame().SetValue(kGamePictureCacheSize, 40, Event::kNoEvent);
}

void fix76(TVisionaireGame &game) {
	game.GetGame().SetValue(kGameInterfaceComposedFiles, 0, Event::kNoEvent);
}

void fix78(TVisionaireGame &game) {
	game.GetGame().SetValue(kGameGameComposedFiles, 0, Event::kNoEvent);
}

void fix79(TVisionaireGame &game) {
	forEach(game, 8, [](TVisObjRef &part) {
		if (part.GetInt(kActionPartCommand) == 0x7B && part.GetInt(kActionPartInt) != 0)
			part.SetValue(kActionPartInt, 2, Event::kNoEvent);
	});
}

void fix7a(TVisionaireGame &game) {
	forEach(game, 8, [](TVisObjRef &part) {
		if (part.GetInt(kActionPartCommand) != 0x7B)
			return;

		const int value = part.GetInt(kActionPartInt);

		if (value > 0)
			part.SetValue(kActionPartInt, value + 1, Event::kNoEvent);
	});
}

/** The log of an IF_CURRENT_OBJECT action part that has settings the conversion cannot map. */
void logInvalidCurrentObject(TVisionaireGame &game, const TVisObjRef &part) {
	if (wxLog::loglevel <= 0)
		return;

	TVisObjRef action = part.GetParent();
	TVisObjRef stored = action.GetParent();

	wxLog::logexpanded(L"IF_CURRENT_OBJECT action part (id: %d) of action '%s' (id: %d) contains invalid settings. Action is stored in '%s' (id %d, table: %s). Please correct this settings.",
	                   PackVisId(part.GetId()), action.GetName().c_str().wc_str(), PackVisId(action.GetId()),
	                   stored.GetName().c_str().wc_str(), PackVisId(stored.GetId()),
	                   game.GetTableNameSingular((std::int8_t)stored.GetId()[3], true).wc_str());
}

void fix7b(TVisionaireGame &game) {
	// IF_CURRENT_OBJECT: the second integer (1-3) is folded into the first (2-4)
	forEach(game, 8, [&game](TVisObjRef &part) {
		if (part.GetInt(kActionPartCommand) != 0x67)
			return;

		const int value = part.GetInt(kActionPartInt);
		const int alt = part.GetInt(kActionPartAltInt);

		if (value == 0 || value == 1) {
			if (alt >= 1 && alt <= 3) {
				part.SetValue(kActionPartInt, alt + 1, Event::kNoEvent);
			} else if (value == 0) {
				logInvalidCurrentObject(game, part);
				part.SetValue(kActionPartInt, -1, Event::kNoEvent);
			} else {
				part.SetValue(kActionPartInt, 0, Event::kNoEvent);
			}
		} else if (value == 2) {
			if (alt >= 1 && alt <= 3) {
				logInvalidCurrentObject(game, part);
				part.SetValue(kActionPartInt, -1, Event::kNoEvent);
			} else {
				part.SetValue(kActionPartInt, 1, Event::kNoEvent);
			}
		}

		part.SetValue(kActionPartAltInt, 0, Event::kNoEvent);
	});
}

void fix7e(TVisionaireGame &game) {
	// the relations of a point: only points, each once
	forEach(game, 5, [](TVisObjRef &point) {
		TVList relations;
		TVList unique;

		point.GetLinks(kPointRelations, TypeOrder::kValue0, relations);

		for (TVisionaireObject *object : relations) {
			TVisObjRef relation(object);

			if (relation.GetId()[3] != 5)
				continue;

			bool found = false;

			for (TVisionaireObject *other : unique) {
				if (relation == TVisObjRef(other)) {
					found = true;
					break;
				}
			}

			if (!found)
				unique.push_back(relation);
		}

		if (unique.size() != relations.size())
			point.SetValue(kPointRelations, unique, false);
	});
}

void fix80(TVisionaireGame &game) {
	game.BeforeSave();
}

void fix82(TVisionaireGame &game) {
	// the animations that were only made to mirror others
	const wxString temporary(L"<TempMirroredAnimation>");

	forEach(game, 9, [&temporary](TVisObjRef &animation) {
		if (animation.GetName() == temporary)
			animation.Remove();
	});
}

void fix85(TVisionaireGame &game) {
	game.GetGame().SetValue(kGameVideosEncrypted, true, Event::kNoEvent);
}

void fix86(TVisionaireGame &game) {
	// frames that point to a sprite that is not there
	forEach(game, 9, [](TVisObjRef &animation) {
		TVList frames;

		animation.GetLinks(kAnimationPropertyFrames, TypeOrder::kValue0, frames);

		if (frames.empty())
			return;

		std::vector<TSprite> sprites;

		animation.GetSprites(kAnimationSprites, sprites);

		for (TVisionaireObject *object : frames) {
			TVisObjRef frame(object);
			const int index = frame.GetInt(kAnimationFrameIndex);

			if (index < 0 || index >= (int)sprites.size())
				frame.Remove();
		}
	});
}

void fix88(TVisionaireGame &game) {
	game.GetGame().SetValue(kGameObjectTextOutput, 0, Event::kNoEvent);
}

void fix8b(TVisionaireGame &game) {
	// the 3D settings of an outfit (camera and light)
	forEach(game, 17, [](TVisObjRef &outfit) {
		outfit.SetValue(kOutfitCameraHeight, 0, Event::kSendEvent);
		outfit.SetValue(kOutfitCameraAngle, 0, Event::kSendEvent);
		outfit.SetValue(kOutfitLightPosX, 1.0f, Event::kSendEvent);
		outfit.SetValue(kOutfitLightPosY, 1.0f, Event::kSendEvent);
		outfit.SetValue(kOutfitLightPosZ, 1.0f, Event::kSendEvent);
		outfit.SetValue(kOutfitLightColor, 0x99998E, Event::kSendEvent);
	});
}

void fix8d(TVisionaireGame &game) {
	// ... and those of its model
	forEach(game, 17, [](TVisObjRef &outfit) {
		outfit.SetValue(kOutfitModelScaleFactor, 100, Event::kSendEvent);
		outfit.SetValue(kOutfitModelUseToonShading, false, Event::kSendEvent);
		outfit.SetValue(kOutfitModelToonNuances, 3, Event::kSendEvent);
		outfit.SetValue(kOutfitModelShowOutline, false, Event::kSendEvent);
		outfit.SetValue(kOutfitModelOutlineColor, 0, Event::kSendEvent);
		outfit.SetValue(kOutfitModelOutlineWidth, 20, Event::kSendEvent);
	});
}

void fix8f(TVisionaireGame &game) {
	forEach(game, 17, [](TVisObjRef &outfit) {
		outfit.SetValue(kOutfitAmbientLightColor, 0x7F7F66, Event::kNoEvent);
	});
}

void fix92(TVisionaireGame &game) {
	TVisObjRef gameRef = game.GetGame();

	gameRef.SetValue(kGamePreloadPicThreads, 3, Event::kNoEvent);
	gameRef.SetValue(kGamePreloadedPicBufferSize, 0x4000, Event::kNoEvent);
	gameRef.SetValue(kGamePicBufferSize, 0x1D4C0, Event::kNoEvent);
}

void fix94(TVisionaireGame &game) {
	forEach(game, 0, [](TVisObjRef &character) {
		character.SetValue(kCharacterActionDestPosition, wxPoint{-1, -1}, Event::kNoEvent);
	});
}

void fix97(TVisionaireGame &game) {
	// the position of a particle is whole pixels now
	forEach(game, 22, [](TVisObjRef &particle) {
		particle.SetValue(kParticlePosX, (int)particle.GetFloat(kParticleXPos), Event::kNoEvent);
		particle.SetValue(kParticlePosY, (int)particle.GetFloat(kParticleYPos), Event::kNoEvent);
	});
}

void fix99(TVisionaireGame &game, int version) {
	TVisObjRef gameRef = game.GetGame();

	// (the two fields exist in the files of the versions 0x97 to 0x9A only: an older file, as the project of the 2009 build of The Whispered World,
	// has neither, and reading them would only make the log say so)
	int textures = 0;

	if (version >= 0x97)
		textures = gameRef.GetInt(kGamePreallocatedTextures3Bpt) + gameRef.GetInt(kGamePreallocatedTextures4Bpt);

	gameRef.SetValue(kGamePreallocatedTextures, textures, Event::kNoEvent);
}

void fix9e(TVisionaireGame &game) {
	forEach(game, 8, [](TVisObjRef &part) {
		if (part.GetInt(kActionPartCommand) == 0x42 && part.GetInt(kActionPartAltInt) == 2)
			part.SetValue(kActionPartAltInt, 3, Event::kNoEvent);
	});
}

/** The shadow of the model of an outfit; the files up to 0x8E had none, later ones had a translucency. */
void fix9f(TVisionaireGame &game, int version) {
	forEach(game, 17, [version](TVisObjRef &outfit) {
		int visibility = 100;

		if (version > 0x8E) {
			const unsigned translucency = (unsigned)outfit.GetInt(kOutfitModelShadowTranslucency);

			visibility = (translucency > 100) ? -1 : 100 - (int)translucency;
		}

		outfit.SetValue(kOutfitModelShadowVisibility, visibility, Event::kNoEvent);
		outfit.SetValue(kOutfitModelShadow, 2, Event::kNoEvent);
		outfit.SetValue(kOutfitModelAmbientOcclusion, 50, Event::kNoEvent);
	});
}

void fixa2(TVisionaireGame &game) {
	forEach(game, 17, [](TVisObjRef &outfit) {
		outfit.SetValue(kOutfitRandomMinTime, 10000, Event::kSendEvent);
		outfit.SetValue(kOutfitRandomMaxTime, 30000, Event::kSendEvent);
	});
}

void fixa3(TVisionaireGame &game) {
	game.GetGame().SetValue(kSpeakerSoundPanFactor, 8, Event::kNoEvent);
}

void fixa4(TVisionaireGame &game) {
	// the execution types of the actions that started on a mouse event or a key move to a range of their own
	TVList actions;

	game.GetGame().GetList(kGameActions, actions);

	for (TVisionaireObject *object : actions) {
		TVisObjRef action(object);
		const int type = action.GetInt(kActionExecutionType);
		int result = type;

		if ((unsigned)(type - 0x11A) <= 0xB)
			result = type + 0x3FFFFF20;
		else if (type == 0x111)
			result = 0x40000052;
		else if (type == 0x112)
			result = 0x40000051;
		else if (type == 0x113)
			result = 0x4000004F;
		else if (type == 0x114)
			result = 0x40000050;
		else
			continue;

		action.SetValue(kActionExecutionType, result, Event::kSendEvent);
	}
}

void fixa6(TVisionaireGame &game) {
	// the texts keep their languages in themselves; the objects of the language table are no more
	forEach(game, 14, [](TVisObjRef &text) {
		TVList languages;
		std::vector<TTextLanguage> *entries = nullptr;

		text.GetLinks(kTextAll, TypeOrder::kValue0, languages);
		text.GetTexts(kTextTextLanguages, &entries);

		// (the original writes entry n of the vector of a text that has none yet: the same as adding)
		for (TVisionaireObject *object : languages) {
			TVisObjRef language(object);

			// (the sound is a path field, not a string: the data of a project of this age was the first to ask for it)
			TCharHolder sound(language.GetPath(kTextLanguageSound));

			if (language.GetStrHolder(kTextLanguageText).size() == 0 && sound.size() == 0)
				continue;

			TTextLanguage entry;

			entry.languageId = PackVisId(language.GetLink(kTextLanguageLanguage).GetId());
			entry.text = language.GetStrHolder(kTextLanguageText);
			entry.audioFile = sound;
			entries->push_back(entry);
		}
	});

	TTable *table = nullptr;

	game.SetLinkRemovalSuppressed(true);
	game.GetTable(kTableId, &table);
	table->Clear();
	game.SetLinkRemovalSuppressed(false);
}

void fixa7(TVisionaireGame &game) {
	forEach(game, 17, [](TVisObjRef &outfit) {
		outfit.SetValue(kOutfitSlideWalkAnimation, true, Event::kSendEvent);
	});
}

void fixaa(TVisionaireGame &game) {
	forEach(game, 3, [](TVisObjRef &font) {
		font.SetValue(kFontTrueTypeFont, false, Event::kNoEvent);
		font.SetValue(kFontSize, 12.0f, Event::kNoEvent);
		font.SetValue(kFontBorderSize, 2.0f, Event::kNoEvent);
	});

	forEach(game, 8, [](TVisObjRef &part) {
		if (part.GetInt(kActionPartCommand) == 0x2D)
			part.SetValue(kActionPartInt, 0, Event::kNoEvent);
	});

	// of the mouse events of the game only those that run an action stay; a right click that
	// was "1" or "2" runs an action that does what the setting did
	TVisObjRef gameRef = game.GetGame();
	const unsigned leftClick = (unsigned)gameRef.GetInt(kGameLeftMouseClick) - 3;

	if (leftClick > 1)
		gameRef.ClearLink(kGameLeftClickAction, false);

	const int rightClick = gameRef.GetInt(kGameRightMouseClick);

	if ((unsigned)(rightClick - 3) > 1) {
		gameRef.ClearLink(kGameRightClickAction, false);

		if ((unsigned)(rightClick - 1) <= 1) {
			TVisObjRef action = game.CreateObject(7, gameRef, kGameRightClickAction);
			TVisObjRef part = game.CreateObject(8, action, kActionActionParts);

			part.SetValue(kActionPartCommand, 0x2D, Event::kNoEvent);
			part.SetValue(kActionPartInt, rightClick, Event::kNoEvent);
		}
	}

	if ((unsigned)gameRef.GetInt(kGameLeftMouseDblClick) - 3 > 1)
		gameRef.ClearLink(kGameLeftDblClickAction, false);

	if ((unsigned)gameRef.GetInt(kGameLeftMouseHold) - 3 > 1)
		gameRef.ClearLink(kGameLeftHoldAction, false);

	if ((unsigned)gameRef.GetInt(kGameLeftMouseHolding) - 3 > 1)
		gameRef.ClearLink(kGameLeftHoldingAction, false);

	// the objects without a picture
	forEach(game, 6, [](TVisObjRef &object) {
		TVisObjRef sprite = object.GetLink(kObjectSprite);

		if (!sprite.IsEmpty() && sprite.GetSprite(kSpriteSprite).IsEmpty())
			sprite.Remove();
	});
}

void fixac(TVisionaireGame &game) {
	TVisObjRef gameRef = game.GetGame();

	gameRef.SetValue(kGameLeftHoldBehaviour, 0, Event::kNoEvent);
	gameRef.SetValue(kGameMiddleClickBehaviour, 0, Event::kNoEvent);
	gameRef.SetValue(kGameRightClickBehaviour, 0, Event::kNoEvent);
}

/**
 * The rules with which the editor's build packs the files of the game into its containers: for each kind of
 * composed file that has more than one container, a rule made of the kind of file, the path of the composed file
 * and how the files are numbered.
 */
void fixb3(TVisionaireGame &game) {
	TVisObjRef gameRef = game.GetGame();
	const int sceneFiles = gameRef.GetInt(kGameSceneComposedFiles);
	const int characterFiles = gameRef.GetInt(kGameCharacterComposedFiles);
	const int movieFiles = gameRef.GetInt(kGameMovieComposedFiles);
	const int interfaceFiles = gameRef.GetInt(kGameInterfaceComposedFiles);
	const int gameFiles = gameRef.GetInt(kGameGameComposedFiles);
	std::vector<TCharHolder> rules;

	auto addRule = [&](int files, const wchar_t *kind, int pathField, const wchar_t *suffix) {
		if (files > 1)
			rules.push_back(TCharHolder(wxString(kind) + gameRef.GetPath(pathField).GetFullPath() + wxString(suffix)));
	};

	addRule(movieFiles, L"\\eActionParts(VActionPartCommand=66);", kGameMovieComposedFile, L".vv<3c>;copy");
	addRule(sceneFiles, L"\\eScenes;", kGameSceneComposedFile, L".vs<3i>");
	addRule(characterFiles, L"\\eCharacters;", kGameCharacterComposedFile, L".vc<3i>");
	addRule(interfaceFiles, L"\\eInterfaces;", kGameInterfaceComposedFile, L".vc<3i>");
	addRule(gameFiles, L"\\eObjects;", kGameGameComposedFile, L".vi<3i>");
	rules.push_back(TCharHolder(wxString(L"\\eGame;<Main.vis>")));

	gameRef.SetValue(kGameBuildRules, rules, Event::kSendEvent);
}

void fixb6(TVisionaireGame &game) {
	game.GetGame().SetValue(kGameSmoothScrolling, true, Event::kSendEvent);
}

void fixb8(TVisionaireGame &game) {
	// the steps of a walk animation were a speed (in 1/1000 of a pixel per ms); now they are the length
	// of the step of each frame - unless the outfit slides, then nobody looks at them
	forEach(game, 17, [](TVisObjRef &outfit) {
		const bool slides = outfit.GetBool(kOutfitSlideWalkAnimation);
		TVList animations;

		outfit.GetLinks(kOutfitWalkAnimations, TypeOrder::kValue0, animations);

		for (TVisionaireObject *object : animations) {
			TVisObjRef animation(object);

			if (slides || !animation.GetLink(kAnimationMirror).IsEmpty())
				continue;

			std::vector<float> steps;
			std::vector<float> result;
			std::vector<TSprite> sprites;

			animation.GetFloats(kAnimationWalkSteps, steps);
			animation.GetSprites(kAnimationSprites, sprites);

			int pause = animation.GetInt(kAnimationPause);
			const bool individualPause = animation.GetBool(kAnimationUseIndividualPause);

			if (individualPause && !sprites.empty())
				pause = sprites[0].GetPause();

			for (size_t i = 0; i < sprites.size(); i++) {
				const float step = (i < steps.size()) ? steps[i] : 0.0f;

				result.push_back((step != 0.0f) ? step / 1000.0f * (float)pause : step);

				// (the pause of a frame is that of the frame before it - as in the original)
				if (individualPause)
					pause = sprites[i].GetPause();
			}

			animation.SetValue(kAnimationWalkSteps, result, Event::kSendEvent);
		}
	});
}

}

void applyVersionFixes(TVisionaireGame &game, int version) {
	if (version <= 0x63)
		fix63(game);
	if (version <= 0x64)
		fix64(game);
	if (version <= 0x65)
		fix65(game);
	if (version <= 0x66)
		fix66(game);
	if (version <= 0x67)
		fix67(game);
	if (version <= 0x68)
		fix68(game);
	if (version <= 0x69)
		fix69(game);
	if (version <= 0x6A)
		fix6a(game);
	if (version <= 0x6B)
		fix6b(game);
	if (version <= 0x6C)
		fix6c(game);
	if (version <= 0x6D)
		fix6d(game);
	if (version <= 0x6E)
		fix6e(game);
	if (version <= 0x6F)
		fix6f(game);
	if (version <= 0x70)
		fix70(game);
	if (version <= 0x71)
		fix71(game);
	if (version <= 0x72)
		fix72(game);
	if (version <= 0x75)
		fix75(game);
	if (version <= 0x76)
		fix76(game);
	if (version <= 0x78)
		fix78(game);
	if (version <= 0x79)
		fix79(game);
	if (version <= 0x7A)
		fix7a(game);
	if (version <= 0x7B)
		fix7b(game);
	if (version <= 0x7E)
		fix7e(game);
	if (version <= 0x80)
		fix80(game);
	if (version <= 0x82)
		fix82(game);
	if (version <= 0x85)
		fix85(game);
	if (version <= 0x86)
		fix86(game);
	if (version <= 0x88)
		fix88(game);
	if (version <= 0x8B)
		fix8b(game);
	if (version <= 0x8D)
		fix8d(game);
	if (version <= 0x8F)
		fix8f(game);
	if (version <= 0x92)
		fix92(game);
	if (version <= 0x94)
		fix94(game);
	if (version <= 0x97)
		fix97(game);
	if (version <= 0x99)
		fix99(game, version);
	if (version <= 0x9E)
		fix9e(game);
	if (version <= 0x9F)
		fix9f(game, version);
	if (version <= 0xA2)
		fixa2(game);
	if (version <= 0xA3)
		fixa3(game);
	if (version <= 0xA4)
		fixa4(game);
	if (version <= 0xA6)
		fixa6(game);
	if (version <= 0xA7)
		fixa7(game);
	if (version <= 0xAA)
		fixaa(game);
	if (version <= 0xAC)
		fixac(game);
}

// Night of the Rabbit. The conditions: a condition combines a list of conditions (ConditionConditions) with a
// flag for each (ConditionConditionsNegate) where it had two, with a flag each.
static void fixba(TVisionaireGame &game) {
	forEach(game, 10, [](TVisObjRef &condition) {
		if (condition.GetBool(kConditionIsVariable))
			return;

		TVList links;
		std::vector<bool> negate;
		TVisObjRef first = condition.GetLink(kConditionCondition1);

		if (!first.IsEmpty()) {
			links.push_back(first);
			negate.push_back(condition.GetBool(kConditionCondition1Negate));
		}

		TVisObjRef second = condition.GetLink(kConditionCondition2);

		if (!second.IsEmpty()) {
			links.push_back(second);
			negate.push_back(condition.GetBool(kConditionCondition2Negate));
		}

		condition.SetValue(kConditionConditions, links, true);
		condition.SetValue(kConditionConditionsNegate, negate, Event::kSendEvent);
	});
}

// The outfits get a turn speed for their models: 100.
static void fixbd(TVisionaireGame &game) {
	forEach(game, 17, [](TVisObjRef &outfit) {
		outfit.SetValue(kOutfitModelTurnSpeed, 100, Event::kSendEvent);
	});
}

// The volumes of the scenes' music, of the sounds of an animation's frames and of the sound commands were percents; they become
// decibels, round(20 * log10(percent / 100)) (0 percent has no finite value: the conversion of the processor gives the smallest int).
static int percentToDecibels(int percent) {
	float decibels = roundf(log10f(static_cast<float>(percent) / 100.0f) * 20.0f);

	if (!(decibels > -2147483648.0f) || !(decibels < 2147483648.0f))
		return INT_MIN;
	return static_cast<int>(decibels);
}

static void fixbe(TVisionaireGame &game) {
	forEach(game, 4, [](TVisObjRef &scene) {
		scene.SetValue(kSceneMusicVolume, percentToDecibels(scene.GetInt(kSceneMusicVolume)), Event::kSendEvent);
	});
	forEach(game, 28, [](TVisObjRef &frame) {
		frame.SetValue(kAnimationFrameSoundVolume, percentToDecibels(frame.GetInt(kAnimationFrameSoundVolume)), Event::kSendEvent);
	});
	forEach(game, 8, [](TVisObjRef &part) {
		const int command = part.GetInt(kActionPartCommand);

		if (command == 0x18 || command == 0x3B || command == 0x48 || command == 0x4D || command == 0xA6)
			part.SetValue(kActionPartInt, percentToDecibels(part.GetInt(kActionPartInt)), Event::kSendEvent);
	});
}

// After the steps, for any version, the game has the three default audio mixes `eMusicVolume`, `eSoundVolume`
// and `eSpeechVolume` (records of the table 37 of the game's `GameAudioMixLinks` with the bus type 1): the ones
// that are not there are made, in that order.
static void createDefaultMixes(TVisionaireGame &game) {
	static const char *const kNames[3] = {"eMusicVolume", "eSoundVolume", "eSpeechVolume"};
	TVList busses;
	bool found[3] = {false, false, false};

	game.GetList(37, busses, false);

	for (TVisionaireObject *bus : busses) {
		for (int i = 0; i < 3; i++) {
			if (bus->GetName() == kNames[i])
				found[i] = true;
		}
	}

	TVisObjRef gameRecord = game.GetGame();

	for (int i = 0; i < 3; i++) {
		if (found[i])
			continue;

		TVisObjRef bus = game.CreateObject(37, gameRecord, kGameAudioMixLinks);

		bus.SetValue(kAudioBusType, 1, TSendEventEnum::kSendEvent);
		bus.SetName(TCharHolder(kNames[i]));
	}
}

// Engine 5.3.2: a project of 0xCD or older gets the shadow of the fonts, opaque black...
static void fixcd(TVisionaireGame &game) {
	forEach(game, 3, [](TVisObjRef &font) {
		font.SetValue(kFontShadowColor, static_cast<int>(0xFF000000), Event::kSendEvent);
	});
}

// ... and one of 0xCE or older the game's two new settings: comments go with the standard command, dialog text is aligned 0.
static void fixce(TVisionaireGame &game) {
	TVisObjRef gameRecord = game.GetGame();

	gameRecord.SetValue(kGameCommentWithStandardCommand, true, Event::kSendEvent);
	gameRecord.SetValue(kGameDialogTextAlignment, 0, Event::kSendEvent);
}

void applyLateVersionFixes(TVisionaireGame &game, int version) {
	if (version <= 0xB3)
		fixb3(game);
	if (version <= 0xB6)
		fixb6(game);
	if (version <= 0xB8)
		fixb8(game);
	// the steps of 5.0.3 and 5.3, which the older engines do not have (fixbe turns volumes into decibels)
	if (g_engineVersion < EngineVersion::k503)
		return;

	if (version <= 0xBA)
		fixba(game);
	if (version <= 0xBD)
		fixbd(game);
	if (version <= 0xBE)
		fixbe(game);

	if (g_engineVersion >= EngineVersion::k53) {
		if (version <= 0xCD)
			fixcd(game);
		if (version <= 0xCE)
			fixce(game);
	}

	createDefaultMixes(game);
}

} // End of namespace Visionnaire
