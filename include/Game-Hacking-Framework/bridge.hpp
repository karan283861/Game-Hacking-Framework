#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <optional>

#include <Game-Hacking-Framework/math.hpp>
#include <Game-Hacking-Framework/player.hpp>

// This BRIDGES calls between the framework and game engine
namespace game_hacking_framework
{
	// Used to set up any configurations, such as aimbot settings that may be game specifc.
	// E.g. Midair uses client side prediction depending on ping, so we may want to set up some aimbot settings related to that
	// (e.g. use a custom ping value of zero instead of actual ping when performing aimbot logic)
	void SetupConfigurations(void);
	// Used to set up any custom tickable and drawables, such as a custom player hud, that may be game specific
	void SetupCustomTickableAndDrawables(void);
	// Custom window procedure handler for handling input, can be used to trigger hack based on keybinds
	void CustomWndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
	// Helper function for if the game can ticked from a single function
	void InternalTick(void);

	// Game specific function for projecting world location to screen
	std::optional<Vector2D> Project(const Vector3D &location);
	// Game specific function for checking line of sight to a player
	bool LineOfSight(const Player &player);
	// Game specific function for aiming at a specific direction
	void AimAtDirection(const Vector3D &aim_direction);
}