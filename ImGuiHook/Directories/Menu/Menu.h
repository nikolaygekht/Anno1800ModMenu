#pragma once

class Menu
{
public:
	void Render(bool* p_open);
	bool isWindowHovered;
	bool isItemHovered;
	// Keyboard capture state, updated every rendered frame and read by the WndProc hook
	// (see KeyboardFilter.h). Keys the menu consumes must not reach the game as hotkeys.
	bool captureSearchKeys = false; // type-ahead item search is active: hide typing keys from the game
	bool captureAllKeys = false;    // a text/number field is being edited: hide every key from the game
};
