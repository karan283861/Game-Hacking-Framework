#pragma once

namespace game_hacking_framework
{
	struct Weapon
	{
		bool is_valid_{};
		// Raw data object representing the weapon, stored from the constructor
		// (e.g. can be the weapon component or the weapon actor depending on the game)
		void *data_object_{};

		// Is the weapon hitscan or projectile
		bool is_hitscan_{};
		float speed_{};
		// How much of the player's velocity is inherited by the projectile
		float inheritance_{}; // [0, 1]
		float gravity_{};

		// Constructor that takes weapon data object (e.g. weapon component) and extracts necessary information for the framework
		Weapon(void *data_object);
	};
}