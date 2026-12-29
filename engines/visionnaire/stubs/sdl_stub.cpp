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

#include "common/ustr.h"
#include "common/util.h"

#include "visionnaire/stubs/sdl_stub.h"

namespace Visionnaire {

namespace {

struct KeyEntry {
	Common::KeyCode keycode;
	int scancode;
	const char *name;
};

// The keys whose code in SDL2 is not that of a character
const KeyEntry kKeys[] = {
	{Common::KEYCODE_CAPSLOCK, 57, "CapsLock"},
	{Common::KEYCODE_F1, 58, "F1"},
	{Common::KEYCODE_F2, 59, "F2"},
	{Common::KEYCODE_F3, 60, "F3"},
	{Common::KEYCODE_F4, 61, "F4"},
	{Common::KEYCODE_F5, 62, "F5"},
	{Common::KEYCODE_F6, 63, "F6"},
	{Common::KEYCODE_F7, 64, "F7"},
	{Common::KEYCODE_F8, 65, "F8"},
	{Common::KEYCODE_F9, 66, "F9"},
	{Common::KEYCODE_F10, 67, "F10"},
	{Common::KEYCODE_F11, 68, "F11"},
	{Common::KEYCODE_F12, 69, "F12"},
	{Common::KEYCODE_PRINT, 70, "PrintScreen"},
	{Common::KEYCODE_SCROLLOCK, 71, "ScrollLock"},
	{Common::KEYCODE_PAUSE, 72, "Pause"},
	{Common::KEYCODE_INSERT, 73, "Insert"},
	{Common::KEYCODE_HOME, 74, "Home"},
	{Common::KEYCODE_PAGEUP, 75, "PageUp"},
	{Common::KEYCODE_END, 77, "End"},
	{Common::KEYCODE_PAGEDOWN, 78, "PageDown"},
	{Common::KEYCODE_RIGHT, 79, "Right"},
	{Common::KEYCODE_LEFT, 80, "Left"},
	{Common::KEYCODE_DOWN, 81, "Down"},
	{Common::KEYCODE_UP, 82, "Up"},
	{Common::KEYCODE_NUMLOCK, 83, "Numlock"},
	{Common::KEYCODE_KP_DIVIDE, 84, "Keypad /"},
	{Common::KEYCODE_KP_MULTIPLY, 85, "Keypad *"},
	{Common::KEYCODE_KP_MINUS, 86, "Keypad -"},
	{Common::KEYCODE_KP_PLUS, 87, "Keypad +"},
	{Common::KEYCODE_KP_ENTER, 88, "Keypad Enter"},
	{Common::KEYCODE_KP1, 89, "Keypad 1"},
	{Common::KEYCODE_KP2, 90, "Keypad 2"},
	{Common::KEYCODE_KP3, 91, "Keypad 3"},
	{Common::KEYCODE_KP4, 92, "Keypad 4"},
	{Common::KEYCODE_KP5, 93, "Keypad 5"},
	{Common::KEYCODE_KP6, 94, "Keypad 6"},
	{Common::KEYCODE_KP7, 95, "Keypad 7"},
	{Common::KEYCODE_KP8, 96, "Keypad 8"},
	{Common::KEYCODE_KP9, 97, "Keypad 9"},
	{Common::KEYCODE_KP0, 98, "Keypad 0"},
	{Common::KEYCODE_KP_PERIOD, 99, "Keypad ."},
	{Common::KEYCODE_MENU, 101, "Application"},
	{Common::KEYCODE_KP_EQUALS, 103, "Keypad ="},
	{Common::KEYCODE_HELP, 117, "Help"},
	{Common::KEYCODE_CLEAR, 156, "Clear"},
	{Common::KEYCODE_LCTRL, 224, "Left Ctrl"},
	{Common::KEYCODE_LSHIFT, 225, "Left Shift"},
	{Common::KEYCODE_LALT, 226, "Left Alt"},
	{Common::KEYCODE_LSUPER, 227, "Left GUI"},
	{Common::KEYCODE_RCTRL, 228, "Right Ctrl"},
	{Common::KEYCODE_RSHIFT, 229, "Right Shift"},
	{Common::KEYCODE_RALT, 230, "Right Alt"},
	{Common::KEYCODE_RSUPER, 231, "Right GUI"},
	{Common::KEYCODE_LMETA, 227, "Left GUI"},
	{Common::KEYCODE_RMETA, 231, "Right GUI"},
	{Common::KEYCODE_MODE, 257, "ModeSwitch"}
};

} // namespace

Sint32 getSDLKey(Common::KeyCode key) {
	for (const KeyEntry &entry : kKeys) {
		if (entry.keycode == key)
			return entry.scancode | SDLK_SCANCODE_MASK;
	}

	return (key == Common::KEYCODE_TILDE) ? '~' : (key < 128 ? key : 0);
}

Uint16 getSDLModifiers(byte flags) {
	Uint16 result = 0;

	if (flags & Common::KBD_SHIFT)
		result |= 0x0001;
	if (flags & Common::KBD_CTRL)
		result |= 0x0040;
	if (flags & Common::KBD_ALT)
		result |= 0x0100;
	if (flags & Common::KBD_META)
		result |= 0x0400;
	if (flags & Common::KBD_NUM)
		result |= 0x1000;
	if (flags & Common::KBD_CAPS)
		result |= 0x2000;

	return result;
}

Common::String SDL_GetKeyName(int key) {
	if (key & SDLK_SCANCODE_MASK) {
		for (const KeyEntry &entry : kKeys) {
			if ((entry.scancode | SDLK_SCANCODE_MASK) == key)
				return entry.name;
		}

		return "";
	}

	switch (key) {
	case 8:
		return "Backspace";
	case 9:
		return "Tab";
	case 13:
		return "Return";
	case 27:
		return "Escape";
	case 32:
		return "Space";
	case 127:
		return "Delete";
	default:
		break;
	}

	// The scripts know the buttons of the controllers by such codes too, far above those of the characters
	if (key <= 0 || key > 0x10FFFF)
		return "";
	if (key < 128)
		return Common::String((char)toupper(key));

	return Common::U32String((Common::u32char_type_t)key).encode();
}

} // End of namespace Visionnaire
