#pragma once

#include <string>

#include <Game-Hacking-Framework/game_hacking_framework_core.hpp>
#include <Game-Hacking-Framework/bridge.hpp>
#include <Game-Hacking-Framework/globals.hpp>
#include <Game-Hacking-Framework/math.hpp>

namespace game_hacking_framework
{
	// Sets up the framework by finding the game window and hooking necessary functions.
	bool Setup(std::string window_name);
	// Tick function that should be called every frame, shoule be called from game's main thread or render thread
	void Tick(void);
	// Draw function that should be called every frame after tick, should be called from game's render thread
	void Draw(void);
}