#pragma once

#include <Windows.h>

// Hides keyboard input that the mod menu consumes from the game, so e.g. a key typed
// for the item search does not also fire a game hotkey.
//
// Anno 1800 reads the keyboard both from raw input (WM_INPUT) and from regular key
// messages, so both paths are filtered. Call ShouldBlock() after ImGui has seen the
// message; if it returns true, do not pass the message to the game's window procedure.
//
// A key release is hidden only if its press was hidden; otherwise the game could see a
// press without the matching release and treat the key as held down.
namespace KeyboardFilter {

	// Keys that type a character the item search accepts: letters, digits, space, punctuation.
	inline bool IsSearchKey(UINT vk) {
		return (vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9') || vk == VK_SPACE ||
			(vk >= VK_NUMPAD0 && vk <= VK_DIVIDE) ||             // numpad digits and operators
			(vk >= VK_OEM_1 && vk <= VK_OEM_3) ||                // ;: =+ ,< -_ .> /? `~
			(vk >= VK_OEM_4 && vk <= VK_OEM_8) || vk == VK_OEM_102; // [{ \| ]} '" and extra keys
	}
	inline bool IsPrintableChar(WPARAM ch) { return ch >= 32 && ch != 127; }

	// Decides for one press or release of virtual key vk; blockedDown remembers hidden presses.
	inline bool FilterKey(UINT vk, bool isDown, bool captureSearch, bool captureAll, bool* blockedDown) {
		if (vk >= 256) return false;
		if (isDown) {
			blockedDown[vk] = captureAll || (captureSearch && IsSearchKey(vk));
			return blockedDown[vk];
		}
		bool wasBlocked = blockedDown[vk];
		blockedDown[vk] = false;
		return wasBlocked;
	}

	inline bool ShouldBlock(UINT uMsg, WPARAM wParam, LPARAM lParam, bool captureSearch, bool captureAll) {
		static bool msgBlockedDown[256] = {};
		static bool rawBlockedDown[256] = {};

		switch (uMsg) {
		case WM_KEYDOWN:
			return FilterKey((UINT)wParam, true, captureSearch, captureAll, msgBlockedDown);
		case WM_KEYUP:
			return FilterKey((UINT)wParam, false, captureSearch, captureAll, msgBlockedDown);
		case WM_CHAR:
			return captureAll || (captureSearch && IsPrintableChar(wParam));
		case WM_INPUT: {
			RAWINPUT raw;
			UINT size = sizeof(raw);
			UINT got = GetRawInputData((HRAWINPUT)lParam, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER));
			if (got == (UINT)-1 || got == 0 || raw.header.dwType != RIM_TYPEKEYBOARD)
				return false;
			bool isDown = (raw.data.keyboard.Flags & RI_KEY_BREAK) == 0;
			return FilterKey(raw.data.keyboard.VKey, isDown, captureSearch, captureAll, rawBlockedDown);
		}
		default:
			return false;
		}
	}
}
