#pragma once

#include <imgui.h>

#include "math.hpp"

// Helper functions for converting between ImGui types and framework math types,
// as well as any other helper functions that may be needed by multiple files.
// Should not include any game specific code, that should go in bridge.hpp/cpp

namespace game_hacking_framework
{
	inline ImVec2 Vector2DToImVec2(const Vector2D &v)
	{
		return ImVec2(v.x, v.y);
	}

	inline Vector2D ImVec2ToVector2D(const ImVec2 &v)
	{
		return Vector2D(v.x, v.y);
	}
}